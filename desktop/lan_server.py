"""Read-only server for a private Switch feed. Run manually on the publisher PC."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import ipaddress
from pathlib import Path
import re
import socket
import sys


def private(ip):
    return any(ipaddress.ip_address(ip) in ipaddress.ip_network(block)
               for block in ("10.0.0.0/8", "192.168.0.0/16", "172.16.0.0/12", "127.0.0.0/8"))


class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass  # The private path is not a log field.

    def do_GET(self):
        if not private(self.client_address[0]):
            return self.send_error(403)
        if not self.path.startswith(self.server.prefix):
            return self.send_error(404)
        name = self.path[len(self.server.prefix):]
        if not re.fullmatch(r"(catalog|[a-f0-9]{64})\.nxt", name):
            return self.send_error(404)
        path = self.server.feed/name
        if not path.is_file() or path.resolve().parent != self.server.feed:
            return self.send_error(404)
        self.connection.settimeout(20)
        with path.open("rb") as src:
            total = src.seek(0, 2)
            offset = 0
            partial = self.headers.get("Range")
            if partial is not None:
                match = re.fullmatch(r"bytes=([0-9]{1,10})-", partial)
                if not match or int(match[1]) >= total:
                    return self.send_error(416)
                offset = int(match[1])
            src.seek(offset)
            self.send_response(206 if partial else 200)
            self.send_header("Content-Type","application/octet-stream")
            self.send_header("Accept-Ranges","bytes")
            self.send_header("Content-Length",str(total-offset))
            if partial:
                self.send_header("Content-Range",f"bytes {offset}-{total-1}/{total}")
            self.end_headers()
            print(self.client_address[0],name[:12],f"{(total-offset)/1048576:.1f} MiB",flush=True)
            try:
                while data := src.read(131072):
                    self.wfile.write(data)
            except (TimeoutError, ConnectionError):
                print("Przerwano transfer. Ponów pobieranie na konsoli.")


def create_server(address,feed,token,port=46207):
    if not private(address) or not re.fullmatch(r"[a-f0-9]{48}",token):
        raise ValueError("Sprawdź adres i plik lan.txt.")
    feed = Path(feed).resolve(strict=True)
    if not (feed/"catalog.nxt").is_file():
        raise ValueError("Brak catalog.nxt")
    server = ThreadingHTTPServer((address,port), Handler)
    server.feed = feed
    server.prefix = "/"+token+"/"
    return server


def main():
    root = Path(sys.executable if getattr(sys,"frozen",False) else __file__).resolve().parent
    ip,token,key = (root/"lan.txt").read_text("ascii").splitlines()
    if not re.fullmatch("[a-f0-9]{64}",key):
        raise ValueError("Błąd klucza publicznego.")
    try:
        server = create_server(ip,root/"feed",token)
    except OSError as err:
        if getattr(err,"winerror",None) != 10049:
            raise
        addresses = sorted(set(a[4][0] for a in socket.getaddrinfo(socket.gethostname(),None,socket.AF_INET)
                               if private(a[4][0]) and not a[4][0].startswith("127.")))
        if not addresses:
            raise
        print("Adres komputera zmienił się. Dostępne adresy:",", ".join(addresses))
        ip = input("Wpisz adres tego PC w sieci Switcha: ").strip()
        if ip not in addresses:
            raise ValueError("Nieznany adres.")
        server = create_server(ip,root/"feed",token)
        (root/"lan.txt").write_text(f"{ip}\n{token}\n{key}\n","ascii")
        (root/"online.txt").write_text(f"http://{ip}:46207/{token}\n{key}\n","ascii")
        print("Prześlij nowy plik online.txt z folderu serwera do switch/NXTranslate na SD.")
    with server:
        print("NX Translate 0.7.0    |    Serwer domowy    |   ",ip,"   TCP 46207")
        print("Na Switchu naciśnij R w bibliotece NX Translate. Oba urządzenia muszą być w tej samej sieci.")
        print("Zostaw to okno otwarte do końca pobierania. Ctrl+C zatrzymuje serwer.",flush=True)
        server.serve_forever()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except Exception as err:
        print("Nie udało się uruchomić serwera.",err)
        input("Enter kończy program.")
