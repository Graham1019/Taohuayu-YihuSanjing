"""Click through the Quyuan study page and compare saved poses to the fixed slate."""
import argparse
import json
import math
from pathlib import Path
import re
import subprocess
import sys

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parents[1]/'westlake'/'lens-regression'))
from route import Replay

# A repeat of the independent reference order catches accidental button swaps.
names=('flight peak side back2 frond blade-top root green-toward lee-rear lee-shore '
       'bay post step frame handle plaque eave tile row-over hollow-right').split()

def script():
    r=Replay(1600,900,['--lake','tea','--season','2','--hour','0','--weather','0'])
    r.key(32)
    r.key('P')
    r.mark(1)
    r.click(364,103)
    r.mark(2)
    for i,key in enumerate(names):
        if i<10:
            r.choose(i)
        else:
            r.click(146+(i%2)*202,341+30*((i-10)//2))
            r.barrier()
        r.photo(key)
        if key in ('flight','blade-top','handle'):r.mark(i+10)
    r.key('P')
    r.key("'")
    r.photo('flight')
    r.key(';')
    r.photo('hollow-right')
    r.key('P')
    r.mark(39)
    r.click(364,103)
    r.choose(12)
    r.photo('retake-K1A1566')
    r.mark(40)
    return r

def run(exe,out):
    out.mkdir(parents=True,exist_ok=False)
    r=script()
    (out/'visit.txt').write_text(r.script(),encoding='ascii')
    args=[exe,*r.options,'--hidden','--silent','--no-vsync','--width','1600','--height','900',
          '--seconds',str(7+math.ceil(r.time)),'--log','visit.csv','--replay','visit.txt',
          '--stills','ui','--album','negatives']
    with (out/'viewer.log').open('wb') as f:
        subprocess.run(args,cwd=out,stdout=f,stderr=subprocess.STDOUT,timeout=90,check=True)
    log=(out/'viewer.log').read_text(encoding='utf8')
    if 'GL_errors=0' not in log:raise ValueError(log[-512:])
    slate={}
    for line in (here/'stations.txt').read_text(encoding='utf8').splitlines():
        fields=line.split()
        if fields and fields[0] in names:slate[fields[0]]=list(map(float,fields[7:14]))
    photos=re.findall(r'^\S+ photo (.+?\.png)$',(out/'visit.csv.events').read_text(encoding='utf8'),re.M)
    if len(photos)!=len(r.photos):raise ValueError((photos,r.photos))
    reference=None
    summary=[]
    for key,file in zip(r.photos,photos):
        data=json.loads((out/Path(file).with_suffix('.json')).read_text(encoding='utf8'))
        tag='quyuan-'+key if key in names else key
        if data['last_bookmark']!=tag or data['walking'] or data['aboard']:raise ValueError(tag)
        if reference is None:reference=data
        for k in ('time_s','season_weights','weather_weights','light_weights','sun','exposure',
                  'sky_id','time_of_day_id','extinction_scale','bridge_visitors','west_lake_seed'):
            if data[k]!=reference[k]:raise ValueError((tag,k,data[k],reference[k]))
        if key in slate:
            row=slate[key]
            v=[b-a for a,b in zip(row[:3],row[3:6])]
            unit=[x/math.hypot(*v) for x in v]
            error=math.dist(unit,data['forward'])
            drift=math.dist(row[:3],data['eye_m'])
            if error>.0004 or drift>.0002 or abs(data['vertical_fov_degrees']-row[6])>.001:
                raise ValueError((tag,error,drift))
            summary.append(dict(name=tag,photo=file,ray_error=error,displacement_m=drift))
    (out/'visits.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf8')
    print(f'{len(names)} clicks, 2 wraparounds, return to 1566, GL_errors=0')

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe',type=Path)
    ap.add_argument('out',type=Path)
    a=ap.parse_args()
    run(a.exe.resolve(),a.out.resolve())
