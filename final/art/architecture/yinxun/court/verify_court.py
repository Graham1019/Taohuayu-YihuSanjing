"""Audit only two imported masters. Never include architecture/qy-board."""
import argparse
import json
from pathlib import Path
import struct
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from verify import (load,check_buffer,format_v1,require,heights,inspect_uv,probes)

WING='东南翼 · 下檐 · '
HALL='南檐 · '
WALL='粉墙 · '
EAST='南檐东段 · '
OLD='茶舍 · 歇山 · 南瓦 · '
LAYERS={
    WING+'瓦当 · M':508,WING+'板瓦 · D':519,WING+'滴水 · D':508,
    WING+'筒瓦 · D':518,WING+'勾头收口 · F':508,WING+'滴水下沿 · F':508,
    HALL+'筒瓦当 · M':508,HALL+'仰瓦 · D':536,HALL+'椽头 · D':506,
    HALL+'滴水 · D':508,HALL+'筒瓦 · D':535,
    WALL+'仰瓦 · D':507,WALL+'勾头 · D':508,WALL+'筒瓦 · D':507}
LAYERS.update({n.replace(HALL,EAST):p for n,p in LAYERS.items() if n.startswith(HALL)})


def read(base,key):
    arrays={}
    expanded={}
    checks={}
    sources=set()
    for k in 'smdf':
        stem=key+'-'+k
        loops,meta=load(base/'wlx',stem)
        checks[stem]=check_buffer(base/'studio',stem,loops)
        b=(base/'studio/architecture'/(stem+'.wlm')).read_bytes()
        sources.add(meta['sha256'])
        nv=struct.unpack_from('<I',b,8)[0]
        vertices=np.frombuffer(b,format_v1,count=nv,offset=44)
        indices=np.frombuffer(b,'<u4',offset=44+format_v1.itemsize*nv)
        stream=vertices[indices].reshape(-1,3)
        i=0
        for ob in meta['objects']:
            n=ob['name']
            j=i+ob['triangles']
            require(n not in arrays, 'Duplicate object '+n)
            arrays[n]=loops[i:j]
            expanded[n]=stream[i:j]
            i=j
        require(i==len(loops), 'Incomplete '+stem)
    require(len(sources)==1,'Mixed masters')
    return arrays,expanded,checks

def preservation(before,after):
    obsolete={OLD+'D',OLD+'F',OLD+'筒瓦当 · M'} if OLD+'M' in before else set()
    require(set(before)-set(after)==obsolete,'Removed object')
    require(set(after)-set(before)<=set(LAYERS),'Unexpected new object')
    saved=0
    stats={}
    for name,old in before.items():
        if name in obsolete:continue
        new=after[name]
        if name.startswith('下檐 · 东瓦 · '):
            # E,U,S in WLM1. Everything south of the centre line with
            # fired-clay kind belongs to the old clipped east wing.
            old=old[~((old['k'][:,0]==7)&(old['p'][:,:,2].mean(1)>0.))]
        elif name==OLD+'M':
            old=old[old['k'][:,0]==5]
            require(len(new)==1716 and (new['part']==502).all(),'Rafter timber')
            for field in ('p','n','k','uv'):
                require(np.array_equal(new[field],old[field]),'Rafter '+field)
            # Removing the old 14-gon caps allows the exporter to use
            # MikkTSpace for this now entirely quad-based object.
            t0,t1=(v['t'].astype(int) for v in (old,new))
            require(np.array_equal(t0[:,:,3],t1[:,:,3]),'Rafter handedness')
            stats['rafter_tangent_delta']=int(abs(t1-t0).max())
            require(stats['rafter_tangent_delta']<=3,'Rafter tangent')
            continue
        elif name==WALL+'筒瓦 · D' and len(old)==2700:
            continue
        require(old.tobytes()==new.tobytes(),'Retained WLM1 stream '+name)
        saved+=len(new)
    stats['bitwise_unchanged_triangles']=saved
    stats['delta_triangles']=sum(map(len,after.values()))-sum(map(len,before.values()))
    return stats

