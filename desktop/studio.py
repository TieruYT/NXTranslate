"""NX Translate Studio. Run with Python 3.13 or build with PyInstaller."""
import sys
import tempfile
import submission
import tkinter as tk
from tkinter import ttk, filedialog as fd, messagebox as msg, simpledialog
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from queue import SimpleQueue
from project import Project, GAMES, ODYSSEY
import readers
import bridge
import packages
import catalog
from catalog_ui import CatalogView
from providers import translate

INK, DIM, PAPER, TEAL, NAVY = "#182f40", "#485f72", "#f0f4f7", "#006e61", "#12293a"
PAGE = 160


class Studio:
    def __init__(self, root):
        self.root, self.pl = root, True
        self.project, self.busy, self.dirty = None, False, False
        self.pool = ThreadPoolExecutor(1)
        self.page, self.keys, self.matches = 0, {}, []
        self.keyring = {}
        self.catalog_rows = catalog.read_local()
        self.catalog_library = None
        self.catalog_origin = self.catalog_address = ""
        self.last_ip, self.last_folder = "", ""
        root.title("NX Translate Studio   •   0.5.2")
        root.geometry("1140x760")
        root.minsize(1000, 690)
        root.configure(bg=PAPER)
        root.protocol("WM_DELETE_WINDOW", self.exit)
        root.option_add("*Font", "{Segoe UI} 10")
        style = ttk.Style()
        style.theme_use("clam")
        style.configure("Treeview", background="white", fieldbackground="white", foreground=INK,
                        rowheight=27, font=("Segoe UI", 10), borderwidth=0)
        style.map("Treeview", background=[("selected", "#c5eee6")], foreground=[("selected", NAVY)])
        style.configure("Treeview.Heading", foreground=DIM, background="#e1e9ed", padding=5,
                        font=("Segoe UI", 9, "bold"), relief="flat")
        self.query, self.slot = tk.StringVar(), tk.StringVar(value="EU")
        self.provider, self.target = tk.StringVar(value="Gemini"), tk.StringVar(value="Polski")
        self.only = tk.BooleanVar()
        self.query.trace_add("write", self.filter)
        self.ui()

    def t(self, pl, en):
        return pl if self.pl else en

    def exit(self):
        if self.discard():
            self.root.destroy()

    def discard(self):
        return not self.busy and (not self.dirty or msg.askyesno("NX Translate",
            self.t("Porzucić niezapisane zmiany?", "Discard unsaved edits?")))

    def ui(self):
        t = self.t
        for w in self.root.winfo_children():
            w.destroy()

        def row(bg=PAPER, pady=4):
            w = tk.Frame(self.root, bg=bg)
            w.pack(fill="x", padx=22 if bg == PAPER else 0, pady=pady)
            return w

        def button(frame, caption, fn, primary=False, side="left"):
            btn = tk.Button(frame, text=caption, command=lambda: None if self.busy else self.safe(fn),
                            bg=TEAL if primary else "#dce6ec", fg="white" if primary else INK,
                            activebackground="#b5ded8", activeforeground=NAVY, relief="flat",
                            padx=11, pady=5, cursor="hand2", font=("Segoe UI", 10, "bold"))
            btn.pack(side=side, padx=(0, 7))
            return btn

        def label(frame, caption, **args):
            defaults = dict(fg=DIM, bg=frame["bg"], anchor="w")
            defaults.update(args)
            w = tk.Label(frame, text=caption, **defaults)
            w.pack(side="left", padx=(0, 9))
            return w

        head = row(NAVY, 0)
        label(head, "  NX", fg="#6ae5c2", font=("Segoe UI", 18, "bold"), pady=12)
        label(head, "Translate Studio", fg="white", font=("Segoe UI", 16, "bold"))
        label(head, "  0.5.2   /   ALPHA", fg="#a6c4d2", font=("Segoe UI", 9, "bold"))
        button(head, t("English", "Polski"), self.language, side="right")
        button(head, t("Odbierz Wi-Fi", "Receive Wi-Fi"), self.wireless, True, side="right")
        button(head, t("ZIP na SD / DBI", "ZIP to SD / DBI"), self.prepare_zip, side="right")
        button(head, t("Katalog", "Catalog"), lambda: CatalogView(self), True, side="right")
        bar = row(pady=10)
        button(bar, t("Otwórz ZIP", "Open ZIP"), lambda: self.open(False), True)
        button(bar, t("Folder z DBI", "DBI folder"), lambda: self.open(True))
        button(bar, t("Wczytaj poprawki", "Load edits"), self.load)
        button(bar, t("Zapisz poprawki", "Save edits"), self.save)
        self.build_btn = button(bar, t("Zbuduj mod Odyssey", "Build Odyssey mod"), self.build, side="right")
        self.title = label(row(), "", font=("Segoe UI", 14, "bold"), fg=INK)
        self.info = label(row(pady=0), "")
        tools = row(pady=9)
        label(tools, t("Szukaj", "Search"))
        ttk.Entry(tools, textvariable=self.query, width=28).pack(side="left", padx=(0, 12))
        self.selector = select = ttk.Combobox(tools, textvariable=self.slot, values=["EU", "US"], width=4, state="readonly")
        select.pack(side="left")
        select.bind("<<ComboboxSelected>>", self.filter)
        tk.Checkbutton(tools, text=t("Tylko zmiany", "Edited only"), variable=self.only, bg=PAPER,
                       command=self.filter, fg=DIM).pack(side="left", padx=8)
        button(tools, "  >  ", lambda: self.move(1), side="right")
        self.counter = tk.Label(tools, bg=PAPER, fg=DIM, width=21)
        self.counter.pack(side="right")
        button(tools, "  <  ", lambda: self.move(-1), side="right")
        table = tk.Frame(self.root, bg=PAPER)
        table.pack(fill="both", expand=True, padx=22)
        self.tree = ttk.Treeview(table, columns=("id", "text", "edit"), show="headings", height=7)
        for key, name, size in (("id",t("Identyfikator", "Identifier"),210),
                                ("text",t("Tekst źródłowy", "Source"),350),
                                ("edit",t("Twoja wersja", "Your edit"),350)):
            self.tree.heading(key, text=name, anchor="w")
            self.tree.column(key, width=size)
        scroll = ttk.Scrollbar(table, orient="vertical", command=self.tree.yview)
        scroll.pack(side="right", fill="y")
        self.tree.configure(yscrollcommand=scroll.set)
        self.tree.pack(side="left", fill="both", expand=True)
        self.tree.bind("<<TreeviewSelect>>", self.selected)
        self.path_label = label(row(), t("Wybierz wiersz", "Select a row"), fg=TEAL)
        edits = row(pady=0)
        self.box = tk.Text(edits, height=3, relief="flat", wrap="word", padx=10, pady=6,
                           bg="white", fg=INK, undo=True)
        self.box.pack(side="left", fill="x", expand=True, padx=(0, 10))
        button(edits, t("Zastosuj", "Apply"), self.apply, True)
        button(edits, t("Cofnij wpis", "Reset row"), lambda: self.apply(True))
        ai = row(pady=10)
        label(ai, "AI", font=("Segoe UI", 10, "bold"))
        ttk.Combobox(ai, textvariable=self.provider, values=["Gemini", "OpenAI"],
                     width=10, state="readonly").pack(side="left", padx=(0, 14))
        label(ai, t("Język docelowy", "Target language"))
        ttk.Entry(ai, textvariable=self.target, width=15).pack(side="left", padx=(0, 12))
        button(ai, t("Przetłumacz zaznaczone", "Translate selected"), self.ai, True)
        label(ai, t("Ctrl / Shift   •   do 25 wpisów", "Ctrl / Shift   •   up to 25 rows"))
        self.status = label(row(pady=7), t("Lokalnie   /   AI wymaga potwierdzenia wysyłki.",
                                          "Local   /   AI uploads require confirmation."))
        self.filter()

    def safe(self, fn):
        try:
            fn()
        except Exception as error:
            msg.showerror("NX Translate", str(error)[:450] or type(error).__name__)

    def language(self):
        self.pl = not self.pl
        self.ui()

    def run(self, fn, done, remote=False, cleanup=None):
        self.busy = True
        self.status.config(text=self.t("Trwa przetwarzanie…", "Processing…"))
        task = self.pool.submit(fn)

        def poll():
            if not task.done():
                self.root.after(70, poll)
                return
            self.busy = False
            if cleanup:
                cleanup()
            self.status.config(text="")
            if task.exception() and remote:
                err = task.exception()
                code = getattr(err, "code", type(err).__name__)
                msg.showerror("AI", str(code)+self.t(" • Sprawdź model, klucz i limit API.",
                                                     " • Check model, key and API limits."))
            else:
                self.safe(lambda: done(task.result()))
        poll()

    def choose_target(self,parent,info):
        t=self.t
        dialog=tk.Toplevel(parent)
        dialog.configure(bg=PAPER)
        dialog.title("NX Translate")
        dialog.transient(parent)
        tk.Label(dialog,text=info,bg=PAPER,fg=INK,wraplength=620,justify="left",
                 padx=22,pady=16).pack(anchor="w")
        selection=[]
        def pick(value):
            selection.append(value)
            dialog.destroy()
        for value,text in ((True,t("Inbox • instaluj i wycofuj na Switchu przez ZR","Inbox • install and undo on Switch with ZR")),
                           (False,t("Atmosphère • bezpośrednio, bez wycofania w aplikacji","Atmosphère • direct, no in-app undo")),
                           (None,t("Anuluj","Cancel"))):
            tk.Button(dialog,text=text,command=lambda v=value:pick(v),bg=TEAL if value else "#dce6ec",
                      fg="white" if value else INK,relief="flat",font=("Segoe UI",10,"bold"),pady=7).pack(fill="x",padx=20,pady=(0,10))
        dialog.grab_set()
        dialog.wait_window()
        if parent is not self.root:
            parent.grab_set()
        return selection[0] if selection else None

    def prepare_zip(self, path=None, checked=None, row=None, parent=None, cache=None):
        t = self.t
        parent = parent or self.root
        path = path or fd.askopenfilename(parent=parent,filetypes=[("ZIP", "*.zip")])
        if not path:
            return

        if checked is None and str(path).lower().endswith(".submission.zip"):
            cache=tempfile.TemporaryDirectory(prefix="nxt-install-")
            def reviewed(result):
                original,pack,entry=result
                if entry.state(self.catalog_library) in ("missing","mod","mismatch"):
                    raise ValueError(t("Sprawdź bibliotekę. Gra niedostępna, istniejący mod lub inna wersja.",
                                       "Check your library. Missing game, existing mod or different version."))
                self.prepare_zip(original,pack,entry,parent,cache)
            self.run(lambda:submission.review(path,cache.name),reviewed)
            return

        def confirm(pack):
            game = row.game if row else GAMES.get(pack.title,t("Nieznana gra", "Unknown game"))
            info = (f"{game}   •   {pack.title}\n{len(pack.paths)} × RomFS   •   {pack.size/1048576:.2f} MiB\n"
                    +t("Pominięte pliki poza RomFS", "Skipped files outside RomFS")+f"    {pack.ignored}\n\n"
                    +t("Sprawdź ID i wersję gry z opisem autora. Używaj tylko zaufanych paczek.\n"
                       "Wskaż pusty folder na PC do późniejszego skopiowania przez DBI albo główny katalog karty z literą dysku.",
                       "Check title ID and version against the author's notes. Use trusted archives only.\n"
                       "Choose an empty PC folder for DBI or a mounted SD card root."))
            if row:
                info = (f"{row.author}   •   {row.language}   •   {row.release or '—'}\n{row.source}\n"
                        +t("Wersje gry","Game versions")+"   "+(", ".join(row.versions) or "—")+"\n\n"+info)
            if getattr(row,"note",""):
                info=row.note+"\n\n"+info
            inbox=self.choose_target(parent,info)
            if inbox is None:
                return
            folder = fd.askdirectory(parent=parent,title=t("Folder dla DBI lub główny katalog SD","DBI folder or SD root"),mustexist=True)
            if not folder:
                return
            dest = Path(folder)/("switch/NXTranslate/inbox" if inbox else "atmosphere/contents")/pack.title
            if not msg.askyesno("NX Translate",t("Zapisać nowy katalog moda?","Write new mod folder?")+f"\n\n{dest}\n\n"
                                +t("Istniejący katalog gry zablokuje zapis.","An existing game folder stops the operation."),parent=parent):
                return
            def done(result):
                self.status.config(text=str(result))
                if inbox:
                    msg.showinfo("NX Translate",str(result)+"\n\n"+t(
                        "Przez DBI skopiuj folder z ID do SD Card/switch/NXTranslate/inbox/. Nie scalaj folderów. Zamknij grę. W bibliotece 0.5.1 wybierz grę i naciśnij ZR.",
                        "For DBI copy the ID folder into SD Card/switch/NXTranslate/inbox/. Do not merge. Close the game. Select the game in the 0.5.1 library and press ZR."),parent=parent)
                    return
                msg.showinfo("NX Translate",t("Zapisano pliki RomFS.","RomFS files saved.")+f"\n{result}\n\n"
                    +t("Przy DBI skopiuj folder z ID do SD Card/atmosphere/contents tylko wtedy, gdy ID jeszcze tam nie ma.",
                       "For DBI copy the ID folder into SD Card/atmosphere/contents only if the ID is absent."),parent=parent)
            self.run(lambda: packages.prepare(path,folder,pack,inbox=inbox,row=row),done,
                     cleanup=cache.cleanup if cache else None)
        if checked is None:
            self.run(lambda: packages.preview(path),confirm)
        else:
            confirm(checked)

    def wireless(self):
        if not self.discard():
            return
        t = self.t
        dialog = tk.Toplevel(self.root)
        dialog.title("NX Translate    /    Wi-Fi")
        dialog.transient(self.root)
        dialog.configure(bg=PAPER)
        dialog.resizable(False, False)
        dialog.grab_set()
        dialog.geometry(f"+{max(0,self.root.winfo_rootx()+180)}+{max(0,self.root.winfo_rooty()+80)}")
        head = tk.Frame(dialog, bg=NAVY)
        head.pack(fill="x")
        tk.Label(head, text=t("Odbierz ze Switcha", "Receive from Switch"), font=("Segoe UI", 16, "bold"),
                 bg=NAVY,fg="white").pack(side="left",padx=22,pady=14)
        tk.Label(head, text="Wi-Fi    /    0.5.1", bg=NAVY,fg="#6ae5c2").pack(side="right",padx=22)
        card = tk.Frame(dialog, bg=PAPER)
        card.pack(padx=24,pady=18,fill="x")
        address = tk.StringVar(value=self.last_ip)
        folder = tk.StringVar(value=self.last_folder)
        old = tk.BooleanVar(value=False)
        old_key = tk.StringVar()
        tk.Label(card, text=t("Na ekranie wyników na Switchu naciśnij ZR.", "Press ZR on the results screen on your Switch."),
                 fg=INK,bg=PAPER).pack(anchor="w",pady=(0,12))
        tk.Label(card, text=t("Adres IP konsoli", "Switch IP address"),bg=PAPER,fg=DIM).pack(anchor="w")
        ip = ttk.Entry(card, textvariable=address, font=("Segoe UI",13),width=42)
        ip.pack(fill="x",pady=(4,12))
        ip.focus_set()
        ip.selection_range(0,"end")
        tk.Label(card,text=t("Folder na komputerze","Destination folder"),bg=PAPER,fg=DIM).pack(anchor="w")
        row = tk.Frame(card,bg=PAPER)
        row.pack(fill="x",pady=(4,10))
        ttk.Entry(row,textvariable=folder,state="readonly",width=45).pack(side="left",fill="x",expand=True)
        def browse():
            dest=fd.askdirectory(parent=dialog,initialdir=folder.get() or None)
            if dest:
                folder.set(dest)
        ttk.Button(row,text=t("Wybierz…","Browse…"),command=browse).pack(side="right",padx=(8,0))
        legacy = ttk.Entry(card,textvariable=old_key,show="*")
        def toggle():
            if old.get():
                legacy.pack(fill="x",pady=(2,6))
            else:
                legacy.pack_forget()
                old_key.set("")
        tk.Checkbutton(card,text=t("Starszy Switch 0.2.0 / 0.2.1  •  kod 24-znakowy",
                                   "Legacy Switch 0.2.0 / 0.2.1  •  24-character code"),
                       variable=old,bg=PAPER,fg=DIM,command=toggle).pack(anchor="w")
        go=tk.Button(dialog,bg=TEAL,fg="white",relief="flat",text=t("Połącz","Connect"),
                     font=("Segoe UI",11,"bold"),padx=18,pady=7)
        go.pack(anchor="e",padx=24,pady=(0,20))
        def connect():
            addr, dest = address.get().strip(), folder.get()
            key = old_key.get().strip() if old.get() else None
            if not addr or not dest or not Path(dest).is_dir() or (old.get() and not key):
                msg.showwarning("Wi-Fi",t("Sprawdź adres, folder i tryb parowania.",
                                          "Check the address, folder and pairing mode."),parent=dialog)
                return
            dialog.unbind("<Return>")
            dialog.protocol("WM_DELETE_WINDOW",lambda: None)
            card.destroy()
            go.destroy()
            self.pair_view(dialog,addr,dest,key)
        go.configure(command=connect)
        dialog.bind("<Return>",lambda _: connect())

    def pair_view(self, dialog, address, dest, key):
        t = self.t
        queue = SimpleQueue()
        body = tk.Frame(dialog,bg=PAPER)
        body.pack(padx=24,pady=24)
        heading=tk.Label(body,text=t("Łączenie…","Connecting…"),font=("Segoe UI",12,"bold"),fg=INK,bg=PAPER)
        heading.pack()
        digits=tk.Label(body,text="• • •   • • •",font=("Consolas",40,"bold"),fg=TEAL,bg=PAPER)
        digits.pack(pady=14)
        help_text=tk.Label(body,text=address,fg=INK,bg=PAPER,wraplength=460,width=55,justify="center")
        help_text.pack(pady=8)
        tk.Label(body,fg=DIM,bg=PAPER,text=t("B na Switchu anuluje połączenie.","Press B on Switch to cancel.")).pack(pady=(4,0))
        def redraw():
            if not dialog.winfo_exists():
                return
            while not queue.empty():
                value = queue.get()
                if value:
                    heading.config(text=t("Porównaj cyfry na obu ekranach","Compare both screens"))
                    digits.config(text=value[:3]+" "+value[3:])
                    help_text.config(text=t("Kod się zgadza? Naciśnij A na Switchu.\nJeśli cyfry się różnią, naciśnij B.",
                                            "If the digits match, press A on Switch.\nIf they differ, press B."))
                else:
                    heading.config(text=t("Odbieranie plików…","Receiving files…"))
                    digits.config(text="Wi-Fi")
                    help_text.config(text=address)
            self.root.after(70, redraw)
        def received(path):
            self.last_ip, self.last_folder = address, dest
            self.status.config(text=str(path))
            if not any(path.name.startswith(game) for game in GAMES):
                msg.showinfo("Wi-Fi", t("Zapisano pliki. Brak edytora dla tego formatu.",
                                        "Files saved. No editor for this format.")+"\n"+str(path))
                return
            self.run(lambda: Project(path), self.ready)
        redraw()
        self.run(lambda: bridge.receive(address,key,dest,queue.put),received,cleanup=dialog.destroy)


    def open(self, folder):
        if not self.discard():
            return
        path = fd.askdirectory() if folder else fd.askopenfilename(filetypes=[("ZIP", "*.zip")])
        if path:
            self.run(lambda: Project(path), self.ready)

    def ready(self, project):
        self.project, self.dirty = project, False
        self.only.set(False)
        self.selector.configure(values=sorted(project.counts))
        self.slot.set(next(iter(sorted(project.counts))))
        self.query.set("")
        self.status.config(text=self.t("Wczytano lokalnie. Oryginał pozostaje bez zmian.",
                                       "Loaded locally. Original files stay unchanged."))

    def filter(self, *_):
        self.page = 0
        p = self.project
        self.build_btn.config(state="normal" if p and p.game == ODYSSEY and p.changes else "disabled")
        if p:
            self.selector.configure(values=sorted(p.counts))
        if not p:
            self.title.config(text=self.t("Otwórz paczkę z tłumaczeniem lub eksport z konsoli",
                                          "Open a translation ZIP or a console export"))
            self.info.config(text="Switch Sports (test)   •   Odyssey   •   Jamboree   •   Luigi’s Mansion 2 HD   •   Pokémon   •   Soul Reaver")
            self.matches = []
        else:
            self.title.config(text=GAMES[p.game]+"    /    "+p.game)
            label = readers.FORMATS.get(p.game,"MSBT")
            self.tree.heading("id",text=self.t("Identyfikator ", "Identifier ")+label)
            q = self.query.get().strip().casefold()
            self.matches = [k for k, r in p.rows.items() if p.slots[k[0]] == self.slot.get()
                            and (not self.only.get() or k in p.changes)
                            and (not q or q in (r.label+" "+r.key+" "+r.text+" "+p.changes.get(k,"")).casefold())]
            mode = "SZS + JSON" if p.game == ODYSSEY else readers.FORMATS.get(p.game,"BEA")+self.t(" • tylko JSON", " • JSON only")
            if p.skipped:
                mode += self.t("   Pominięte pliki  ", "   Skipped files  ")+str(p.skipped)
            self.info.config(text="     ".join(f"{s}   {n:,}" for s,n in sorted(p.counts.items()))+
                             "      /      "+mode+"      /      "+self.t("Zmiany   ", "Edits   ")+
                             str(len(p.changes))+(" *" if self.dirty else ""))
        self.move(0)

    def move(self, delta):
        old = self.keys.get(self.tree.focus())
        self.page = max(0, min(self.page+delta, (len(self.matches)-1)//PAGE))
        start = self.page*PAGE
        self.tree.delete(*self.tree.get_children())
        self.keys.clear()
        selected = None
        for k in self.matches[start:start+PAGE]:
            r = self.project.rows[k]
            item = self.tree.insert("", "end", values=(r.label or r.key,r.text[:300],self.project.changes.get(k,"")[:300]))
            self.keys[item] = k
            if k == old:
                selected = item
        self.counter.config(text=f"{start+bool(self.keys)} – {start+len(self.keys)}  /  {len(self.matches)}")
        if self.keys:
            item = selected or next(iter(self.keys))
            self.tree.focus(item)
            self.tree.selection_set(item)
            self.tree.see(item)
        self.selected()

    def selected(self, *_):
        self.box.delete("1.0","end")
        self.path_label.config(text="")
        sel = self.tree.selection()
        if sel:
            k = self.keys[sel[0]]
            self.path_label.config(text=(k[0]+"   ›   "+k[1])[:88]+
                                   self.t("   •   Zastosuj przed zmianą wiersza", "   •   Apply before switching rows"))
            self.box.insert("1.0", self.project.changes.get(k, self.project.rows[k].text))
        self.box.edit_reset()

    def update(self, items):
        self.project.update(items)
        self.dirty = True
        before = self.page
        self.filter()
        if before:
            self.move(before)
        self.status.config(text=self.t("Zastosowano. Zapisz poprawki do JSON.", "Applied. Save edits to JSON."))

    def apply(self, reset=False):
        sel = self.tree.selection()
        if len(sel) != 1:
            raise ValueError(self.t("Wybierz jeden wpis.", "Select one row."))
        k = self.keys[sel[0]]
        self.update({k: self.project.rows[k].text if reset else self.box.get("1.0","end-1c")})

    def save(self):
        if not self.project:
            return
        path = fd.asksaveasfilename(defaultextension=".json", initialfile=self.project.game+".nxt.json")
        if path:
            if not path.lower().endswith(".json"):
                raise ValueError("Use .json")
            self.project.save(path)
            self.dirty = False
            self.info.config(text=self.info.cget("text").removesuffix(" *"))
            self.status.config(text=path)

    def load(self):
        if not self.project:
            return
        path = fd.askopenfilename(filetypes=[("JSON","*.json")])
        if path and msg.askyesno("JSON", self.t("Scalić poprawki? Wczytane wpisy mają pierwszeństwo.",
                                                "Merge edits? Imported entries take priority.")):
            self.project.load(path)
            self.dirty = True
            self.filter()

    def build(self):
        if not msg.askyesno("Odyssey", self.t(
                "Eksperymentalna paczka lokalna. Tylko zmienione archiwa tekstowe, bez czcionek. Kontynuować?",
                "Experimental local build. Changed message archives only, no fonts. Continue?")):
            return
        path = fd.asksaveasfilename(defaultextension=".zip", initialfile="Odyssey-local.zip")
        if path:
            if Path(path).exists():
                raise ValueError(self.t("Wybierz nową nazwę pliku.", "Choose a new filename."))
            self.run(lambda: self.project.build(path), lambda _: self.status.config(text=path))

    def ai(self):
        keys = [self.keys[item] for item in self.tree.selection()]
        if not 1 <= len(keys) <= 25:
            raise ValueError(self.t("Wybierz od 1 do 25 wpisów.", "Select 1–25 rows."))
        provider, lang = self.provider.get(), self.target.get()
        model = simpledialog.askstring(provider, self.t("Identyfikator modelu z obsługą JSON Schema",
                                                        "Model ID supporting JSON Schema"),
                                       initialvalue=self.keyring.get(provider, ("",""))[0])
        if not model:
            return
        token = simpledialog.askstring(provider, self.t("Twój klucz API • tylko w pamięci", "Your API key • memory only"),
                                       show="*", initialvalue=self.keyring.get(provider, ("",""))[1])
        if not token:
            return
        rows = [self.project.rows[k] for k in keys]
        if not msg.askyesno(provider, f"{model}   →   {lang}\n"+self.t(
                f"Wysłać źródłowe teksty i etykiety ({len(rows)})? API może pobrać opłatę. Wynik zastąpi wybrane poprawki.",
                f"Send source text and labels ({len(rows)})? API charges may apply. This replaces selected edits.")):
            return
        self.keyring[provider] = model, token
        self.run(lambda: translate(provider, model.strip(), token.strip(), lang, rows),
                 lambda values: self.update(dict(zip(keys, values, strict=True))), True)


if __name__ == "__main__":
    root = tk.Tk()
    app = Studio(root)
    if sys.argv[1:2] == ["--check"]:
        root.withdraw()
        view = CatalogView(app)
        root.update_idletasks()
        if not view.tree.get_children():
            sys.exit(3)
        view.win.destroy()
        for arg in sys.argv[2:]:
            app.ready(Project(arg))
            root.update()
            if not app.keys:
                sys.exit(2)
        root.destroy()
        sys.exit(0)
    if len(sys.argv) > 1:
        app.run(lambda: Project(sys.argv[1]), app.ready)
    root.mainloop()
