"""Translation catalog. Network access only after a user action."""
from pathlib import Path
from queue import SimpleQueue
import tempfile
import tkinter as tk
from tkinter import ttk, filedialog as fd, messagebox as msg, simpledialog
import webbrowser

import catalog
from author_ui import AuthorForm
import packages


class CatalogView:
    def __init__(self, studio):
        self.app, self.t = studio, studio.t
        t = self.t
        win = self.win = tk.Toplevel(studio.root)
        win.withdraw()
        win.title(t("NX Translate   /   Katalog tłumaczeń","NX Translate   /   Translation catalog"))
        win.transient(studio.root)
        win.configure(bg="#f0f4f7")
        win.geometry("1080x700")
        win.minsize(975,605)
        win.protocol("WM_DELETE_WINDOW",lambda: None if studio.busy else win.destroy())
        self.rows = studio.catalog_rows
        self.query = tk.StringVar()
        self.mine = tk.BooleanVar()
        self.mode = tk.StringVar()
        self.info = tk.StringVar()
        self.status = tk.StringVar()
        self.cache = tempfile.TemporaryDirectory(prefix="nxt-catalog-")
        win.bind("<Destroy>",lambda e: self.cache.cleanup() if e.widget is win else None)
        def bar(bg="#f0f4f7"):
            f = tk.Frame(win,bg=bg,padx=16,pady=9)
            f.pack(fill="x")
            return f
        def button(frame,title,command,primary=False):
            b=tk.Button(frame,text=title,command=lambda: None if studio.busy else studio.safe(command),
                        font=("Segoe UI",10,"bold"),padx=10,pady=5,relief="flat",cursor="hand2",
                        bg="#006e61" if primary else "#dce6ec",fg="white" if primary else "#182f40")
            b.pack(side="right",padx=3)
            return b
        top=bar("#12293a")
        tk.Label(top,text=t("Katalog tłumaczeń","Translation catalog"),bg=top["bg"],fg="white",
                 font=("Segoe UI",16,"bold")).pack(side="left")
        button(top,t("Katalog online","Online catalog"),self.remote,True)
        button(top,t("Otwórz JSON","Open JSON"),self.local)
        button(top,t("Wbudowany","Built-in"),lambda:self.loaded(catalog.read_local(),""))
        button(top,t("Dla autorów","For authors"),lambda:AuthorForm(studio,win))
        search=bar()
        tk.Label(search,text=t("Gra, autor, język lub ID","Game, author, language or ID"),bg=search["bg"]).pack(side="left")
        entry=ttk.Entry(search,textvariable=self.query,width=26)
        entry.pack(side="left",padx=9)
        self.only=tk.Checkbutton(search,text=t("Moje gry","My games"),variable=self.mine,
                                 command=self.refresh,bg=search["bg"])
        self.only.pack(side="left")
        button(search,t("Wczytaj bibliotekę Switcha","Load Switch library"),self.load_library)
        button(search,t("Wyczyść","Clear"),self.clear)
        options=bar()
        tk.Label(options,text=t("Pokaż","Show"),fg="#182f40",bg=options["bg"]).pack(side="left")
        self.filters=[t("Wszystkie","All"),t("Moje bez moda","My games without mods"),
                      t("Z sumą SHA-256","SHA-256 available"),t("Instrukcja ręczna","Manual steps"),
                      t("Bez ID gry","Missing game ID"),t("Paczki na dysku","Offline packages")]
        self.mode.set(self.filters[0])
        filt=ttk.Combobox(options,textvariable=self.mode,values=self.filters,width=21,state="readonly")
        filt.pack(side="left",padx=8)
        filt.bind("<<ComboboxSelected>>",self.refresh)
        self.thread=button(options,"Discord",lambda:self.open_source("thread"))
        self.reference=button(options,"Bazarowe",lambda:self.open_source("reference"))
        self.other=button(options,t("Inny wariant","Other edition"),lambda:self.open_source("other"))
        content=tk.Frame(win)
        content.pack(fill="both",expand=True,padx=18)
        cols=("game","author","host","release","state")
        tree=self.tree=ttk.Treeview(content,columns=cols,show="headings",selectmode="browse",height=8)
        for key,label,width in zip(cols,[t("Gra","Game"),t("Autor / wątek","Author / thread"),t("Źródło","Source"),
                                        t("Paczka","Release"),t("Twoja gra","Your game")],[315,145,115,130,200]):
            tree.column(key,width=width,anchor="w")
            tree.heading(key,text=label,anchor="w")
        scroll=ttk.Scrollbar(content,orient="vertical",command=tree.yview)
        scroll.pack(side="right",fill="y")
        tree.configure(yscrollcommand=scroll.set)
        tree.pack(fill="both",expand=True)
        self.detail=tk.Label(win,textvariable=self.info,anchor="w",justify="left",bg="white",fg="#182f40",
                 padx=12,pady=8,wraplength=930)
        self.detail.pack(fill="x",padx=18,pady=(8,0))
        actions=bar()
        self.get=button(actions,t("Pobierz i przygotuj","Download and prepare"),self.fetch,True)
        self.zip=button(actions,t("Wybierz ZIP z dysku","Choose local ZIP"),self.local_zip)
        self.source=button(actions,t("Otwórz źródło","Open source page"),self.open_source)
        tk.Label(win,textvariable=self.status,bg="#12293a",fg="white",anchor="w",padx=18,pady=8).pack(fill="x")
        tree.bind("<<TreeviewSelect>>",self.select)
        self.query.trace_add("write",self.refresh)
        self.refresh()
        win.deiconify()
        win.grab_set()
        entry.focus_set()

    def refresh(self,*_):
        t = self.t
        lib = self.app.catalog_library
        self.only.configure(state="normal" if lib is not None else "disabled")
        states = {"blocked":t("Znany problem","Known issue"),"unknown":t("Brak danych","Unknown"),"missing":t("Poza listą","Absent"),
                  "mod":t("Wykryto mod","Mod detected"),"match":t("Wersja zgodna","Version match"),
                  "mismatch":t("Inna wersja","Version mismatch")}
        self.tree.delete(*self.tree.get_children())
        q = self.query.get().strip().casefold()
        mode=self.filters.index(self.mode.get())
        for i,row in enumerate(self.rows):
            if mode==1 and (not lib or row.title_id not in lib or lib[row.title_id][1]):
                continue
            if mode==2 and not row.sha256 or mode==3 and not getattr(row,"manual",False) or mode==4 and row.title_id:
                continue
            if self.mine.get() and row.title_id not in (lib or {}):
                continue
            if mode==5 and not catalog.offline_zip(row):
                continue
            domain=catalog.https(row.source)
            host={"drive.google.com":"Google Drive","www.mediafire.com":"MediaFire",
                  "mega.nz":"MEGA","gamebanana.com":"GameBanana"}.get(domain,domain)
            if q not in " ".join((row.game,row.language,row.author,row.title_id,host,getattr(row,"credit",""))).casefold():
                continue
            state=row.state(lib)
            label=states[state]
            if state=="mod" and row.versions and lib[row.title_id][0] and lib[row.title_id][0] not in row.versions:
                label+=t(" • inna wersja"," • version differs")
            if not row.title_id:
                label=t("Brak ID","Missing ID")
            if getattr(row,"manual",False):
                label+=t(" • ręcznie"," • manual")
            self.tree.insert("","end",iid=str(i),values=(row.game,row.author,host,row.release or "—",label))
        ids=self.tree.get_children()
        if ids:
            self.tree.selection_set(ids[0])
        self.select()
        origin=self.app.catalog_origin or t("Katalog wbudowany","Built-in catalog")
        self.status.set(f"{len(ids)} / {len(self.rows)}    •    {origin[:64]}    •    "+
                        (t("Bez biblioteki","No library") if lib is None else t("Biblioteka","Library")+f"   {len(lib)}"))

    def selected(self):
        ids=self.tree.selection()
        return self.rows[int(ids[0])] if ids else None

    def select(self,*_):
        row=self.selected()
        lib=self.app.catalog_library
        t=self.t
        allowed=catalog.can_prepare(row,lib)
        for key in ("thread","reference","other"):
            getattr(self,key).configure(state="normal" if getattr(row,key,"") else "disabled")
        self.other.configure(text=getattr(row,"other_label","") or t("Inny wariant","Other edition"))
        self.detail.configure(bg="white")
        offline=catalog.offline_zip(row)
        self.get.configure(text=t("Przygotuj z dysku","Prepare offline") if offline else t("Pobierz i przygotuj","Download and prepare"),
                           state="normal" if allowed and (offline or row.download) else "disabled")
        self.zip.configure(state="normal" if allowed else "disabled")
        self.source.configure(state="normal" if row else "disabled")
        if not row:
            if lib is None and self.mode.get()==self.filters[1]:
                self.info.set(t("Najpierw wczytaj raport biblioteki Switcha.","Load your Switch library report first."))
            else:
                self.info.set(t("Brak wyników.","No results."))
            return
        version=(lib or {}).get(row.title_id,("",False))[0]
        detail=f"{row.game}   /   {row.author}   •   {row.title_id or '—'}\n"
        if getattr(row,"credit",""):
            detail+=t("Podpis w Bazarowych","Bazarowe credit")+"   "+row.credit+"     /     "
        detail+=t("Wersje gry","Game versions")+"   "+(", ".join(row.versions) or "—")
        detail+=t("     Twoja wersja","     Your version")+"   "+(version or "—")
        detail+="     /     "+row.language.upper()+"     •     "+catalog.https(row.source)+"\n"
        if getattr(row,"note",""):
            detail+=row.note+"\n"
        if row.state(lib) in ("blocked","mismatch") or (lib and row.title_id in lib and row.versions and
                lib[row.title_id][0] and lib[row.title_id][0] not in row.versions):
            self.detail.configure(bg="#fff0d4")
            detail+=t("Sprawdź wersję. Wstrzymano przygotowanie paczki.","Check the version. Preparation disabled.")
        elif getattr(row,"manual",False):
            self.detail.configure(bg="#fff0d4")
            detail+=t("Wymagana instrukcja autora. Instalacja z katalogu wyłączona.","Follow the author's instructions. Catalog installation disabled.")
        elif row.state(lib)=="mod":
            detail+=t("Wykryto mod na SD. Sprawdź jego zawartość przed zmianą.","Existing SD mod. Check its contents first.")
        elif offline:
            detail+=t("ZIP na dysku. Studio sprawdzi SHA-256.  ","Offline ZIP. Studio checks SHA-256.  ")+row.sha256[:16]
        elif row.download:
            detail+=t("Dystrybucja","Distribution")+"   "+row.permission+"   •   "+catalog.https(row.download)
        elif row.sha256:
            detail+=t("Wybierz ZIP zgodny z katalogiem. Studio sprawdzi SHA-256.  ","Choose the matching ZIP. Studio checks SHA-256.  ")+row.sha256[:16]
        else:
            detail+=t("Tylko odnośnik. Pobierz ZIP u autora. Bez ID użyj „ZIP na SD / DBI” w głównym oknie.",
                      "Link only. Get the ZIP from the author. Without an ID use ZIP to SD / DBI in the main window.")
        self.info.set(detail)

    def clear(self):
        self.mode.set(self.filters[0])
        self.app.catalog_library=None
        self.mine.set(False)
        self.query.set("")
        self.refresh()

    def loaded(self,rows,origin):
        self.app.catalog_rows=self.rows=rows
        self.app.catalog_origin=origin
        self.mode.set(self.filters[0])
        self.mine.set(False)
        self.query.set("")
        self.refresh()

    def local(self):
        path=fd.askopenfilename(parent=self.win,filetypes=[("Catalog","*.json")])
        if path:
            self.loaded(catalog.read_local(path),self.t("Lokalny, bez podpisu","Local, unsigned")+" • "+Path(path).name)

    def load_library(self):
        path=fd.askopenfilename(parent=self.win,title=self.t("Wybierz library-*.txt ze Switcha","Select library-*.txt"),
                                filetypes=[("Switch library","*.txt")])
        if path:
            self.app.catalog_library=catalog.library(path)
            self.refresh()

    def remote(self):
        t=self.t
        address=simpledialog.askstring("NX Translate",t(
            "Wklej adres od zaufanego wydawcy wraz z kluczem publicznym.\nhttps://…/catalog.json#klucz",
            "Paste a trusted publisher's URL including their public key.\nhttps://…/catalog.json#key"),
            initialvalue=self.app.catalog_address,parent=self.win)
        if not address:
            return
        def done(rows):
            self.app.catalog_address=address.strip()
            self.loaded(rows,t("Podpis poprawny","Signature valid")+" • "+catalog.https(address.strip()))
        self.status.set(t("Pobieranie i sprawdzanie podpisu…","Downloading and verifying…"))
        self.app.run(lambda: catalog.online(address.strip()),done,cleanup=self.refresh)

    def open_source(self,key="source"):
        url=getattr(self.selected(),key,"")
        if not url:
            return
        catalog.https(url)
        if msg.askyesno("NX Translate",self.t("Otworzyć w przeglądarce?","Open in browser?")+"\n"+url,parent=self.win):
            webbrowser.open(url)

    def local_zip(self):
        path=fd.askopenfilename(parent=self.win,filetypes=[("ZIP","*.zip")])
        if path:
            row=self.selected()
            self.app.run(lambda: packages.preview(path,row),lambda pack:self.prepare(row,path,pack))

    def prepare(self,row,path,pack):
        row.verify(pack)
        if not catalog.can_prepare(row,self.app.catalog_library):
            raise ValueError(self.t("Sprawdź bibliotekę i wersję gry.","Check library and game version."))
        self.app.prepare_zip(path,pack,row,self.win)

    def fetch(self):
        row=self.selected()
        t=self.t
        if not catalog.can_prepare(row,self.app.catalog_library):
            return
        path=catalog.offline_zip(row)
        if path:
            self.status.set(t("Sprawdzanie ZIP i SHA-256…","Checking ZIP and SHA-256…"))
            self.app.run(lambda: packages.preview(path,row),lambda pack:self.prepare(row,path,pack),cleanup=self.refresh)
            return
        if not row.download:
            self.select()
            return
        if not msg.askyesno("NX Translate",f"{row.game}   •   {row.author}\n{row.download}\n\nSHA-256\n{row.sha256}\n\n"+
                            t("Pobrać i sprawdzić ZIP?","Download and check ZIP?"),parent=self.win):
            return
        progress=SimpleQueue()
        path=Path(tempfile.mkdtemp(dir=self.cache.name))/"package.zip"
        def show():
            if self.win.winfo_exists() and self.app.busy:
                n=0
                while not progress.empty():
                    n=progress.get()
                if n:
                    self.status.set(t("Pobieranie","Downloading")+f"   {n/1048576:.1f} MiB")
                self.win.after(150,show)
        def ready(pack):
            self.prepare(row,path,pack)
        self.status.set(t("Łączenie…","Connecting…"))
        self.app.run(lambda: catalog.download(row,path,progress.put),ready,cleanup=self.refresh)
        show()
