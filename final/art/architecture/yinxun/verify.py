"""Check the east sample in the exported arrays and the actual indexed WLM1.

Use the Blender checker in ../check_quyuan.py separately for the photographic
controls, walk proxies, portal sightlines and lights in the two saved masters.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
import zlib

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[3]/'tools/studio'))
from cook import format_v1


KINDS = {501:5,502:5,503:5,504:5,505:6,506:6,507:7,508:7,
         509:4,510:4,511:4,512:4,513:4,514:5,515:9,516:9,517:9}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def load(root, key):
    with np.load(root/'architecture'/f'{key}.wlx', allow_pickle=False) as src:
        info = json.loads(str(src['meta']))
        require(info['axis']=='E,N,U' and info['unit_m']==1, 'Unexpected source axes')
        return src['loops'].reshape(-1,3,17), info


def check_buffer(root, key, loops):
    data=(root/'architecture'/f'{key}.wlm').read_bytes()
    tag,size,nv,ni,crc=struct.unpack('<4s4I',data[:20])
    require(tag==b'WLM1' and size==format_v1.itemsize and ni==3*len(loops), key)
    require(zlib.crc32(data[44:])==crc and len(data)==44+size*nv+4*ni, 'Invalid payload')
    v=np.frombuffer(data,format_v1,count=nv,offset=44)
    ids=np.frombuffer(data,'<u4',count=ni,offset=44+size*nv)
    a=loops.reshape(-1,17)
    for item,src in (('p',a[:,[0,2,1]]*[1.,1.,-1.]), ('part',a[:,12]),
                     ('k',a[:,11]), ('uv',a[:,6:8])):
        require(np.array_equal(v[item][ids],src), f'{key} / {item} changed')
    n=v['n'].astype(float)/32767.
    t=v['t'].astype(float)/127.
    authored=a[:,[3,5,4]]*[1.,1.,-1.]
    authored/=np.linalg.norm(authored,axis=1,keepdims=True)
    require(abs(n[ids]-authored).max()<.51/32767., 'Normal quantisation')
    pigments=np.rint(np.clip(a[:,8:11],0.,1.)*255.)
    require(np.array_equal(v['c'][ids,:3],pigments), 'Pigment mismatch')
    mikk=(abs(a[:,16])>.5)&(np.linalg.norm(a[:,13:16],axis=1)>.001)
    require(np.array_equal(t[ids[mikk],3],np.sign(a[mikk,16])), 'Changed tangent handedness')
    dot=abs(np.sum(n*t[:,:3],axis=1))
    require(np.all(abs(t[:,3])==1) and dot.max()<.008, 'Invalid tangent frame')
    return dict(bytes=len(data), triangles=len(loops), vertices=nv,
                sha256=hashlib.sha256(data).hexdigest(), max_nt_dot=round(float(dot.max()),6))


def check_renumbering(source,tagged,key):
    """The two new material numbers and the CRC are the only allowed byte changes."""
    name='architecture/'+key+'.wlm'
    before=(source/name).read_bytes()
    after=bytearray((tagged/name).read_bytes())
    nv=struct.unpack_from('<I',after,8)[0]
    parts=np.frombuffer(after,format_v1,count=nv,offset=44)['part']
    mask=(parts==518)|(parts==519)
    require(bool(mask.any())==(key=='qy-d'),'New tile IDs outside detail layer')
    parts[mask]=507
    struct.pack_into('<I',after,16,zlib.crc32(after[44:]))
    require(before==after,key+' changed outside tile IDs or CRC')
    return int(mask.sum())


def collect(args):
    layers={}
    chosen={}
    preserved=0
    sources=set()
    for k in 'smdf':
        key='qy-'+k
        a,meta=load(args.wlx,key)
        layers[key]=check_buffer(args.studio,key,a)
        if args.previous_tiles:
            layers[key]['tile_ids_changed']=check_renumbering(args.previous_tiles,args.studio,key)
        sources.add(meta['sha256'])
        if args.base:
            b,_=load(args.base,key)
            tagged,_=load(args.slots,key)
            require(np.array_equal(np.delete(b,12,axis=2),np.delete(tagged,12,axis=2)),
                    f'{key} material-only test changed other attributes')
            def untouched(x):
                outside=x[:,0,12]<500
                if k=='s':
                    # Only the plaster directly behind the stairs received
                    # internal light samples. Its finish stays unchanged.
                    apron=(x[:,0,11]==8)&(abs(x[:,:,0]-3.468)<.0001).all(axis=1)
                    panel=x[apron]
                    require(np.all(panel[:,:,3]>.99) and np.all(panel[:,:,12]==-1), 'Apron')
                    require(np.ptp(panel[:,:,6]-panel[:,:,1])<.0001 and
                            np.ptp(panel[:,:,7]+panel[:,:,2])<.0001, 'East plaster UV')
                    e=np.diff(panel[:,:,:3],axis=1)
                    area=np.cross(e[:,0],e[:,1])[:,0].sum()*.5
                    require(abs(area-7.063*.826)<.0001, 'East plaster footprint changed')
                    outside=outside&~apron
                return x[outside]
            old=untouched(tagged)
            require(np.array_equal(old,untouched(a)),f'{key} outside sample changed')
            preserved+=len(old)
        cursor=0
        for obj in meta['objects']:
            end=cursor+obj['triangles']
            data=a[cursor:end]
            data=data[data[:,0,12]>=500]
            if len(data):
                chosen[obj['name']]=data.astype(float)
            cursor=end
        require(cursor==len(a), 'Missing object')
    require(len(sources)==1, 'Layers came from different masters')
    stats=dict(layers=layers,master_sha256=sources.pop())
    if args.base:
        stats['untouched_triangles']=preserved
    return chosen,stats


def inspect_uv(data):
    p=data[:,:,12]
    kinds=dict(KINDS)
    if np.any(p==518) or np.any(p==519):
        kinds.update({518:7,519:7})
    require((np.ptp(p,axis=1)==0).all() and set(np.unique(p))==set(kinds), 'Part map')
    xyz=np.diff(data[:,:,:3],axis=1)
    st=np.diff(data[:,:,6:8],axis=1)
    area=np.linalg.norm(np.cross(xyz[:,0],xyz[:,1]),axis=1)*.5
    tangent=np.linalg.solve(st,xyz)
    a,b=np.linalg.svd(tangent,compute_uv=False).T
    scale=np.maximum(a,1./b)
    metrics={}
    for part,kind in kinds.items():
        mask=p[:,0]==part
        require((data[mask,:,11]==kind).all(),f'{part} kind')
        wt=area[mask]
        ordered=np.argsort(scale[mask])
        pos=np.searchsorted(np.cumsum(wt[ordered]),.95*wt.sum())
        metrics[part]=dict(kind=kind, triangles=len(wt),
                           area_p95_scale_error_factor=round(float(scale[mask][ordered[pos]]),4),
                           area_pct_above_1_35=round(float(100*wt[scale[mask]>1.35].sum()/wt.sum()),4))
    shaft=data[p[:,0]==501]
    tread=data[p[:,0]==511]
    require(abs(shaft[:,:,6]-shaft[:,:,2]+.169).max()<.00002,'Shaft UV')
    require(abs(tread[:,:,6]-tread[:,:,1]).max()<.00002,'Tread UV')
    flat=p[:,0]==511
    require(np.average(abs(tangent[flat,1,0]+1),weights=area[flat])<.04,
            'Tread V must increase inward')
    return metrics


def heights(surfaces, points, top=True):
    """Intersect a small set of vertical probes with exported triangles."""
    a=surfaces[:,0,:3]
    b,c=(surfaces[:,k,:3]-a for k in (1,2))
    d=b[:,0]*c[:,1]-c[:,0]*b[:,1]
    ok=abs(d)>1.e-12
    a,b,c,d=(v[ok] for v in (a,b,c,d))
    answer=[]
    for x,y in points:
        dx,dy=x-a[:,0],y-a[:,1]
        u=(dx*c[:,1]-dy*c[:,0])/d
        v=(dy*b[:,0]-dx*b[:,1])/d
        on=(u>=-1.e-5)&(v>=-1.e-5)&(u+v<=1.00001)
        require(on.any(),f'Open surface near {x:.4f}, {y:.4f}')
        z=a[on,2]+u[on]*b[on,2]+v[on]*c[on,2]
        answer.append(z.max() if top else z.min())
    return np.array(answer)


def roll_rows(rolls):
    """U is continuous through each overlap. Gather each row across its lane."""
    for run in rolls.reshape(27,-1,17):
        points=np.unique(run[:,[0,1,2,6,7]],axis=0).astype(float)
        require(len(points)==len(np.unique(points[:,:3],axis=0)),'Tile UV split')
        points=points[np.argsort(points[:,3])]
        cuts=np.where(np.diff(points[:,3])>.001)[0]+1
        rows=[r[np.argsort(r[:,1])] for r in np.split(points,cuts)]
        require(len(rows)==44 and all(len(r) in (9,17,25) for r in rows),'Tile lane profile')
        yield rows


def roll_topology(rolls):
    lanes=list(roll_rows(rolls))
    counts=[len(r)-1 for r in lanes[0]]
    require(all([len(r)-1 for r in lane]==counts for lane in lanes),'Mismatched tile lanes')
    points,idx=np.unique(rolls[:,:,:3].reshape(-1,3),axis=0,return_inverse=True)
    idx=idx.reshape(-1,3)
    edges=np.stack((idx,np.roll(idx,1,axis=1)),axis=2).reshape(-1,2)
    _,degree=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    perimeter=27*(2*(len(counts)-1)+counts[0]+counts[-1])
    require(degree.max()==2 and (degree==1).sum()==perimeter and
            len(points)-len(degree)+len(rolls)==27,'Unexpected boundary in tile surface')
    mouths=[float(np.ptp(lane[0][:,1])) for lane in lanes]
    require(min(mouths)>.14799 and max(mouths)<.15401,'Tile mouth width')
    return dict(vertices=len(points),rows_by_spans={k:counts.count(k) for k in sorted(set(counts))},
                mouth_mm=[round(1000*v,3) for v in (min(mouths),max(mouths))])


def probes(objects,check_return=False,check_cuts=False):
    def select(*prefixes):
        return np.concatenate([a for name,a in objects.items() if name.startswith(prefixes)])
    checks={}
    def record(key,values,minimum,maximum):
        lo,hi=values.min(),values.max()
        require(lo>=minimum and hi<=maximum, f'{key} outside limits, {lo} .. {hi} m')
        checks[key]=dict(probes=len(values), min_mm=round(float(lo*1000),3), max_mm=round(float(hi*1000),3))

    feet=select('东次间 · 柱下 · 方础')
    shafts=select('东次间 · 廊柱')
    axes=(-3.307,-1.319493,1.319493,3.307)
    def orbit(r):
        return [(2.994+r*np.cos(t),y+r*np.sin(t))
                for y in axes for t in np.arange(40)*np.pi/20]
    outer=orbit(.142)
    inner=orbit(.126)
    # The seat is dressed flat. Tooling on the neck can move its lowest
    # vertices by +/-0.43 mm. Separate the square plinth's planar top and
    # the lower parts of its body from the curved stone that rests on it.
    square=(feet[:,:,2].min(axis=1)<.078)|(abs(feet[:,:,2]-.081).max(axis=1)<.00001)
    block,stone=feet[square],feet[~square]
    floor=select('白台 · 杉木地坪')
    record('block_to_planks',heights(floor,outer)-heights(block,outer,False),0.,.006)
    record('stone_to_block',heights(block,outer)-heights(stone,outer,False),0.,.003)
    record('bearing_overlap',heights(stone,inner)-heights(shafts,inner,False),0.,.003)
    if '下层 · 南柱枋 · S' in objects:
        pond=[(1.305384+.126*np.cos(t),-3.307+.126*np.sin(t))
              for t in np.arange(40)*np.pi/20]
        ledge=select('下层 · 南柱枋 · M')
        post=select('下层 · 南柱枋 · S')
        record('south_original_bearing',heights(ledge,pond)-heights(post,pond,False),.0089,.0091)

    # The smallest perpendicular distance to a seat edge minus the largest
    # post radius is a lower bound for the shoulder left clear all around.
    def ring(arr,y,z):
        flat=arr.reshape(-1,17)
        group=flat[(abs(flat[:,2]-z)<.00001)&(abs(flat[:,1]-y)<.2)]
        pts=np.unique(group[:,:2],axis=0)-[2.994,y]
        require(len(pts)>=3,'Missing perimeter')
        return pts[np.argsort(np.arctan2(pts[:,1],pts[:,0]))]
    reserved=[]
    for y in axes:
        seat=ring(stone,y,.17)
        base=ring(shafts,y,.169)
        edges=np.roll(seat,-1,axis=0)-seat
        radius=(seat[:,0]*edges[:,1]-seat[:,1]*edges[:,0])/np.linalg.norm(edges,axis=1)
        reserved.append(radius.min()-np.linalg.norm(base,axis=1).max())
    record('bearing_radial_margin_lower_bound',np.array(reserved),.006,.010)

    # Exclude the flat end caps and intentional inward longitudinal seam.
    # Coincident corners must agree on both coordinates across every row.
    corners=stone.reshape(-1,17)
    face=corners[(corners[:,0]>2.994)&(corners[:,2]>.083)&(corners[:,2]<.167)]
    positions,index=np.unique(face[:,:3],axis=0,return_inverse=True)
    lower=np.full((len(positions),2),np.inf)
    upper=-lower
    np.minimum.at(lower,index.ravel(),face[:,6:8])
    np.maximum.at(upper,index.ravel(),face[:,6:8])
    record('shoulder_uv_seam',np.max(upper-lower,axis=1),0.,.00001)

    # Close-up check at the raised lines that previously crossed the plates.
    # Look down local X, selecting just the two pairs of meeting stiles.
    plated=select('东次间 · 格扇 · 执手底板')[:,:,[1,2,0]]
    stiles=select('下层 · 东左扇','下层 · 东右扇','东次间 · 格扇 · 左收口',
                  '东次间 · 格扇 · 右收口')[:,:,[1,2,0]]
    positions=[(bay*2.3132465+side*u,1.216+z)
               for bay in (-1.,1.) for side in (-1.,1.)
               for u in (.017,.024,.0365,.039) for z in (-.042,-.023,0.,.014,.042)]
    face=heights(stiles,positions)
    record('plate_front_clear_of_trim',heights(plated,positions)-face,.003,.007)
    record('plate_bedded_in_stile',face-heights(plated,positions,False),0.,.002)
    pulls=select('东次间 · 格扇 · 穿环')
    near=[]
    contact=[]
    for bay in (-1.,1.):
        for side in (-1.,1.):
            center=bay*2.3132465+side*.0282
            pair=pulls[abs(pulls[:,0,1]-center)<.022]
            # At the inner crown the two tubes meet at right angles.
            # Sample the upper face of the eye's lower arc and the
            # underside of the drop's crown on the same vertical line.
            support=pair[(pair[:,0,12]==515)&(pair[:,:,2].max(axis=1)<1.238)]
            crown=pair[(pair[:,0,12]==517)&(pair[:,:,2].min(axis=1)>1.221)]
            witness=[(2.921-.107*.0035/np.hypot(1.,.107),center)]
            contact.extend(heights(support,witness)-heights(crown,witness,False))
            eye=pair[pair[:,0,12]==515,:,:3].reshape(-1,3)
            loop=pair[pair[:,0,12]==517,:,:3].reshape(-1,3)
            eye,loop=(np.unique(points,axis=0) for points in (eye,loop))
            near.append(np.linalg.norm(eye[:,None]-loop[None,:],axis=2).min())
    record('eye_to_drop_closest_vertices',np.array(near),0.,.0006)
    record('eye_to_drop_at_crown',np.array(contact),-.00002,.00006)

    # Transform the two outside end posts to the adjacent gate's local
    # frame. The raked post backs should follow each side of that wall.
    if any('墙边收柱' in key for key in objects):
        angle=np.arctan2(.14695,.98915)-np.arctan2(.058,.998)
        c,s=np.cos(angle),np.sin(angle)
        fits=[]
        for sign,side in ((-1.,'阶侧'),(1.,'园侧')):
            post=select('东次间 · 折栏 · 墙边收柱 · '+side)
            x,y,z=post[:,:,:3].transpose(2,0,1)
            panel=np.stack((x*c+y*s,z,sign*(y*c-x*s-1.717)-.134),axis=2)
            positions=[]
            for level in (.05,.078,.135,.172,.275,.342,.447,.51,.543,.583,.602):
                center=3.281+.034+.165*(level/.613)**1.4
                along=(center+s*(1.717+sign*.134))/c
                positions.extend((along+offset,level) for offset in (-.03,0.,.03))
            fits.extend(-heights(panel,positions,False))
        record('rail_back_into_wall',np.array(fits),.0015,.0025)

    if any('折门直执手' in key for key in objects):
        # Test every rim point on the four stems of the folded-door grips.
        fittings=select('东次间 · 通间 · 折门直执手')
        # A flat normal on the tiny closing face would leave a circular
        # highlight on the head throughout the approaching camera move.
        rivets=select('东次间 · 格扇 · 附件')
        crown=rivets.reshape(-1,17)
        crown=crown[(abs(crown[:,0]-2.913)<.000002)&(abs(crown[:,1]+2.3132465)<.035)]
        require(len(crown)>0 and np.all((crown[:,3]>.97)&(crown[:,3]<.995)),
                'Check rivet normals across the cap')
        checks['rivet_crown_points']=len(np.unique(crown[:,:3],axis=0))
        depth=[]
        for side in (-1.,1.):
            c,s=np.cos(1.448),np.sin(1.448)*side
            center=[2.859-.223*abs(s)-.03,side*(1.319493-.545*.129-.074-.223*c),.948]
            half=fittings[side*fittings[:,0,1]>0]
            x,y,z=(half[:,:,:3]-center).transpose(2,0,1)
            local=np.stack((x*s+y*c,z,x*c-y*s),axis=2)
            shaft=local[half[:,0,12]==517]
            plugs=local[half[:,0,12]==515].reshape(-1,3)
            tips=np.unique(plugs[plugs[:,2]>.098],axis=0)
            require(len(tips)==32 or (side<0 and len(tips)==36),'Missing folding-door socket rim')
            near=heights(shaft,tips[:,:2],False)
            far=heights(shaft,tips[:,:2])
            depth.extend(np.minimum(tips[:,2]-near,far-tips[:,2]))
        record('socket_rim_inside_grip',np.array(depth),.001,.009)

    panels=select('东次间 · 登级 · 侧石')
    caps=select('东次间 · 登级 · 压顶')
    side=[(x,y) for y in (-1.203,1.203)
          for x in np.linspace(3.47,5.064,83) if abs(x-4.486)>.003]
    record('coping_overlap',heights(panels,side)-heights(caps,side,False),0.,.023)

    stair=select('东次间 · 登级 · 第','东次间 · 登级 · 细缝')
    top=[]
    joint=[]
    pointed=objects.get('东次间 · 登级 · 细缝填灰 · M')
    recess,lip=[],[]
    for i,split in enumerate((.223,-.326,.217,-.292,.267,-.198)):
        level=-(5-i)*.787/6.
        nose=5.160-i*.282
        for depth in (.011,.049,.152,.252):
            x=nose-depth
            top.extend(level-heights(stair,[(x,y) for y in np.linspace(-1.08,1.08,49)
                                            if abs(y-split)>.011]))
            joint.extend(level-heights(stair,[(x,split)]))
        if pointed is not None:
            # The transverse beds must not mask a missing patch of mortar.
            # Shoot through the fill alone and compare to the two stones
            # beside it. Include the thin lip, its return and the riser.
            for axes,stations,values in (
                ([0,1,2],nose-np.linspace(.009,.266,13),recess),
                ([2,1,0],level-np.array([.006,.009,.014,.023,.038,.045,.049,.051,
                                         .053,.055,.058,.063,.076,.096,.116]),lip)):
                shoulders=heights(stair[:,:,axes],[(u,split+v) for u in stations
                                                    for v in (-.0075,.0075)])
                filled=heights(pointed[:,:,axes],[(u,split+v) for u in stations
                                                  for v in (-.00195,0.,.00195)])
                values.extend((shoulders.reshape(-1,2).mean(axis=1)[:,None]-
                               filled.reshape(-1,3)).ravel())
    record('tread_drop',np.array(top),-.00005,.0033)
    if pointed is not None:
        record('joint_drop',np.array(joint),.0005,.0047)
        record('grout_below_shoulders',np.array(recess),.0004,.0016)
        record('grout_behind_lip',np.array(lip),.0004,.006)
    else:
        record('joint_drop',np.array(joint),.004,.016)
    if check_return:
        require(pointed is not None,'Missing pointing at eased return')
        inset,angles=[],[]
        for i,split in enumerate((.223,-.326,.217,-.292,.267,-.198)):
            stone=objects[f'东次间 · 登级 · 第{i+1}步 · M']
            level=-(5-i)*.787/6.
            front=stone[:,:,[2,1,0]]
            ys=(-.97,-.81,-.65,-.50,-.35,-.16,0.,.16,.35,.50,.65,.81,.97)
            nose=heights(front,[(level-.033,y) for y in ys])
            throat=heights(front,[(level-.054,y) for y in ys])
            inset.extend(nose-throat)
            # Measure the steepest change in X relative to the upright face.
            # Ignore the eased cuts at both cheeks and the central joint.
            points=stone.reshape(-1,17)
            dressed=points[(abs(points[:,6]-points[:,1])<.00001)&
                           (abs(points[:,1])<1.08)&(abs(points[:,1]-split)>.011)]
            for y in np.unique(dressed[:,1]):
                section=np.unique(dressed[dressed[:,1]==y][:,[7,0,2]],axis=0)
                require(len(section)==27,'Incomplete dressed stair profile')
                dx,dz=np.diff(section[3:13,1:],axis=0).T
                angles.append(np.degrees(np.arctan2(dx,dz)).max())
        record('return_depth_at_54mm',np.array(inset),.0065,.010)
        require(len(angles)==156 and 36.<min(angles)<=max(angles)<48.,'Cove angle')
        checks['return_angle_from_upright']=dict(probes=len(angles),
            min_deg=round(float(min(angles)),3),max_deg=round(float(max(angles)),3))
    if check_cuts:
        slabs=select('东次间 · 登级 · 第','东次间 · 登级 · 细缝填灰')
        ends=slabs[np.ptp(slabs[:,:,1],axis=1)<1.e-7]
        require(len(ends)==24*25+12*30,'Missing stone or mortar cut')
        require(np.array_equal(ends[:,:,[0,2]],ends[:,:,6:8]),'Side cut lost its XZ chart')
        checks['end_triangles_with_xz_chart']=len(ends)

    pitch=5.242/23.
    rolls=select('东次间 · 下檐 · 筒瓦')
    channels=select('东次间 · 下檐 · 板瓦')
    checks['roll_topology']=roll_topology(rolls)
    if any(np.any(a[:,:,12]>=518) for a in objects.values()):
        # All three pitches agree. Only the centre has the full
        # 27-lane profile. Reports on the earlier SE-only master still
        # require both pieces of original clay stock on the north side.
        wings=('东次间','东南翼','东北翼')
        expected={f'{label} · 下檐 · {tile} · D':part for label in wings
                  for tile,part in (('筒瓦',518),('板瓦',519))}
        for name,a in objects.items():
            if name in expected:
                require((a[:,:,12]==expected[name]).all(),name+' tile part')
            else:
                require((a[:,:,12]<518).all(),name+' unexpected new tile part')
        bedding=['下檐 · 东坡 · '+layer for layer in 'SMD']
        if any(key.startswith('东北翼 · ') for key in objects):
            for key in expected:require(key in objects,'Missing run '+key)
            require('下檐 · 东瓦 · F' not in objects,'Stale north laps')
            ends=objects['下檐 · 东瓦 · D']
            require(len(ends)==990 and (ends[:,:,12]==506).all(),'Rafter caps')
            mixed=objects['下檐 · 东瓦 · M']
            require(len(mixed)==3474 and (mixed[:,0,12]==502).sum()==1980 and
                    (mixed[:,0,12]==508).sum()==1494,'Fired seals and fir rafters')
        else:
            bedding.extend(('下檐 · 东瓦 · D','下檐 · 东瓦 · F'))
        for group in bedding:
            require(np.any(objects[group][:,0,12]==507),'Original roof lost its bedding part')
    # Each opening starts at the lip, crosses successive overlap returns
    # and ends under the upper-storey sill. Measure along the curved crown.
    strips=rolls.reshape(-1,17)
    spacing=[]
    for i in range(-13,14):
        crest=np.unique(strips[abs(strips[:,1]-pitch*i)<.0001][:,[0,2,6]],axis=0)
        crest=crest[np.argsort(crest[:,2])]
        u=crest[:,2]
        require(len(u)==44 and abs(u[0])<.00001 and np.all(np.diff(u)>0.),
                'Crown no longer follows the 15 recorded overlaps')
        length=np.linalg.norm(np.diff(crest[:,:2],axis=0),axis=1)
        require(abs(np.diff(u)-length).max()<.00001,'Crown arc lengths')
        spacing.extend(np.diff(np.r_[u[0],u[2::3],u[-1]]))
    record('roll_exposed_course_length',np.array(spacing),.090,.195)
    checks['roll_exposed_course_length']['median_mm']=round(float(np.median(spacing)*1000),3)
    # Exclude the short, near-vertical return on the lip from the
    # expectation of a predominantly horizontal upslope tangent.
    for name,surface in (('roll',rolls),('pan',channels)):
        delta=np.diff(surface[:,:,:3],axis=1)
        du=np.linalg.solve(np.diff(surface[:,:,6:8],axis=1),delta)[:,0]
        weight=np.linalg.norm(np.cross(delta[:,0],delta[:,1]),axis=1)
        ascending=np.average(-du[:,0]/np.linalg.norm(du,axis=1)>.5,weights=weight)
        require(ascending>.91, f'{name} UV orientation')
        checks[name+'_area_pct_u_upslope']=round(float(100*ascending),3)
    coords=[(x,pitch*i) for x in (3.09,3.55,4.03,4.41) for i in range(-12,13)]
    trough=heights(channels,[(x,y+pitch*.5) for x,y in coords])
    record('crest_over_trough',heights(rolls,coords)-trough,.030,.102)
    return checks


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('wlx',type=Path)
    parser.add_argument('studio',type=Path)
    parser.add_argument('--base',type=Path,help='Optional original WLX root')
    parser.add_argument('--slots',type=Path,help='Optional material-only WLX root')
    parser.add_argument('--previous-tiles',type=Path,help='Optional WLM root before assigning 518/519')
    parser.add_argument('--cove',action='store_true',help='Also measure the eased underside of the stair noses')
    parser.add_argument('--cuts',action='store_true',help='Also verify the flat stair-end charts')
    parser.add_argument('--output',type=Path)
    args=parser.parse_args()
    if bool(args.base)!=bool(args.slots):
        parser.error('Specify both --base and --slots to run preservation checks')
    objects,stats=collect(args)
    if any(n.startswith('北返 · ') or (v[:,:,12]>=537).any() for n,v in objects.items()):
        from court.north_return.sections import separate
        objects,stats['north_return']=separate(objects)
    stats['uv']=inspect_uv(np.concatenate(list(objects.values())))
    stats['sections']=probes(objects,args.cove or args.cuts,args.cuts)
    report=json.dumps(stats,indent=2)+'\n'
    if args.output:
        args.output.write_text(report,encoding='utf-8')
    else:
        print(report,end='')


if __name__=='__main__':
    main()
