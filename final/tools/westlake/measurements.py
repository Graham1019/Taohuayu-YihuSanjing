"""Summarize sample.py CSVs without modifying any raw measurements. Python 3.9+."""
import argparse,csv,hashlib,json,math,re
from pathlib import Path
from statistics import fmean
from sample import matrix

def read(path):
    with path.open(encoding='utf-8-sig') as stream:
        return list(csv.DictReader(stream))

def table(path,data):
    if not data:return
    with path.open('w',encoding='utf-8-sig',newline='') as f:
        writer=csv.DictWriter(f,list(data[0]),lineterminator='\n')
        writer.writeheader()
        for row in data:
            writer.writerow({k:round(v,6) if isinstance(v,float) else v for k,v in row.items()})

def quantile(sorted_values,p):
    # Nearest rank. One observation contributes one frame, including slow frames.
    return sorted_values[max(0,math.ceil(p*len(sorted_values))-1)]

def column(frames,key):
    return [float(f.get(key,-1)) for f in frames]

def collect(directory):
    run=json.loads((directory/'run.json').read_text(encoding='utf-8'))
    name,settings=run['test'],run['settings']
    rows=read(directory/'frames.csv')
    frames=[r for r in rows if float(r['start_s'])>=run['skip']]
    assert frames and all(r['width']=='1920' and r['height']=='1080' for r in rows)
    assert float(frames[-1]['start_s'])>=run['seconds']-.5
    assert not any(float(f['frame_ms'])<0 or not math.isfinite(float(f['frame_ms'])) for f in frames)
    if run['world'] is not None:
        assert {int(f['world']) for f in frames}=={run['world']},(name,'wrong world')
    d=sorted(column(frames,'frame_ms'))
    art=settings['quality']=='full'
    assert {int(f['msaa']) for f in frames}=={4 if art else 0}
    assert {int(f['shadow_size']) for f in frames}=={3072 if art else 1536}
    target=33.33 if art else 16.67
    summary=dict(test=name,caption=run['caption'],quality=settings['quality'],samples=len(frames),discarded=len(rows)-len(frames),
        seconds=sum(d)*.001,avg_fps=1000/fmean(d),mean_ms=fmean(d),
        p50_ms=quantile(d,.5),p95_ms=quantile(d,.95),p99_ms=quantile(d,.99),worst_ms=max(d),
        over_16_67=sum(x>16.67 for x in d),over_33_33=sum(x>33.33 for x in d),
        over_50=sum(x>50 for x in d),over_100=sum(x>100 for x in d),p95_target=target,
        within_target=quantile(d,.95)<=target,boot_ms=float(settings['boot_ms']))
    for key in ['thread_cpu_ms','gpu_ms','cpu_submit_ms','swap_ms','rss_mib','draws','shadow_draws','triangles',
                'instance_bytes','main_instances','mirror_instances','visible','mesh_vaos','total_instances',
                'flakes','flying','drift_air','drift_water','floor_leaves','eave_drops','tea_vapor','lake_rings','root_stamps']:
        values=sorted(x for x in column(frames,key) if x>=0)
        if key in ('gpu_ms','thread_cpu_ms','rss_mib'):summary[key+'_samples']=len(values)
        summary[key+'_mean']=fmean(values) if values else None
        summary[key+'_p95']=quantile(values,.95) if values else None
        summary[key+'_max']=max(values) if values else None
    def point(f,keys):return [float(f[k]) for k in keys.split()]
    eyes=[point(f,'eye_x eye_y eye_z') for f in rows]
    start=rows[0]
    summary.update(reflection=frames[-1]['reflection_w']+'×'+frames[-1]['reflection_h'],
        camera_at_end=' '.join(frames[-1]['eye_'+s] for s in 'xyz'),
        optical_m=sum(math.dist(a,b) for a,b in zip(eyes,eyes[1:])),
        min_y=min(x[1] for x in eyes),max_y=max(x[1] for x in eyes),
        worlds='/'.join(sorted(set(r['world'] for r in rows))),
        sites='/'.join(sorted(set(r['site'] for r in rows if 'site' in r))),
        boat_m=max(column(rows,'boat_m')),revision=run['source'],sha256=run['sha256'])
    if name.startswith('row-'):
        assert summary['boat_m']>528.7 and rows[-1]['aboard']=='0' and rows[-1]['bookmark']=='landing-su'
    if name.startswith('cross-'):assert summary['optical_m']>1940,name
    if name.startswith('dyke-'):assert summary['optical_m']>90,name
    if name.startswith('tour-'):assert all(str(i) in summary['sites'].split('/') for i in range(10))
    if name.startswith('bird-'):assert summary['optical_m']>100
    if name.startswith('ab-'):
        for k in ('eye_x','eye_y','eye_z','dir_x','dir_y','dir_z','fov','trees','msaa','shadow_size','spring'):
            samples=set(column(frames,k))
            if len(samples)!=1:raise RuntimeError((name,k,'camera or state not stationary'))
            summary[k]=samples.pop()
    passes=[]
    if settings['gpu_queries']=='sections':
        for stage in ('shadow','mirror','main','water','post'):
            m=dict(test=name,stage=stage)
            for kind in ('submit','gpu'):
                v=sorted(x for x in column(frames,kind+'_'+stage+'_ms') if x>=0)
                m[kind+'_count']=len(v)
                m[kind+'_p50_ms']=quantile(v,.5) if v else None
                m[kind+'_p95_ms']=quantile(v,.95) if v else None
                m[kind+'_avg_ms']=fmean(v) if v else None
            passes.append(m)
    worst=[]
    for f in sorted(frames,key=lambda f:-float(f['frame_ms']))[:10]:
        worst.append(dict(test=name,**{k:f.get(k,'') for k in ('index','start_s','frame_ms','gpu_ms','thread_cpu_ms',
            'cpu_submit_ms','swap_ms','bookmark','world','site','eye_x','eye_y','eye_z','draws','triangles','main_instances',
            'instance_bytes','roof','flakes','root_stamps','passage','passage_time') if k!='roof'}))
    doors=[]
    if name.startswith('door-'):
        log=(directory/'frames.csv.events').read_text().splitlines()
        def moment(label):
            return float(next(l.split()[0] for l in log if l.split(maxsplit=1)[1].startswith(label)))
        origin=moment('first loop')
        prepare=moment('preparing westlake')
        for i in range(1,7):
            key=f'passage {i} '
            into=i%2==1
            begin=moment(key+'accepted from '+('islet' if into else 'westlake'))
            response=moment(key+'first response swap')
            handover=moment(key+'first target swap')
            finish=moment(key+'settled')
            local=[(j,f) for j,f in enumerate(rows) if f['passage']==str(i)]
            assert local and any(int(f['world'])==(3 if into else 0) for _,f in local)
            # frame_ms spans swaps. Reconstruct the estimated swap of the
            # first opening-frame with nonzero transmittance from timestamps.
            j=next(j for j,f in local if float(f['passage_time'])>1.06)
            opening=origin+float(rows[j+1]['start_s'])
            assert begin<response<handover<opening<finish
            doors.append(dict(test=name,n=i,visit='首次入湖' if i==1 else '再次入湖' if into else '返回桃花屿',
                 response_ms=(response-begin)*1000,first_target_swap_ms=(handover-begin)*1000,
                 reveal_started_ms_est=(opening-begin)*1000,interactive_ms=(finish-begin)*1000,
                 transition_worst_frame_ms=max(float(f['frame_ms'])for _,f in local),
                 prefetch_lead_ms=(begin-prepare)*1000 if i==1 else None,
                 world_cpu_ms=(moment('westlake cpu ready')-prepare)*1000 if i==1 else None,
                 world_ready_ms=(moment('westlake warm')-prepare)*1000 if i==1 else None,
                 commit_cpu_ms=float(next(l.split()[-1]for l in log if key+'commit_ms' in l))))
    return summary,doors,passes,worst

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('--partial',action='store_true')
    args=p.parse_args()
    root=args.root
    data=[];doors=[];passes=[];worst=[];ab=[]
    for name,*_ in matrix():
        path=root/name
        if args.partial and not (path/'run.json').exists():continue
        s,t,g,z=collect(path)
        data.append(s);doors+=t;passes+=g;worst+=z
        print(name,s['samples'],'%.1f fps; p95 %.3f, p99 %.3f, peak %.3f, thread %.3f'%(s['avg_fps'],s['p95_ms'],s['p99_ms'],s['worst_ms'],s['thread_cpu_ms_mean'] or -1))
    if not data:p.error('no completed runs')
    for test in ['islet','grove']:
        trials=[s for s in data if s['test'].startswith('ab-'+test)]
        if len(trials)!=4:continue
        for k in 'eye_x eye_y eye_z dir_x dir_y dir_z fov trees msaa shadow_size spring'.split():
            assert len({t[k] for t in trials})==1,(test,k,'A/B pose or settings differ')
        for k in ('mean_ms','p50_ms','p95_ms','p99_ms','thread_cpu_ms_mean','gpu_ms_mean','rss_mib_max'):
            a1,b1,b2,a2=(t[k] for t in trials)
            if None in (a1,b1,b2,a2):continue
            ab.append(dict(scene=test,metric=k,base_1=a1,release_1=b1,release_2=b2,base_2=a2,base=(a1+a2)/2,release=(b1+b2)/2,
                           change_pct=100*((b1+b2)/(a1+a2)-1),baseline_spread_pct=200*abs(a1-a2)/(a1+a2)))
    # Remove pose-only fields from the main table. They remain in the raw logs.
    for row in data:
        for k in 'eye_x eye_y eye_z dir_x dir_y dir_z fov trees msaa shadow_size spring'.split():row.pop(k,None)
    for filename,items in [('routes',data),('passages',doors),('passes',passes),('outliers',worst),('ab',ab)]:
        table(root/(filename+'.csv'),items)
    if not args.partial:
        assert len({s['sha256'] for s in data if not s['test'].endswith('-base')})==1
        assert len({s['sha256'] for s in data if s['test'].endswith('-base')})==1
        assert len(doors)==12 and len(ab)>=10 and len(passes)==20

if __name__=='__main__':main()
