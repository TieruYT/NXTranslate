"""Publish or incrementally update a signed NX Translate feed on GitHub Releases via `gh`.

Automatically parses catalog.nxt to generate clear, author-grouped Polish release notes
and optional KATALOG.md so translation authors can easily verify what is published.
"""
import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor, as_completed
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
import time


VALID_NXT = re.compile(r"^[0-9a-f]{64}\.nxt$")
ISSUE_URL = "https://github.com/{repo}/issues/new/choose"


def gh(*args):
    proc = subprocess.run(["gh", *args], capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(proc.stderr.strip() or proc.stdout.strip() or f"gh {' '.join(args)} failed")
    return proc.stdout


def parse_catalog(catalog_path: Path):
    raw = catalog_path.read_bytes()
    if len(raw) <= 64 or not raw[64:].startswith(b"NXT-FEED-1\n"):
        raise ValueError("Invalid catalog.nxt format")
    cursor = 64 + len(b"NXT-FEED-1\n")
    entries = []
    while cursor < len(raw):
        eol = raw.find(b"\n", cursor)
        if eol == -1:
            raise ValueError("Truncated catalog header")
        header = raw[cursor:eol].decode("utf-8")
        parts = header.split(" ", 2)
        title_id, length_s, game = parts[0], parts[1], parts[2]
        length = int(length_s)
        manifest = raw[eol + 1 : eol + 1 + length]
        cursor = eol + 1 + length

        lines = manifest.decode("utf-8").split("\n")
        # NXT-ROMFS-1, id, author, release, versions, language, source, zip_sha, file_count, total_bytes
        entries.append({
            "title_id": title_id,
            "game": game,
            "author": lines[2],
            "release": lines[3],
            "versions": lines[4],
            "language": lines[5],
            "source": lines[6],
            "zip_sha": lines[7],
            "file_count": int(lines[8]),
            "bytes": int(lines[9]),
            "blob": hashlib.sha256(manifest).hexdigest() + ".nxt",
        })
    return entries


def fmt_size(n: int) -> str:
    if n >= 1024 * 1024 * 1024:
        return f"{n / (1024 ** 3):.2f} GiB"
    return f"{n / (1024 ** 2):.1f} MiB"


def index_name(repo, tag):
    # Old clients reject a whole index containing even one unknown asset type.
    if repo.lower() == "tieruyt/nxtranslate-feed" and tag == "feed":
        return "catalog-v4.nxt"
    return "catalog.nxt"


def render_notes(entries, repo: str, tag: str) -> str:
    total_bytes = sum(e["bytes"] for e in entries)
    with_ver = sum(1 for e in entries if e["versions"] != "-")
    no_ver = len(entries) - with_ver

    by_author = defaultdict(list)
    for e in entries:
        by_author[e["author"]].append(e)
    authors_sorted = sorted(by_author.items(), key=lambda kv: (-len(kv[1]), kv[0].lower()))

    target = index_name(repo, tag)
    minimum = "0.11.0+" if target == "catalog-v4.nxt" else "0.8+"
    lines = [
        f"# NX Translate — Katalog Spolszczeń PL (`{tag}`)",
        "",
        f"Opublikowano **{len(entries)} spolszczeń** (łącznie **{fmt_size(total_bytes)}**) — "
        f"**{with_ver}** z potwierdzoną wersją gry (gotowe do *Spolszcz wszystkie*) oraz "
        f"**{no_ver}** wymagających potwierdzenia wersji gry.",
        "",
        f"> **Dla autorów spolszczeń:** Jeśli widzisz tu swoją paczkę w starszej wersji albo z brakującym numerem wersji gry (`⚠️ brak wersji`), "
        f"zgłoś aktualizację w **[Formularzu zgłoszeń (Issues)]({ISSUE_URL.format(repo=repo)})** — "
        f"po aktualizacji gracze w **NX Translate {minimum}** dostaną ją automatycznie pod przyciskiem *Aktualizuj wszystkie*.",
        "",
        "## Podsumowanie według autorów",
        "",
        "| Autor | Liczba gier | Gotowe (z wersją) | Do potwierdzenia wersji |",
        "| :--- | :---: | :---: | :---: |",
    ]
    for author, items in authors_sorted:
        ok = sum(1 for x in items if x["versions"] != "-")
        lines.append(f"| **{author}** | {len(items)} | {ok} | {len(items) - ok} |")

    lines.extend(["", "## Lista opublikowanych spolszczeń", ""])
    for author, items in authors_sorted:
        items_sorted = sorted(items, key=lambda x: x["game"].lower())
        lines.extend([
            f"### {author} ({len(items_sorted)})",
            "",
            "| Gra | Title ID | Wydanie | Wersja gry | Plików | Rozmiar | Paczka (`.nxt`) | Źródło |",
            "| :--- | :--- | :--- | :--- | :---: | ---: | :--- | :--- |",
        ])
        for e in items_sorted:
            ver = f"`{e['versions']}`" if e["versions"] != "-" else "⚠️ brak wersji"
            src = f"[Link]({e['source']})" if e["source"].startswith("http") else "-"
            blob_short = f"`{e['blob'][:12]}….nxt`"
            lines.append(
                f"| **{e['game']}** | `{e['title_id']}` | `{e['release']}` | {ver} | "
                f"{e['file_count']} | {fmt_size(e['bytes'])} | {blob_short} | {src} |"
            )
        lines.append("")

    lines.extend([
        "---",
        "### Jak zaktualizować pojedyncze spolszczenie (dla opiekuna katalogu)",
        f"- Katalog `{target}` ma podpis Ed25519. Każdy plik `.nxt` jest adresowany przez `SHA-256` swojego manifestu.",
        f"- Adres bazowy do `online.txt`: `https://github.com/{repo}/releases/download/{tag}`",
    ])
    return "\n".join(lines) + "\n"


def existing_assets(repo, tag):
    proc = subprocess.run(
        ["gh", "release", "view", tag, "--repo", repo, "--json", "assets"],
        capture_output=True, text=True,
    )
    if proc.returncode != 0:
        return None
    data = json.loads(proc.stdout)
    return {a["name"]: int(a.get("size", -1)) for a in data.get("assets", [])}


def upload_one(repo: str, tag: str, path: Path, label: str, retries: int = 3):
    size_mb = path.stat().st_size / (1024 * 1024)
    for attempt in range(1, retries + 1):
        t0 = time.time()
        try:
            gh("release", "upload", tag, str(path), "--repo", repo, "--clobber")
            dt = time.time() - t0
            rate = size_mb / max(dt, 0.1)
            print(f"  [OK] {label} ({size_mb:.1f} MiB in {dt:.1f}s, {rate:.2f} MiB/s)", flush=True)
            return
        except Exception as exc:
            if attempt == retries:
                raise
            print(f"  [RETRY {attempt}/{retries}] {label}: {exc}", flush=True)
            time.sleep(3 * attempt)


def publish(feed_dir, repo, tag, prune=False, dry_run=False, workers=3, write_md=None):
    feed_dir = Path(feed_dir).resolve()
    target = index_name(repo, tag)
    if prune and target != "catalog.nxt":
        raise SystemExit("Cannot prune shared assets used by the legacy catalog")
    catalog = feed_dir / target
    if not catalog.exists():
        catalog = feed_dir / "catalog.nxt"
    if not catalog.is_file():
        raise SystemExit(f"Missing {catalog}")

    signed_index = catalog.read_bytes()
    entries = parse_catalog(catalog)
    if signed_index != catalog.read_bytes():
        raise SystemExit("Index changed during validation")
    entry_by_blob = {e["blob"]: e for e in entries}

    blobs = sorted(
        (p for p in feed_dir.iterdir() if p.is_file() and VALID_NXT.match(p.name)),
        key=lambda p: p.stat().st_size,
    )
    if not blobs:
        raise SystemExit(f"No <sha256>.nxt files found in {feed_dir}")

    notes = render_notes(entries, repo, tag)
    if write_md:
        Path(write_md).write_text(notes, encoding="utf-8")
        print(f"Wrote catalog markdown to {write_md}", flush=True)

    remote = existing_assets(repo, tag)
    local = {p.name: p.stat().st_size for p in blobs}
    for name, entry in entry_by_blob.items():
        if local.get(name, (remote or {}).get(name)) != entry["bytes"]:
            raise SystemExit(f"Missing package or unexpected size: {name}")
    if remote is None:
        print(f"Creating release '{tag}' in {repo}...", flush=True)
        if not dry_run:
            with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".md", delete=False) as tf:
                tf.write(notes)
                notes_path = Path(tf.name)
            try:
                gh("release", "create", tag, "--repo", repo, "--title", f"NX Translate Feed ({tag})",
                   "--notes-file", str(notes_path))
            finally:
                notes_path.unlink(missing_ok=True)
        remote = {}

    to_upload = [p for p in blobs if remote.get(p.name) != p.stat().st_size]
    skipped = len(blobs) - len(to_upload)
    upload_mb = sum(p.stat().st_size for p in to_upload) / (1024 * 1024)
    print(f"Blobs: {len(blobs)} total, {skipped} already up-to-date, {len(to_upload)} to upload ({upload_mb:.1f} MiB).", flush=True)

    if dry_run:
        for p in to_upload:
            e = entry_by_blob.get(p.name)
            label = f"{e['game']} ({e['author']}) -> {p.name}" if e else p.name
            print(f"  [DRY-RUN] {label} ({p.stat().st_size / (1024*1024):.1f} MiB)")
        return

    if to_upload:
        with ThreadPoolExecutor(max_workers=max(1, workers)) as pool:
            futs = {}
            for p in to_upload:
                e = entry_by_blob.get(p.name)
                label = f"{e['game']} [{e['author']}] ({p.name[:12]}...)" if e else p.name
                futs[pool.submit(upload_one, repo, tag, p, label)] = label
            for fut in as_completed(futs):
                fut.result()

    # Publish the signed index last. Keep the local LAN file name unchanged.
    with tempfile.TemporaryDirectory() as tmp:
        upload = Path(tmp) / target
        upload.write_bytes(signed_index)
        upload_one(repo, tag, upload, target)

    # Update release description with full human-readable author/game table.
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".md", delete=False) as tf:
        tf.write(notes)
        notes_path = Path(tf.name)
    try:
        gh("release", "edit", tag, "--repo", repo, "--title", f"NX Translate Feed ({len(entries)} gier PL)",
           "--notes-file", str(notes_path))
        print("Updated GitHub Release description with full game/author catalog.", flush=True)
    finally:
        notes_path.unlink(missing_ok=True)

    if prune:
        local_names = {p.name for p in blobs} | {"catalog.nxt"}
        stale = sorted(name for name in remote if VALID_NXT.match(name) and name not in local_names)
        for name in stale:
            print(f"  Pruning old asset {name}...", flush=True)
            gh("release", "delete-asset", tag, name, "--repo", repo, "--yes")

    base_url = f"https://github.com/{repo}/releases/download/{tag}"
    print(f"\nDone! Base URL for online.txt:\n{base_url}", flush=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("feed_dir", type=Path, help="Directory generated by desktop/feed.py")
    cli.add_argument("repo", help="GitHub repository in OWNER/NAME format (e.g. TieruYT/NXTranslate-feed)")
    cli.add_argument("--tag", default="feed", help="Stable release tag (default: feed)")
    cli.add_argument("--workers", type=int, default=3, help="Parallel asset upload workers (default: 3)")
    cli.add_argument("--write-catalog-md", type=Path, default=None, help="Also write human-readable catalog Markdown")
    cli.add_argument("--prune", action="store_true", help="Delete obsolete .nxt blobs no longer in feed_dir")
    cli.add_argument("--dry-run", action="store_true", help="Show what would be uploaded without modifying GitHub")
    args = cli.parse_args()
    publish(args.feed_dir, args.repo, args.tag, prune=args.prune, dry_run=args.dry_run,
            workers=args.workers, write_md=args.write_catalog_md)


if __name__ == "__main__":
    main()
