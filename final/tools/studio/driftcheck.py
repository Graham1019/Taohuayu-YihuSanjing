"""Check 3 weather ramps at three poses and the unforced snow walk.
Pass the output folder of thaw.txt followed by at least one walk folder.
Each walk uses snowvisit.txt with WL_TRAIL_TRACE=1. WL_INSPECT=15 adds
a pressure-only check in the color buffer. Baseline motion is untouched.
"""
from pathlib import Path
from collections import defaultdict
import sys,csv,math
def require(cond,msg):
    if not cond: raise ValueError(msg)
def climate(base):
    files=list(base.rglob('climate.csv'))
    require(len(files)==1,files)
    series=defaultdict(list)
    for r in csv.DictReader(files[0].open()):
        frame=r['frame']
        prefix,stage,stamp=frame.rsplit('-',2)
        require(int(stamp)==int(r['elapsed']) and stage==r['from']+r['to'],frame)
        require((base/(frame+'.png')).exists(),frame)
        w=[float(r[k]) for k in ('clear','rain','mist','falling','pack','wet')]
        require(all(0<=x<=1.00001 for x in w) and abs(sum(w[:4])-1)<1e-5,frame)
        series[prefix,stage].append([int(stamp),*w])
    require(len(series)==9,'expected 3 poses x 3 ramps')
    for stage,count in [('31',10),('03',4),('30',5)]:
        groups=[sorted(v) for (k,s),v in series.items() if s==stage]
        require(len(groups)==3 and len(groups[0])==count and all(v==groups[0] for v in groups),stage)
        data=groups[0]
        for a,b in zip(data,data[1:]):
            change=1 if stage=='03' else -1
            require(a[0]<b[0] and change*(b[-2]-a[-2])>0,(stage,a,b))
        end=data[-1]
        if stage=='31':require(end[-2]<.001 and end[-1]>.98,stage)
        if stage=='03':require(end[-2]>.89 and end[4]>.98,stage)
        if stage=='30':require(end[-2]<.05 and end[-1]<.06,stage)
        print('%s x3, t=%s -> %s, pack %.5f -> %.5f, wet %.5f -> %.5f'%(stage,data[0][0],end[0],*sum(([data[0][i],end[i]] for i in [-2,-1]),[])))
def trail(d):
    require('GL_errors=0' in (d/'run.log').read_text(),d)
    e={}
    for line in (d/'frames.csv.events').read_text().splitlines():
        if ' trail ' not in line:continue
        _,_,i,x,y,p=line.split()
        e[int(i)]=(int(x),int(y),float(p))
    require(sorted(e)==list(range(401,410)),d)
    require(e[402]==(0,0,0) and 0<e[403][1]<e[404][1] and e[404][1]>=8,d)
    require(e[406]==e[407] and e[404][2]>e[405][2]>e[406][2]>e[408][2]>e[409][2]>0,d)
    require(all((d/'shots'/(str(i)+'.ppm')).is_file() for i in e),d)
    print(d.name,'active',e[406][1],'pressure',*[e[i][2] for i in (406,407,408,409)])
    if d.name.endswith('-15'):
        import numpy as np
        from PIL import Image
        def red(i):
            rgb=np.array(Image.open(d/'shots'/(str(i)+'.ppm')),dtype=float)
            return np.where((rgb[:,:,0]>30)&(rgb[:,:,0]>1.4*rgb[:,:,1]+10),rgb[:,:,0],0)
        clean,start,pause,last=map(red,[402,406,407,409])
        require((clean>0).sum()<100 and (start>0).sum()>256,d)
        require(abs(start.sum()-pause.sum())<.03*start.sum() and last.sum()<.985*start.sum(),d)
        print('pressure pixels',*[int((f>0).sum()) for f in [clean,start,pause,last]],'DN sums',*[int(f.sum()) for f in [start,pause,last]])
if __name__=='__main__':
    require(len(sys.argv)>=3,__doc__)
    climate(Path(sys.argv[1]))
    for arg in sys.argv[2:]:trail(Path(arg))
