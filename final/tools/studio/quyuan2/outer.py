"""Compare the outer shadow pass with and without inner-volume rejection.

The only changed variable within a pair is WL_KEEP_INNER_SHADOW. Both
passes run in the same order at 1920x1080, including for historic poses.
Pass a film.py route.txt as --slate for a moving camera. Retain any
mismatches in the output directory. No output image is recompressed.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import unicodedata

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
import retake

counters=('triangles','draws','instances')

def survey(exe,out,slate,eco,keep):
    out.mkdir()
    env=retake.viewer_env()
    if keep:env['WL_KEEP_INNER_SHADOW']='1'
    cmd=[exe,'--hidden','--silent','--no-vsync','--clean','--width','1920',
         '--height','1080','--slate',slate,'--survey',out]
    if eco:cmd.append('--eco')
    log=out/'survey.log'
    with log.open('wb') as f:
        subprocess.run(cmd,env=env,cwd=out,stdout=f,stderr=subprocess.STDOUT,check=True,timeout=1800)
    result=log.read_text(encoding='utf-8')
    if 'GL_errors=0' not in result:raise RuntimeError(log)
    for line in result.splitlines():
        if 'daylight blocks ' in line:
            a,b=map(int,line.split('daylight blocks ')[1].split()[0].split('/'))
            if a!=b or a==0:raise RuntimeError(log)
    return retake.read(out/'stations.csv')

def compare(exe,out,entries,eco,keep_frames):
    parent=out/('eco' if eco else 'art')
    parent.mkdir()
    slate=out/'route.txt'
    a,b=parent/'full',parent/'trim'
    before=survey(exe,a,slate,eco,True)
    after=survey(exe,b,slate,eco,False)
    return audit(parent,entries,before,after,keep_frames)

def audit(parent,entries,before,after,keep_frames):
    a,b=parent/'full',parent/'trim'
    expected={'eco':'balanced','art':'art'}[parent.name]
    if len(before)!=len(entries) or len(after)!=len(entries):
        raise RuntimeError('Incomplete survey')
    rows=[]
    for left,right,entry in zip(before,after,entries):
        key=entry.split()[0]
        if key!=left['frame'] or left.keys()!=right.keys():raise ValueError(key)
        for k in left:
            if k not in counters and left[k]!=right[k]:
                raise ValueError((key,k,left[k],right[k]))
        if left['quality']!=expected or (left['width'],left['height'])!=('1920','1080'):
            raise ValueError((key,'quality or viewport'))
        x,y=(p/(key+'.ppm') for p in (a,b))
        if min(x.stat().st_size,y.stat().st_size)<1920*1080*3:raise ValueError((key,'PPM'))
        m,n=retake.sha(x),retake.sha(y)
        delta={k:int(left[k])-int(right[k]) for k in counters}
        rows.append(dict(frame=key,quality=expected,old=left['triangles'],new=right['triangles'],
                         saved=delta['triangles'],draws=delta['draws'],instances=delta['instances'],
                         identical=int(m==n),before=m,after=n))
        if m==n and not keep_frames:
            x.unlink()
            y.unlink()
    retake.save(parent/'audit.csv',rows)
    saved=sum(r['saved'] for r in rows)/len(rows)
    draws=sum(r['draws'] for r in rows)/len(rows)
    print(parent.name,len(rows),'frames,',sum(r['identical'] for r in rows),'exact,',
          round(saved,1),'triangles and',round(draws,1),'draws saved per frame',flush=True)
    return all(r['identical'] and min(r['saved'],r['draws'],r['instances'])>=0 for r in rows)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path)
    p.add_argument('out',type=Path)
    pick=p.add_mutually_exclusive_group()
    pick.add_argument('--historic',action='store_true',help='Use the 364 source survey poses')
    pick.add_argument('--slate',type=Path,default=here/'stations.txt')
    p.add_argument('--keep-frames',action='store_true')
    args=p.parse_args()
    if args.historic:
        entries=[r['input'] for r in retake.read(retake.source/'baseline.csv')]
    else:
        entries=[r.strip() for r in args.slate.read_text(encoding='utf-8-sig').splitlines()
                 if r.strip() and not r.lstrip().startswith('#')]
    seen=set()
    for r in entries:
        key=unicodedata.normalize('NFC',r.split()[0]).casefold()
        if key in seen or '/' in key or '\\' in key or ':' in key or key in ('.','..'):
            p.error('Duplicate or invalid frame identifier '+key)
        seen.add(key)
    if not entries:p.error('Empty slate')
    exe=args.exe.resolve()
    binary=retake.sha(exe)
    out=args.out.resolve()
    out.mkdir(parents=True)
    (out/'binary.sha256').write_text(binary+'\n',encoding='ascii')
    (out/'route.txt').write_text('\n'.join(entries)+'\n',encoding='utf-8')
    ok=[compare(exe,out,entries,eco,args.keep_frames) for eco in (False,True)]
    if binary!=retake.sha(exe):raise RuntimeError('Executable changed during test')
    if not all(ok):sys.exit('Difference detected. See audit.csv and retained PPM pairs.')

if __name__=='__main__':main()
