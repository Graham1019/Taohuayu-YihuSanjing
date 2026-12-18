"""Independent GL stress profiles. Compatible with the original benchmark schema.

For four-way lens isolation point --exe at the exact B1 comparison binary,
retaining the untouched assets alongside. The live tests keep original visitor
settings. Do not pool these rows with the historical 28 routes.
"""
import argparse,csv,hashlib,math,os,json,subprocess,time
from pathlib import Path
from statistics import fmean

extra=[
    ('long','retake-K1A1575',2,0,0),
    ('veins','retake-T02',1,1,0),
    ('reed','quyuan-lotus',1,0,0),
    ('glow','retake-O02',2,0,2),
    ('white','retake-K1A1566',3,3,0),
    ('reed-rain','quyuan-lotus',1,1,2),
    ('downpour','sudi-walk',1,1,2),
    ('near-walk','sudi-walk',1,0,0),
    ('tiled','leifeng-roof',2,0,1),
    ('needle','peak-teaFront',2,0,0),
]
def quant(a,p):
    return sorted(a)[max(0,math.ceil(len(a)*p)-1)]
def capture(parent,exe,case,q,seconds,mode,suffix,size):
    key,view,season,sky,hour=case
    name=f'{key}-{q}-{mode}{suffix}'
    folder=parent/name;folder.mkdir(parents=True,exist_ok=False)
    width,height=size
    args=['--hidden','--no-vsync','--width',str(width),'--height',str(height),'--seconds',str(seconds),
        '--log','frames.csv','--wave','headless.wav','--lake',view,'--season',str(season),
        '--weather',str(sky),'--hour',str(hour)]
    if q=='eco':args.append('--eco')
    env=os.environ.copy()
    for arg in ['WL_INSPECT','WL_TRACE_DETAILS','WL_DISTANCE_ONLY']:env.pop(arg,None)
    if mode=='distance':env['WL_DISTANCE_ONLY']='1'
    begin=time.time()
    with (folder/'console.txt').open('wb') as out:
        subprocess.run([exe,*args],env=env,cwd=folder,stdout=out,stderr=subprocess.STDOUT,check=True,timeout=seconds+95)
    log=(folder/'console.txt').read_text()
    assert 'GL_errors=0' in log,log[-1000:]
    meta=dict(line.split('=',1) for line in (folder/'frames.csv.txt').read_text().splitlines() if '=' in line)
    assert meta['recording']=='0' and meta['vsync_requested']=='0'
    pcm=folder/'headless.wav';nbytes=pcm.stat().st_size
    assert nbytes>178000*seconds
    pcm.unlink()
    with (folder/'frames.csv').open() as f:rows=list(csv.DictReader(f))
    assert {(int(r['width']),int(r['height'])) for r in rows}=={(width,height)}
    assert {int(r['msaa']) for r in rows}=={0 if q=='eco' else 4}
    assert {int(r['shadow_size']) for r in rows}=={1536 if q=='eco' else 3072}
    valid=[r for r in rows if float(r['start_s'])>=1.]
    assert valid and float(valid[-1]['start_s'])>seconds-.5 and {int(r['world']) for r in valid}=={3}
    data=dict(test=name,caption=view,seconds=seconds,world=3,skip=1.,lens=mode,source=meta['revision'],
        sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),binary=exe.name,arguments=args,pcm_bytes=nbytes,
        started=time.strftime('%Y-%m-%dT%H:%M:%S%z',time.localtime(begin)),settings=meta)
    (folder/'run.json').write_text(json.dumps(data,indent=2)+'\n')
    def field(k):return [float(r[k]) for r in valid]
    d=field('frame_ms');threshold=16.67 if q=='eco' else 33.33
    rec=dict(run=name,quality=q,mode=mode,fov=valid[0]['fov'],width=width,height=height,frames=len(valid),
        P50=quant(d,.50),P95=quant(d,.95),P99=quant(d,.99),max_ms=max(d),mean_ms=fmean(d),
        over_budget=sum(v>threshold for v in d),limit=threshold,ok=quant(d,.95)<=threshold)
    for k in ['cpu_submit_ms','gpu_ms','thread_cpu_ms','swap_ms','rss_mib','draws','main_draws','triangles',
              'main_triangles','shadow_triangles','main_instances','mirror_instances','total_instances','instance_bytes']:
        a=field(k);rec[k+'_p50']=quant(a,.5);rec[k+'_p95']=quant(a,.95);rec[k+'_max']=max(a)
    print(name,'P95',rec['P95'],'limit',threshold,'main',rec['main_triangles_p50'],'fps',round(1000/fmean(d),2),flush=True)
    return rec
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exe',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--seconds',type=float,default=18)
    p.add_argument('--only',nargs='+',default=[])
    p.add_argument('--isolate',action='store_true')
    p.add_argument('--size',default='1920x1080')
    opt=p.parse_args()
    size=tuple(map(int,opt.size.split('x')))
    plan=[(extra[0],'art',s,'-'+str(j+1)) for j,s in enumerate(['distance','projected','projected','distance'])] if opt.isolate else [
        (case,q,'projected','') for case in extra if not opt.only or case[0] in opt.only for q in ['art','eco']]
    if not plan:p.error('no profiles selected')
    records=[]
    for case,q,mode,suffix in plan:
        records.append(capture(opt.out,opt.exe.resolve(),case,q,opt.seconds,mode,suffix,size))
        with (opt.out/'profiles.csv').open('w',newline='') as f:
            w=csv.DictWriter(f,list(records[0]));w.writeheader();w.writerows(records)
if __name__=='__main__':main()
