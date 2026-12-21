"""Run actual hidden-window GL survey frames, checking size, camera, GL and lossless storage."""
import argparse,csv,hashlib,subprocess,os,sys,time
from pathlib import Path
from collections import defaultdict
source=Path(__file__).resolve().parents[2]/'art/survey'
def read(path):
    return list(csv.DictReader(path.read_text(encoding='utf-8-sig').splitlines()))
def save(path,rows):
    with path.open('w',encoding='utf-8-sig',newline='') as out:
        w=csv.DictWriter(out,list(rows[0]));w.writeheader();w.writerows(rows)
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def viewer_env(**overrides):
    """Start paired measurements without inheriting an unrelated debug pass."""
    debug=('WL_DISTANCE_ONLY','WL_TRACE_DETAILS','WL_INSPECT','WL_MATERIAL_RIG_DIR',
           'WL_FULL_SHADOW_CUT','WL_KEEP_INNER_SHADOW','WL_NO_CANOPY_DEPTH',
           'WL_KEEP_PLANT_ORDER','WL_GL_INVENTORY','WL_TRAIL_TRACE')
    env={k:v for k,v in os.environ.items() if k not in debug}
    env.update(overrides)
    return env

def main():
    from PIL import Image
    import numpy as np
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path);parser.add_argument('output',type=Path)
    parser.add_argument('keys',nargs='*')
    parser.add_argument('--slate',type=Path);parser.add_argument('--size',default='1920x1080')
    parser.add_argument('--eco',action='store_true')
    parser.add_argument('--detail',action='store_true',help='Use the documented extra controls, with their recorded sizes')
    parser.add_argument('--all-stations',action='store_true',help='Base survey plus selected supplementary views')
    parser.add_argument('--old',action='store_true',help='Disable lens promotion only')
    parser.add_argument('--trace',action='store_true')
    parser.add_argument('--keep-ppm',action='store_true')
    a=parser.parse_args()
    exe=a.exe.resolve()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    cameras={r['frame']:r for r in read(source/'baseline.csv')}
    extra={}
    if a.detail or a.all_stations:
        from catalogue import prepare
        extra=prepare()[2]
    if a.all_stations and (a.keys or a.slate or a.detail):
        parser.error('Use --all-stations by itself to select cameras')
    jobs=defaultdict(list)
    if a.slate:
        wh=tuple(map(int,a.size.split('x')))
        jobs[wh]=[r for r in a.slate.read_text().splitlines() if r and not r.startswith('#')]
    full={**cameras,**extra}
    selected=a.keys or ([] if a.slate else extra if a.detail else full)
    for k in selected:
        b=full[k];jobs[int(b['width']),int(b['height'])].append(b['input'])
    # A mixed survey can include hand-authored and catalogue stations.
    # Catch collisions before the runtime creates any image (case-insensitive
    # filesystems on macOS and Windows, and canonically equivalent names).
    import unicodedata
    seen={}
    for pool in jobs.values():
        for row in pool:
            key=row.split()[0]
            folded=unicodedata.normalize('NFC',key).casefold()
            if folded in seen:
                parser.error(f"Conflicting capture names {seen[folded]} and {key}")
            seen[folded]=key
    if not seen:parser.error("No camera rows to capture")
    records=[];env=os.environ.copy()
    if not exe.is_file():parser.error('Executable does not exist')
    binary=sha(exe)
    if a.old:env['WL_DISTANCE_ONLY']='1'
    if a.trace:env['WL_TRACE_DETAILS']='1'
    for (w,h),pool in jobs.items():
        for i in range(0,len(pool),60):
            lines=pool[i:i+60]
            batch=out/(f'{w}x{h}-{i//60}');batch.mkdir(exist_ok=True)
            path=batch/'slate.txt';path.write_text('\n'.join(lines)+'\n')
            args=[exe,'--hidden','--silent','--no-vsync','--clean','--width',str(w),'--height',str(h),'--slate',path,'--survey',batch]
            if a.eco:args+=['--eco']
            log=batch/'survey.log'
            with log.open('w') as f:
                subprocess.run(args,env=env,check=True,stdout=f,stderr=subprocess.STDOUT,timeout=300,cwd=batch)
            assert 'GL_errors=0' in log.read_text(),log
            r=read(batch/'stations.csv')
            assert len(r)==len(lines)
            for x,line in zip(r,lines):
                key=x['frame']
                assert key==line.split()[0] and (int(x['width']),int(x['height']))==(w,h)
                assert x['bridge_visitors']=='0'
                if key in cameras:
                    for field in 'seed spring summer autumn winter weather hour study sim_s width height eye_x eye_y eye_z dir_x dir_y dir_z fov_y focus_m aperture bridge_visitors extinction_scale'.split():
                        assert abs(float(cameras[key][field])-float(x[field]))<1e-5,(field,key,cameras[key][field],x[field])
                path=batch/(key+'.ppm');png=out/(key+'.png')
                with Image.open(path) as im:
                    assert im.size==(w,h) and im.mode=='RGB' and np.array(im).std()>1
                    im.save(png,compress_level=2)
                    with Image.open(png) as check:assert im.tobytes()==check.tobytes()
                x.update(slate=line,sha256=sha(png),ppm=sha(path),binary=binary)
                if not a.keep_ppm:path.unlink()
                records.append(x)
            print(batch,len(r),len(records),flush=True)
    if binary!=sha(exe):raise RuntimeError('Executable changed during survey')
    save(out/'stations.csv',records)
if __name__=='__main__':main()
