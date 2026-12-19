"""Query the live GL data stores in a dedicated non-benchmark process.
The counts cover the lake, shared render targets and shared textures. They
exclude the driver, pipelines, allocation padding, window swap chain, UI and
the parked garden's separate mesh buffers. They are not a VRAM measurement.
"""
import argparse,os,subprocess
from pathlib import Path
from retake import sha,read,save

columns='kind name objects mip width height layers samples bits internal_format bytes'.split()
def collect(log):
    lines=log.read_text().splitlines()
    if 'WL_STORE_END' not in lines or not any('GL_errors=0' in x for x in lines):
        raise ValueError('No complete GL inventory in '+str(log))
    rows=[]
    for line in lines:
        if not line.startswith('WL_STORE '):continue
        fields=line.split()[1:]
        if len(fields)!=len(columns):raise ValueError(line)
        row=dict(zip(columns,fields[:2]+list(map(int,fields[2:]))))
        if row['bytes']<=0 or row['objects']<=0:raise ValueError(line)
        if row['kind']!='buffer':
            size=row['width']*row['height']*row['layers']*row['samples']*row['bits']
            if (size+7)//8!=row['bytes']:raise ValueError(line)
        rows.append(row)
    check={(r['name'],r['mip']) for r in rows}
    if len(rows)!=len(check) or not {('swatches',9),('indirect',0),('spectrum',0),('mirror',0),('hdr',0)}<=check:
        raise ValueError('Incomplete, duplicate or changed storage layout')
    return rows

def capture(app,root,view,weather,hour,quality,profile=None):
    out=root/(view+'-'+quality)
    out.mkdir(parents=True)
    log=out/'console.txt'
    args=[str(app),'--silent','--hidden','--no-vsync','--seconds','2','--log','samples.csv']
    if profile is None:
        args+=['--width','1920','--height','1080','--lake',view,'--season','1',
               '--weather',str(weather),'--hour',str(hour)]
        if quality=='eco':args+=['--eco']
    else:
        args+=['--restore',str(profile.resolve())]
    env=os.environ.copy()
    for k in ('WL_DISTANCE_ONLY','WL_MATERIAL_RIG_DIR','WL_INSPECT'):env.pop(k,None)
    env['WL_GL_INVENTORY']='1'
    with log.open('wb') as stream:
        subprocess.run(args,stdout=stream,stderr=subprocess.STDOUT,check=True,timeout=120,cwd=out,env=env)
    rows=collect(log);save(out/'storage.csv',rows)
    frames=read(out/'samples.csv')
    if not frames or {(int(r['width']),int(r['height']),int(r['msaa'])) for r in frames}!={(1920,1080,4 if quality=='art' else 0)}:
        raise ValueError('Framebuffer mismatch')
    params=dict(s.split('=',1) for s in (out/'samples.csv.txt').read_text().splitlines() if '=' in s)
    if profile and params.get('profile_restored')!='1':
        raise ValueError('Camera profile changed')
    summary=dict(bookmark=view,weather=weather,hour=hour,quality=quality,revision=params['revision'],
        binary=sha(app),gl=params['api'],renderer=params['renderer'])
    for kind in ('buffer','texture','renderbuffer'):
        entries=[r for r in rows if r['kind']==kind]
        summary[kind+'_count']=sum(r['objects'] for r in entries if r['mip']==0)
        summary[kind+'_bytes']=sum(r['bytes'] for r in entries)
    summary['total_bytes']=sum(r['bytes'] for r in rows)
    summary['mip_bytes_above_level0']=sum(r['bytes'] for r in rows if r['mip']>0)
    print(view,quality,summary['total_bytes'],'bytes in observed GL stores')
    return summary

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app',type=Path);parser.add_argument('out',type=Path)
    opt=parser.parse_args()
    results=[capture(opt.app.resolve(),opt.out,view,weather,hour,q)
        for view,weather,hour in [('quyuan-lotus',1,2),('retake-K1A1575',0,0)]
        for q in ('art','eco')]
    save(opt.out/'inventory.csv',results)
