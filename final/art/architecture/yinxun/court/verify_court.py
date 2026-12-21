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
NORTH='东北翼 · 下檐 · '
RAW='下檐 · 东瓦 · '
SEAL=NORTH+'瓦当 · M'
PITCH=5.242/23.
AXIS=np.array((1.,0.,.032))/np.hypot(1.,.032)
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

NORTHERN={k.replace(WING,NORTH):v for k,v in LAYERS.items() if k.startswith(WING)}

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
    north=NORTH+'筒瓦 · D' in after
    if north:
        obsolete.add(RAW+'F')
        # A signed count excludes all of the rafter stock. The two
        # wings differ by one thin lap, hence the distinct F counts.
        south_done=WING+'筒瓦 · D' in before
        for layer,s,n in (('M',612,612),('D',792,792),('F',1724,1740)):
            source=before[RAW+layer]
            clay=source['k'][:,0]==7
            if layer=='F':require(clay.all(),'Non-tile detail removed')
            y=-source['p'][clay,:,2].mean(1)/PITCH
            require(((abs(y)>13.1)&(abs(y)<22.5)).all() and
                    (y>0).sum()==n and (y<0).sum()==(0 if south_done else s),
                    'Changed original hip '+layer)
        require({n for n in after if n.startswith(NORTH)}==set(NORTHERN)-{SEAL},
                'North member list')
    require(set(before)-set(after)==obsolete,'Removed object')
    added=set(after)-set(before)
    allowed=set(LAYERS)
    if north:allowed.update(set(NORTHERN)-{SEAL})
    require(added<=allowed,'Unexpected new object')
    if north and south_done:
        require(added==set(NORTHERN)-{SEAL},'Changed south extension')
    saved=0
    stats={}
    for name,old in before.items():
        if name in obsolete:continue
        new=after[name]
        if name.startswith(RAW):
            # E, U, S in WLM1. Formerly only the southern clay was
            # replaced. On the completed eave the seals share their old
            # object with the rafters, which must still match bit-for-bit.
            clay=old['k'][:,0]==7
            if north:
                old=old[~clay]
                if name==RAW+'M':
                    require((new['k'][:,0]==7).sum()==1494,'Missing seals')
                    new=new[new['k'][:,0]!=7]
            else:
                old=old[~(clay&(old['p'][:,:,2].mean(1)>0.))]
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
    part=NORTHERN[name] if name.startswith(NORTH) else LAYERS[name]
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
    pans=objects[label+('板瓦' if label in (WING,NORTH) else '仰瓦')+' · D']
    pitch,indices={WING:(PITCH,range(-22,-13)),NORTH:(PITCH,range(14,23)),
                   HALL:(.2403,range(-19,0)),
                   EAST:(.2403,range(1,20)),
                   WALL:(5.3/24.,range(24))}[label]
    stations=(.02,.08,.13) if label!=WALL else (.02,.14,.24,.32,.397)
    samples=[]
    for i in indices:
        for u in stations:
            def at(f):
                if label==WING:return (4.63-u,(i+f)*pitch)
                if label==NORTH:return (4.63-u,(i-f)*pitch)
                if label==EAST:return (12.159+(i-f)*pitch,-.1655+u)
                if label==HALL:return (12.159+(i+f)*pitch,-.1655+u)
                return (3.031+(i+f)*pitch,1.717-.21+u)
            samples.append((at(0),at(.5)))
    c,d=zip(*samples)
    delta=heights(rolls,c)-heights(pans,d)
    require(delta.min()>.045 and delta.max()<.125,'Crest over channel '+label)
    return dict(probes=len(delta),min_mm=round(1000*float(delta.min()),3),
                max_mm=round(1000*float(delta.max()),3))

def north_pivots(old,new):
    def rim(mesh,i,n):
        ring=mesh[(mesh[:,0,11]==7)&(abs(mesh[:,:,1].mean(1)-PITCH*i)<.1)]
        p=np.unique(ring[:,:,:3].reshape(-1,3),axis=0).astype(float)
        # Second ring at +14 mm in both castings, with the old pivot.
        require(len(p)==(42 if n==14 else 96),'Incomplete seal')
        g=p[np.argsort(p@AXIS)[n:2*n]]
        y=g.mean(0)
        require(np.ptp(g@AXIS)<.000003 and abs(y[1]-PITCH*i)<.000003,'Seal axis')
        radius=np.linalg.norm(g-y,axis=1)
        require(np.ptp(radius)<.000003,'Non-circular seal')
        return y,radius.mean()
    offsets=[]
    for i in range(14,23):
        p,r=rim(old[RAW+'M'],i,14)
        q,s=rim(new[RAW+'M'],i,24)
        offsets.append([np.linalg.norm(p-q),abs(r-s)])
    ctr,radius=np.max(offsets,axis=0)
    require(max(ctr,radius)<.000003,'Position or gauge changed')
    return dict(samples=9,max_pivot_delta_mm=round(float(ctr*1000),6),
                max_radius_delta_mm=round(float(radius*1000),6))

