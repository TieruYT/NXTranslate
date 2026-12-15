"""Generate controlled fixtures, then run tests/installer.cpp on disposable copies."""
from pathlib import Path
import tempfile
import zipfile
import sys
import subprocess
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import packages
import catalog


def create(root,path):
    pack=packages.preview(path)
    row=catalog.Entry("Demo","pl","Żółty","https://example.org/",pack.title,
                      ("1.0.0","1.2.0"),"0.3.2")
    packages.prepare(path,root,pack,inbox=True,row=row)
    return pack.title


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as d:
        path=Path(d)/"demo.zip"
        with zipfile.ZipFile(path,"w") as z:
            z.writestr("0100D2F00D5C0000/Translation/romfs/Data/resources.assets",b"sample"*80000)
            z.writestr("0100D2F00D5C0000/Translation/romfs/Data/font/NX.fnt",b"font")
        title=create(d,path)
        subprocess.run([sys.argv[1],d,title],check=True)
