"""Compile near, reverse and time/weather checks without modifying the original survey."""
from pathlib import Path
from itertools import product
import argparse
art=Path(__file__).resolve().parents[2]/'art'

def custom():
    def read(path,prefix=''):
        return [prefix+line for line in (art/path).read_text().splitlines()
                if line.strip() and not line.startswith('#')]
    rows=[]
    for table in ['oblique','seams','weather']:
        rows+=read('architecture/'+table+'.txt')
    rows+=read('bridges/stations.txt','bridge-')
    for s in read('botany/stations.txt'):
        t=s.split();rows.append(s)
        assert t[5]=='0'
        t[5]='1';t[0]+='-clay';rows.append(' '.join(t))
    for name in ['bridge-qy-soffit','pond-cup']:
        src=next(x.split() for x in rows if x.startswith(name+' '))
        for w,h in product(range(4),range(3)):
            if w==0 and h==0:continue
            t=src.copy();t[0]+=f'-{w}-{h}';t[3]=str(w);t[4]=str(h)
            rows.append(' '.join(t))
    assert len({r.split()[0].casefold() for r in rows})==len(rows)
    return rows
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('file',type=Path)
    a=p.parse_args()
    tasks=custom()
    a.file.parent.mkdir(parents=True,exist_ok=True)
    a.file.write_text('\n'.join(tasks)+'\n',encoding='utf-8')
    print(len(tasks),'stations')