def north_arcs(close):
    rolls=close[NORTH+'筒瓦 · D']
    troughs=close[NORTH+'板瓦 · D']
    for a,start in ((rolls,14.),(troughs,13.5)):
        b=a.reshape(-1,17)
        lanes=np.rint(b[:,1]/PITCH-start).astype(int)
        require(set(lanes)==set(range(9)),'Axis count')
        for k in range(9):
            points=np.unique(b[(lanes==k)&(abs(b[:,1]-(k+start)*PITCH)<.00001)][:,[0,1,2,6]],axis=0)
            points=points[np.argsort(points[:,3])]
            u=points[:,3]
            require(len(u)>=2 and abs(u[0])<.00001 and np.all(np.diff(u)>0),'Discontinuous U')
            require(abs(np.diff(u)-np.linalg.norm(np.diff(points[:,:3],axis=0),axis=1)).max()<.00001,'Upslope U')
    return 18

def run(args):
    report={}
    close={}
    north=False
    for key,base,path in [('qy',args.pavilion_base,args.pavilion),('quay',args.terrace_base,args.terrace)]:
        objs,after,checks=read(path,key)
        if key=='qy' and any(n.startswith('北返 · ') or (v[:,:,12]>=537).any() for n,v in objs.items()):
            from north_return.sections import separate
            objs,report['north_return']=separate(objs,heights)
        if key=='quay' and any(n.startswith('山檐 · ') or (v[:,:,12]>=540).any() for n,v in objs.items()):
            from side_caps.guard import separate as tea_caps
            objs,report['side_caps']=tea_caps(objs,heights)
        for k in checks:
            audit=json.loads((path/'audit/architecture'/(k+'.json')).read_text())
            for tag in ('coincident_triangles','degenerate_rejected','opposed_normals','uv_flat','uv_repaired'):
                require(audit[tag]==0,k+' '+tag)
        if base:
            source,before,prior=read(base,key)
            require(prior[key+'-s']['sha256']==checks[key+'-s']['sha256'],'Changed S')
            checks['preserved']=preservation(before,after)
        if key=='qy':
            north=any(n.startswith(NORTH) for n in objs)
            if north:
                mixed=objs[RAW+'M']
                close[SEAL]=mixed[mixed[:,0,11]==7].astype(float)
            if args.pavilion_south:
                require(north,'Missing northern extension')
                old,south,prev=read(args.pavilion_south,'qy')
                require(prev['qy-s']['sha256']==checks['qy-s']['sha256'],'Changed south S')
                if base:checks['south_only']=preservation(before,south)
                checks['north_extension']=preservation(south,after)
                checks['north_pivots']=north_pivots(old,objs)
            elif north and base:
                checks['north_pivots']=north_pivots(source,objs)
        if key=='quay' and args.terrace_partial:
            _,partial,prior=read(args.terrace_partial,key)
            checks['left_half']=preservation(partial,after)
        report[key]=checks
        for name,a in objs.items():
            if name in LAYERS or name in NORTHERN:close[name]=a.astype(float)
            else:require((a[:,:,12]<535).all(),'Unexpected material '+name)
        if key=='qy':
            original={}
            for name,a in objs.items():
                mask=a[:,0,12]>=500
                if mask.any():original[name]=a[mask].astype(float)
            # Report the same reference surfaces as the south-only
            # audit. Validate both sets of wing loops separately below.
            previous=[a for n,a in original.items() if not n.startswith((WING,NORTH))]
            report['east_uv']=inspect_uv(np.concatenate(previous))
            report['east_sections']=probes(original,True,True)
    expected=set(LAYERS)
    if north:
        expected.update(NORTHERN)
        report['north_metric_runs']=north_arcs(close)
    require(set(close)==expected,'Changed member list')
    report['uv']={n:scale(n,a) for n,a in close.items()}
    report['relief']={n:depth(close,n) for n in (WING,HALL,EAST,WALL)}
    if north:report['relief'][NORTH]=depth(close,NORTH)
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('pavilion',type=Path)
    p.add_argument('terrace',type=Path,nargs='?',help='Separate terrace bundle, if needed')
    p.add_argument('--pavilion-base',type=Path)
    p.add_argument('--pavilion-south',type=Path,help='Also verify the intermediate south-only pavilion')
    p.add_argument('--terrace-base',type=Path)
    p.add_argument('--terrace-partial',type=Path,help='Check that the first fitted terrace survived')
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args()
    args.terrace=args.terrace or args.pavilion
    args.output.write_text(json.dumps(run(args),indent=2,ensure_ascii=False)+'\n')
