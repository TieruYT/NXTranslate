"""Local author form for one game and one release."""
from pathlib import Path
import tempfile
import hashlib
import tkinter as tk
from tkinter import ttk, filedialog as fd, messagebox as msg, simpledialog
import packages
import submission


class AuthorForm:
    def __init__(self,studio,parent,initial=None):
        self.studio,self.t=studio,studio.t
        self.pack=self.original=self.saved=None
        self.fields={}
        t=self.t
        win=self.win=tk.Toplevel(parent)
        win.title(t("NX Translate • Wydanie autora","NX Translate • Author release"))
        win.transient(parent)
        win.configure(bg="#f0f4f7")
        win.resizable(True,False)
        cache=self.cache=tempfile.TemporaryDirectory(prefix="nxt-review-")
        def close():
            if not studio.busy:
                cache.cleanup()
                win.destroy()
                parent.grab_set()
        win.protocol("WM_DELETE_WINDOW",close)
        top=tk.Frame(win,bg="#12293a",padx=18,pady=14)
        top.pack(fill="x")
        tk.Label(top,text=t("Wydanie autora","Author release"),font=("Segoe UI",15,"bold"),
                 bg=top["bg"],fg="white").pack(side="left")
        def button(frame,title,fn,primary=False):
            b=tk.Button(frame,text=title,bg="#006e61" if primary else "#dce6ec",
                        fg="white" if primary else "#182f40",font=("Segoe UI",10,"bold"),
                        padx=10,pady=5,relief="flat",cursor="hand2",
                        command=lambda:None if studio.busy else studio.safe(fn))
            b.pack(side="right",padx=4)
            return b
        button(top,t("Otwórz zgłoszenie","Open submission"),self.reopen)
        button(top,t("Wybierz ZIP moda","Choose mod ZIP"),self.choose,True)
        form=tk.Frame(win,bg=win["bg"],padx=18,pady=10)
        form.pack(fill="x")
        form.columnconfigure(1,weight=1)
        self.note=tk.StringVar(value=t("Wybierz oryginalny ZIP. Studio odczyta ID i sprawdzi pliki.",
                                       "Choose the original ZIP to detect the game ID and check the files."))
        tk.Label(form,textvariable=self.note,anchor="w",bg="white",fg="#006e61",padx=10,pady=8,
                 wraplength=670).grid(row=0,column=0,columnspan=2,sticky="ew",pady=(0,8))
        for i,(key,label) in enumerate((
            ("game",t("Gra","Game")),("author",t("Autorzy","Authors")),("source",t("Publiczne źródło HTTPS","Public HTTPS source")),
            ("versions",t("Wersje gry, np. 1.0.0, 1.1.0","Game versions, e.g. 1.0.0, 1.1.0")),
            ("release",t("Wersja tłumaczenia","Translation release")),("language",t("Język, np. pl","Language, e.g. pl")),
            ("permission",t("Zakres zgody lub licencja","Permission or license"))),1):
            tk.Label(form,text=label,bg=form["bg"],fg="#182f40").grid(row=i,column=0,sticky="w",padx=(0,12))
            v=self.fields[key]=tk.StringVar()
            ttk.Entry(form,textvariable=v,width=54).grid(row=i,column=1,sticky="ew",pady=4)
            v.trace_add("write",self.invalidate)
        tk.Label(form,wraplength=665,justify="left",fg="#485f72",bg=form["bg"],text=t(
            "Wpisz publiczny opis zgody, bez korespondencji prywatnej. Zgłoszenie zawiera cały oryginalny ZIP i metadane. Wysyłka jest opcjonalna.",
            "Describe permission without private messages. The submission contains the entire original ZIP and metadata. Upload is optional."
        )).grid(row=8,column=0,columnspan=2,sticky="w",pady=8)
        bottom=tk.Frame(win,bg=win["bg"],padx=14,pady=12)
        bottom.pack(fill="x")
        self.send=button(bottom,t("Wyślij do R2…","Upload to R2…"),self.upload)
        button(bottom,t("Zapisz zgłoszenie","Save submission"),self.save,True)
        button(bottom,t("Wyczyść","Clear"),lambda:self.fill(None))
        self.fill(initial)
        win.grab_set()

    def invalidate(self,*_):
        self.saved=None
        self.send.config(state="disabled")

    def fill(self,row):
        self.pack=self.original=None
        self.title=row.title_id if row else ""
        for key,v in self.fields.items():
            value=getattr(row,key,"")
            v.set(", ".join(value) if key=="versions" else value or ("pl" if key=="language" else ""))
        self.note.set(self.t("Wybierz ZIP moda. ","Choose mod ZIP. ")+self.title)

    def task(self,fn,done):
        self.note.set(self.t("Sprawdzanie lub zapis plików…","Checking or saving files…"))
        self.studio.run(fn,done,cleanup=lambda:self.note.set(self.t("Operacja zakończona.","Operation finished.")))

    def loaded(self,path,pack):
        if self.title and pack.title!=self.title:
            raise ValueError(self.t("Inna gra w ZIP. Wyczyść formularz, aby zmienić grę.",
                                    "Title ID mismatch. Clear the form to change game."))
        self.invalidate()
        self.title=pack.title
        self.pack,self.original=pack,path
        self.note.set(f"{pack.title}   •   {len(pack.paths)} × RomFS   •   {pack.size/1048576:.1f} MiB   •   "+
                      self.t("Pominięte przy instalacji  ","Skipped at install  ")+str(pack.ignored))

    def choose(self):
        path=fd.askopenfilename(parent=self.win,filetypes=[("Mod ZIP","*.zip")])
        if path:
            self.task(lambda:packages.validate_payload(path,packages.preview(path)),lambda p:self.loaded(path,p))

    def reopen(self):
        path=fd.askopenfilename(parent=self.win,filetypes=[("Submission","*.zip")])
        if not path:
            return
        def ready(result):
            dest,pack,row=result
            self.fill(row)
            self.loaded(dest,pack)
        self.task(lambda:submission.review(path,tempfile.mkdtemp(dir=self.cache.name)),ready)

    def save(self):
        if not self.pack:
            raise ValueError(self.t("Najpierw wybierz ZIP moda.","Choose a mod ZIP first."))
        values={k:v.get().strip() for k,v in self.fields.items()}
        row=submission.metadata(self.pack,**values)
        path=fd.asksaveasfilename(parent=self.win,defaultextension=".zip",filetypes=[("Submission","*.zip")],
                                  initialfile=f"{self.title}-{self.pack.sha256[:10]}.submission.zip")
        if not path:
            return
        def write():
            dest=submission.write(path,self.original,self.pack,row)
            with dest.open("rb") as f:
                return dest,hashlib.file_digest(f,"sha256").hexdigest()
        def done(result):
            self.note.set(self.t("Zapisano lokalnie  ","Saved locally  ")+str(result[0]))
            if values=={k:v.get().strip() for k,v in self.fields.items()}:
                self.saved=result
                self.send.config(state="normal")
        self.task(write,done)

    def upload(self):
        if not self.saved:
            return
        dest,digest=self.saved
        t=self.t
        url=simpledialog.askstring("R2",t("Wklej czasowy adres PUT od opiekuna katalogu.",
                                         "Paste the temporary PUT URL from the catalog maintainer."),
                                   parent=self.win,show="*")
        if not url:
            return
        url=url.strip()
        target=submission.destination(url)
        if msg.askyesno("R2",t("Wysłać całe zgłoszenie na ten adres? Plik pod tym adresem może zostać zastąpiony.",
                               "Upload the entire submission here? The existing object may be replaced.")+
                         f"\n\n{dest.name}\n{target}\n\nSHA-256\n{digest}",parent=self.win):
            self.note.set(t("Wysyłanie do R2…","Uploading to R2…"))
            self.studio.run(lambda:submission.upload(dest,url,digest),
                            lambda _:self.note.set(t("Przesłano do weryfikacji.","Uploaded for review.")),
                            cleanup=lambda:self.note.set(t("Zakończono próbę wysyłki.","Upload attempt finished.")))
