"""Export the current botanical masters to a new folder. Never change a source or live asset."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from shutil import which
import subprocess
import sys

here=Path(__file__).resolve().parent
root=here.parents[1]
tools=root/'tools/studio'
default=which('blender') or '/Applications/Blender.app/Contents/MacOS/Blender'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dest',type=Path)
    parser.add_argument('--blender',default=default,help='Blender executable')
    parser.add_argument('--verify',action='store_true',help='Compare every WLM and source SHA-256 with the release.')
    args=parser.parse_args()
    dst=args.dest.resolve()
    dst.mkdir(parents=True,exist_ok=False)
    files=list(sorted(here.glob('*.blend')))
    if not files:raise ValueError('No source .blend files')
    for src in files:
        with (dst/(src.stem+'.log')).open('w') as log:
            subprocess.run([args.blender,'-b','-t','1','--factory-startup','--python-exit-code','1',
                            src,'-P',tools/'export.py','--',dst/'wlx'],stdout=log,
                           stderr=subprocess.STDOUT,check=True)
        print(src.name,flush=True)
    with (dst/'cook.log').open('w') as log:
        subprocess.run([sys.executable,tools/'cook.py',dst/'wlx',dst/'studio',dst/'audit'],
                       stdout=log,stderr=subprocess.STDOUT,check=True)
    if args.verify:
        def index(where):
            return {p.name:sha256(p.read_bytes()).hexdigest() for p in where.glob('*.wlm')}
        old=index(root/'assets/studio/botany')
        new=index(dst/'studio/botany')
        if old!=new or not new:
            raise ValueError('Runtime mismatch: '+str(sorted(k for k in old.keys()|new.keys()
                                                            if old.get(k)!=new.get(k))))
        sources=set()
        for path in sorted((dst/'audit/botany').glob('*.json')):
            x=json.loads(path.read_text())
            prior=json.loads((root/'art/audit/botany'/path.name).read_text())
            for key in ['id','source','source_sha256','sha256','triangles','materials']:
                if x[key]!=prior[key]:raise ValueError('Audit mismatch: '+path.name+' '+key)
            sources.add(x['source'])
        if sources!={p.name for p in files}:raise ValueError('Missing source')
        print(len(files),'masters;',len(new),'matching WLM files')

if __name__=='__main__':main()
