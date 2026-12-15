"""Review wall frames and transient costs. Durations in milliseconds, RSS in MiB."""
import argparse
import csv
import json
import math
import re
import statistics
from pathlib import Path

def q(values,p):
    """Sample quantile with linear interpolation on index (n - 1) * p."""
    if not values:return -1.
    v=sorted(values);i=p*(len(v)-1);j=int(i)
    return v[j]+(i-j)*(v[min(j+1,len(v)-1)]-v[j])

def write(path,rows):
    if rows:
        with path.open('w',encoding='utf8',newline='') as f:
            w=csv.DictWriter(f,fieldnames=list(rows[0]))
            w.writeheader()
            for row in rows:w.writerow({k:round(v,5) if isinstance(v,float) else v for k,v in row.items()})

def load(path):
    with path.open(newline='') as f:
        for row in csv.DictReader(f):
            r={k:float(v) for k,v in row.items()}
            r['flowers']=sum(r['flower'+str(l)] for l in range(3))
            r['leaves']=sum(r['leaf'+str(l)] for l in range(3))
            r['wind']=math.hypot(r['wind_x'],r['wind_z'])
            r['retained']=r['flying']+r['grounded']
            if int(r['retained'])>4096 or int(r['released']-r['recycled'])!=int(r['retained']):
                raise ValueError(f'Particle invariant failed in {path} frame {r["index"]}')
            if not all(map(math.isfinite,r.values())) or r['visible']>r['trees']:
                raise ValueError(f'Nonfinite/invalid frame in {path}')
            yield r

def describe(label,rows):
    def col(k):return [x[k] for x in rows]
    dt=col('frame_ms')
    gpu=[v for v in col('gpu_ms') if v>0]
    result=dict(label=label,n=len(dt),seconds=sum(dt)*.001,fps=1000/statistics.mean(dt),
                p50=q(dt,.50),p95=q(dt,.95),p99=q(dt,.99),worst=max(dt),
                gt16=sum(t>16.67 for t in dt),gt33=sum(t>33.33 for t in dt),
                gt50=sum(t>50 for t in dt),gt100=sum(t>100 for t in dt),
                cpu_p50=q(col('cpu_submit_ms'),.50),cpu_p95=q(col('cpu_submit_ms'),.95),
                swap_p50=q(col('swap_ms'),.50),gpu_valid=len(gpu),gpu_p50=q(gpu,.50),gpu_p95=q(gpu,.95))
    for field in ('trees','visible','tree0','tree1','tree2','flower0','flower1','flower2','flowers',
                  'leaf0','leaf1','leaf2','leaves','draws','shadow_draws','triangles','shadow_triangles',
                  'instance_bytes','flying','grounded','retained','rss_mib','wind'):
        vals=col(field)
        result[field]=statistics.median(vals)
        if field in ('trees','visible','draws','triangles','flowers','leaves','instance_bytes','flying','grounded','retained','rss_mib','wind'):
            result[field+'_min']=min(vals)
            result[field+'_max']=max(vals)
    for field in ('released','recycled','blocked'):result[field]=rows[-1][field]
    return result

def analyse(folder):
    data=json.loads((folder/'conditions.json').read_text())
    summary=[];switches=[];cycles=[];missing=[]
    for label,scenario,n,duration,_ in data['matrix']:
        path=folder/(label+'.csv')
        if not path.exists():missing.append(label);continue
        frames=list(load(path))
        meta=dict(s.split('=',1) for s in (folder/(label+'.csv.txt')).read_text().splitlines())
        console=(folder/(label+'.log')).read_text()
        if 'GL_errors=0' not in console or frames[-1]['start_s']<duration-.5:
            raise ValueError('Incomplete run '+label)
        if any(f['width']!=1920 or f['height']!=1080 for f in frames):
            raise ValueError('Size changed '+label)
        if scenario=='wide' and any(f['visible']!=n for f in frames):
            raise ValueError('Not all crowns in frustum '+label)
        if scenario in ('wind','cycles','mixed') and max(f['flying'] for f in frames)<1:
            raise ValueError('Failed wind exercise '+label)
        active=[f for f in frames if f['start_s']>=data['warmup_s']]
        s=describe(label,active)
        s.update(boot_ms=float(meta['boot_ms']),first_swap_ms=float(re.search(r'First swap ([.0-9]+)',console).group(1)),
                 first_ms=frames[0]['frame_ms'],all_ms_max=max(f['frame_ms'] for f in frames),
                 all_gt33=sum(f['frame_ms']>33.33 for f in frames),all_gt100=sum(f['frame_ms']>100 for f in frames))
        first=[f for f in frames if f['bloom_s']>=0] if scenario in ('bloom','mixed') else []
        s.update(b_start_s=first[0]['start_s'] if first else -1,b_first_ms=first[0]['frame_ms'] if first else -1,
                 b_half_s_max=max([f['frame_ms'] for f in first if f['start_s']<2.5] or [-1]))
        for key in ('quality','shadow','samples','vsync_requested','cache','query_bits'):s[key]=meta[key]
        summary.append(s)
        if scenario=='scale':
            events=(folder/(label+'.csv.events')).read_text()
            measured=iter(re.findall(r'scale (\d+) cpu_ms ([0-9.]+)',events))
            for before,after in zip(frames,frames[1:]):
                if after['trees']==before['trees']:continue
                count,setup=next(measured)
                assert int(count)==after['trees']
                switches.append(dict(at=after['start_s'],old=int(before['trees']),new=int(count),setup_ms=float(setup),
                                     total_ms=after['frame_ms'],cpu_ms=after['cpu_submit_ms'],gpu_ms=after['gpu_ms'],
                                     bytes=after['instance_bytes']))
        if scenario=='cycles':
            for i in range(0,duration,10):
                rows=[f for f in frames if i<=f['start_s']<i+10]
                cycles.append(describe(f'{i}-{i+10}s',rows))
        print(f"{label:16s} {s['p50']:6.2f} / {s['p95']:6.2f} / {s['p99']:6.2f} ms, {s['fps']:6.1f} FPS, {s['visible_min']:g}..{s['visible_max']:g} trees, {s['flying_max']:g} flying")
    write(folder/'summary.csv',summary)
    write(folder/'transitions.csv',switches)
    write(folder/'cycles.csv',cycles)
    if missing:print('Not sampled:',', '.join(missing))

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    analyse(cli.parse_args().folder)