def scale(name,a):
    part=LAYERS[name]
    require((a[:,:,12]==part).all() and (a[:,:,11]==(6 if part==506 else 7)).all(),'Material '+name)
    delta=np.diff(a[:,:,:3],axis=1)
    wt=np.linalg.norm(np.cross(delta[:,0],delta[:,1]),axis=1)*.5
    st=np.diff(a[:,:,6:8],axis=1)
    tangent=np.linalg.solve(st,delta)
    x,y=np.linalg.svd(tangent,compute_uv=False).T
    factor=np.maximum(x,1./y)
    ids=np.argsort(factor)
    p95=factor[ids[np.searchsorted(np.cumsum(wt[ids]),wt.sum()*.95)]]
    require(p95<1.30,'UV density '+name)
    result=dict(part=part,triangles=len(a),p95=round(float(p95),4),
                above_135_pct=round(float(wt[factor>1.35].sum()*100./wt.sum()),4))
    if part in (518,519,535,536,507):
        require((np.linalg.det(st)<0).all(),'Reversed course '+name)
        east=part in (518,519)
        d=tangent[:,0]
        advancing=np.average((-d[:,0] if east else d[:,1])/np.linalg.norm(d,axis=1)>.5,weights=wt)
        require(advancing>(.85 if part==507 else .91),'Upward U '+name)
        result['upslope_pct']=round(100.*float(advancing),3)
    return result

def depth(objects,label):
    rolls=objects[label+'筒瓦 · D']
    pans=objects[label+('板瓦' if label==WING else '仰瓦')+' · D']
    pitch,indices={WING:(5.242/23,range(-22,-13)),HALL:(.2403,range(-19,0)),
                   EAST:(.2403,range(1,20)),
                   WALL:(5.3/24.,range(24))}[label]
    stations=(.02,.08,.13) if label!=WALL else (.02,.14,.24,.32,.397)
    samples=[]
    for i in indices:
        for u in stations:
            def at(f):
                if label==WING:return (4.63-u,(i+f)*pitch)
                if label==EAST:return (12.159+(i-f)*pitch,-.1655+u)
                if label==HALL:return (12.159+(i+f)*pitch,-.1655+u)
                return (3.031+(i+f)*pitch,1.717-.21+u)
            samples.append((at(0),at(.5)))
    c,d=zip(*samples)
    delta=heights(rolls,c)-heights(pans,d)
    require(delta.min()>.045 and delta.max()<.125,'Crest over channel '+label)
    return dict(probes=len(delta),min_mm=round(1000*float(delta.min()),3),
                max_mm=round(1000*float(delta.max()),3))

def run(args):
    report={}
    close={}
    for key,base,path in [('qy',args.pavilion_base,args.pavilion),('quay',args.terrace_base,args.terrace)]:
        objs,after,checks=read(path,key)
        for k in checks:
            audit=json.loads((path/'audit/architecture'/(k+'.json')).read_text())
            for tag in ('coincident_triangles','degenerate_rejected','opposed_normals','uv_flat','uv_repaired'):
                require(audit[tag]==0,k+' '+tag)
        if base:
            _,before,prior=read(base,key)
            require(prior[key+'-s']['sha256']==checks[key+'-s']['sha256'],'Changed S')
            checks['preserved']=preservation(before,after)
        if key=='quay' and args.terrace_partial:
            _,partial,prior=read(args.terrace_partial,key)
            checks['left_half']=preservation(partial,after)
        report[key]=checks
        for name,a in objs.items():
            if name in LAYERS:close[name]=a.astype(float)
            else:require((a[:,:,12]<535).all(),'Unexpected material '+name)
        if key=='qy':
            original={}
            for name,a in objs.items():
                if name.startswith(WING):continue
                mask=a[:,0,12]>=500
                if mask.any():original[name]=a[mask].astype(float)
            report['east_uv']=inspect_uv(np.concatenate(list(original.values())))
            report['east_sections']=probes(original,True,True)
    require(set(close)==set(LAYERS),'Changed member list')
    report['uv']={n:scale(n,a) for n,a in close.items()}
    report['relief']={n:depth(close,n) for n in (WING,HALL,EAST,WALL)}
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('pavilion',type=Path)
    p.add_argument('terrace',type=Path,nargs='?',help='Separate terrace bundle, if needed')
    p.add_argument('--pavilion-base',type=Path)
    p.add_argument('--terrace-base',type=Path)
    p.add_argument('--terrace-partial',type=Path,help='Check that the first fitted terrace survived')
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args()
    args.terrace=args.terrace or args.pavilion
    args.output.write_text(json.dumps(run(args),indent=2,ensure_ascii=False)+'\n')
