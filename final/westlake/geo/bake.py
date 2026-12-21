"""Bake a constrained triangulation of the lake, graded paths and ridges.
The two independent source layers live next to this script; see NOTICE.md.
"""
import argparse, struct, time
from survey import *
from scipy.ndimage import gaussian_filter, map_coordinates
import triangle

DT=0.02
LIMITS=(-10800,-7560,8160,7920)
X0,Z0,X1,Z1=LIMITS
RNG=np.random.default_rng(1334)
T0=time.perf_counter()
def status(*args): print(f'{time.perf_counter()-T0:6.2f}s',*args,flush=True)
def clean(g,prec=DT):return sh.set_precision(g,prec)
def join(gs,prec=DT):return sh.union_all(gs,grid_size=prec)
def clip01(t):return np.minimum(1.,np.maximum(0.,t))
def smooth(t):
    q=clip01(t)
    return q*q*(3-2*q)
def ease(a,b,t):return smooth((t-a)/(b-a))
def mix(a,b,t):return a*(1-t)+b*t
def inside(shape,xy):
    sh.prepare(shape)
    return sh.contains_xy(shape,xy[:,0],xy[:,1])
def source_water():
    source=[g for k,g in G.items() if T[k]['role']=='water']
    return join(source)
# The fixed-precision closing in our frozen GEOS version drops three
# peripheral basins. One is intermittent and the other two are outside
# the lake's local grade. Keep their source outlines and list them in
# the review. Never silently lose an additional pond on a new GEOS build.
OMITTED=(583655257,1576461513,975717949)
def check_water(before,after):
    removed=[g for g in sh.get_parts(before) if g.distance(after)>.01]
    assert len(removed)==len(OMITTED)
    assert all(any(g.covers(way(i).representative_point()) for g in removed) for i in OMITTED)
def engineered_water():
    water=before=source_water()
    # An over-water building pad in the database. Its platform and interior
    # water court are represented in architecture/, not as a lump of terrain.
    water=water.union(clean(way(1470146570).buffer(.12)))
    # Repair gaps at mapped abutments using published clear spans, always
    # measured along the frozen OSM centreline, never from a photo camera.
    for i,key,name,length,width,clear in BRIDGES:
        c=midpoint(i); u=axis(i)
        reach=.5*(clear+1.)
        isSu=i in SU
        width0=.5*width-.12
        wing=.5*length
        end=wing+12
        # Hold the soffit free, then knit both ends to the mapped shore.
        throat=rect(c,u,reach,21 if isSu else 14)
        land=[]
        for sign in (-1,1):
            wid2=max(5.,width0+1.1)
            wingShape=np.array([[reach,-width0],[wing,-width0],[wing+1,-wid2],[end,-wid2],
                [end,wid2],[wing+1,wid2],[wing,width0],[reach,width0]])
            land.append(Polygon(frame(c,u*sign,wingShape)))
        water=clean(water.union(throat).difference(unary_union(land)))
    # Only sub-metre ruggedness is removed along mapped shore. Further
    # relief comes from graded bank contours, not from changing the lake plan.
    water=clean(water.buffer(.15,quad_segs=1).buffer(-.15,quad_segs=1).simplify(.12))
    assert water.is_valid
    check_water(before,water)
    return water
def hero_region(x,z):
    return ((-1820<x<-1300 and -1000<z<-550) or
             (-1200<x<-700 and 1000<z<1500) or
             (-650<x<-235 and 210<z<640) or
             (400<x<800 and 100<z<500))
def routes(water):
    # Widths are design parameters where road width was not mapped.
    # The centreline vertices of the major causeways are kept intact.
    study=water.buffer(75,quad_segs=2).union(unary_union([
        way(975710351),way(975340430),way(975360504),G['r13132005'],
        box(-1750,-1150,-50,-820),box(-2750,-710,-2300,-405),
        box(400,60,770,1100),box(-335,1390,190,1640)]))
    near_water=water.buffer(65,quad_segs=1)
    bounds=box(-2680,-2010,1250,1880)
    study=clean(study.intersection(bounds))
    tracks=[];asphalt=[];paths=[]
    crossing_ids={e[0] for e in BRIDGES}|{1465334694,590630494,51714396,639113756,
        675828167,975869924,975869925}
    for k,g in G.items():
        t=T[k]
        if t['role']!='path':continue
        i=int(k[1:]); b=t['bridge']; kind=t['kind']
        route=1 if i in SU else (2 if i in BAI else 3)
        if route>2 and i not in (1448129172,1465331404) and kind not in ('footway','path','pedestrian','secondary','primary','unclassified','tertiary','cycleway') and not b:continue
        if route>2 and kind in ('primary','secondary','tertiary') and not b and not g.intersects(near_water):continue
        width=5.7 if route==1 else (9. if route==2 else
               {'primary':7.,'secondary':6.,'unclassified':5.,'tertiary':5.,'service':3.7,
                'pedestrian':3.7,'footway':2.35,'path':1.9,'cycleway':2.8}.get(kind,2.3))
        # Link the willow avenue to the matching crossing.
        # This is an artistic width for a mapped path with no width tag.
        if i==1391161158:width=4.4
        drawbridge=b and i not in crossing_ids and not hero_region(*pt(g)) and g.intersects(water)
        for part in sh.get_parts(g.intersection(study) if route==3 else g):
            if part.length<.35:continue
            if not b:part=part.simplify(.18 if route==3 else .01)
            if not b or route<3:
                # include all approach paths physically. Deck tops obscure terrain beneath bridges.
                pl=part.buffer(width*.5,quad_segs=2,cap_style=1,join_style=2)
                (asphalt if route<3 else paths).append(pl)
            co=np.array(part.coords)
            for a,b2 in zip(co[:-1],co[1:]):
                if np.linalg.norm(a-b2)<.06:continue
                tracks.append((*a,*b2,width,route+(4 if drawbridge else 0)))
    # Appendix walks are purpose-built above the existing ground grade.
    # Join the pedestrian lanes on Bai before the masonry wings. The
    # south-west stretch has a narrower north-west verge in the source.
    for w,offset in [(28538286,-11.2),(28538286,11.2),(29416781,11.2),(29416781,-6.45)]:
        g=way(w)
        line=g.offset_curve(offset,quad_segs=4,join_style=2)
        stations=np.r_[0.,3.,6.,9.,12.,15.,np.arange(18.,line.length-18,8.),
                        line.length-np.arange(18.,-1.,-3.)]
        rim=sh.get_coordinates(sh.line_interpolate_point(line,stations))
        # Smoothly connect each end to the central lane, keyed to arc length.
        foot=sh.get_coordinates(sh.line_interpolate_point(g,sh.line_locate_point(g,sh.points(rim))))
        f=.35+.65*ease(0,18,np.minimum(stations,line.length-stations))
        line=LineString(foot+(rim-foot)*f[:,None])
        paths.append(line.buffer(1.14,quad_segs=1))
        for a,b in zip(list(line.coords)[:-1],list(line.coords)[1:]):tracks.append((*a,*b,2.28,3))
    # Small bridge and quay ends sometimes terminate exactly at the bank
    # rather than on graded soil. Extend only to the adjoining path where
    # possible. Three isolated fishing platforms retain their open water end.
    ends={};next_path={}
    for ax,az,bx,bz,width,flags in tracks:
        for a,b in [((ax,az),(bx,bz)),((bx,bz),(ax,az))]:
            if flags==7:ends.setdefault(a,[]).append((b,width))
            elif flags==3:next_path.setdefault(a,[]).append(b)
    relief=[water.buffer(d,quad_segs=2) for d in (2.65,1.9,1.2)]
    for a,connections in ends.items():
        if len(connections)>1 or not relief[0].contains(Point(a)):continue
        b,width=connections[0]
        u=unit(np.subtract(a,b))
        nxt=next_path.get(a,[])
        if nxt:
            v=max((unit(np.subtract(q,a)) for q in nxt),key=lambda t:t@u)
            if v@u>0.:u=v
        else:
            if water.contains(Point(a)) and Point(a).distance(water.boundary)>1.25:continue
        s=np.arange(.95,15 if nxt else 5.5,.20)
        candidates=a+u*s[:,None]
        for rim in relief:
            dry=candidates[~inside(rim,candidates)]
            if len(dry):
                tracks.append((*a,*dry[0],width,7))
                break
    paved=join(asphalt)
    garden=join(paths)
    # Put the outermost paving one stride back from the lip. No paving on water.
    reserve=clean(water.buffer(.62,quad_segs=2))
    paved=clean(paved.difference(reserve).simplify(.08))
    garden=clean(garden.difference(reserve).difference(paved).simplify(.14))
    return np.asarray(tracks), paved, garden

def extra_points():
    # Grade changes and important extrema are additional control points.
    ps=[np.array([pos(k) for k in geoanchors(terrain=True)])]
    for k,r,step in [('leifeng',76,3.6),('baochu',44,4.2),('north',85,9),
                     ('south',85,9),('hongchun',25,2.2),('pinghu',24,2.5)]:
        q=np.arange(-r,r+.001,step)
        ps.append(np.stack(np.meshgrid(q,q),axis=-1).reshape(-1,2)+pos(k))
    # Exact terrace lines in the frame of the temple, progressively higher
    # on the approach towards Nanping. Include extra shoulder vertices.
    ts=np.r_[np.arange(-70,70,4.),-52,-51.5,0,51.5,52]
    vs=np.r_[np.arange(-40,111,4.),-26.,48.,49.,50.,53.,56.,57.,58.,91.]
    ps.append(frame([-70.55,1484.96],[.992,-.126],np.stack(np.meshgrid(ts,vs),axis=-1).reshape(-1,2)))
    return np.concatenate(ps)
def background():
    ps=[]
    def layer(step,limits,exc):
        a,b,c,d=limits
        x=np.arange(a,c,step);z=np.arange(b,d,step)
        p=np.stack(np.meshgrid(x,z),axis=-1).reshape(-1,2)
        p=p+RNG.uniform(-step*.22,step*.22,p.shape)
        if exc:
            v,w,s,t=exc
            p=p[(p[:,0]<v)|(p[:,0]>s)|(p[:,1]<w)|(p[:,1]>t)]
        p=p[(p[:,0]>X0+3)&(p[:,0]<X1-3)&(p[:,1]>Z0+3)&(p[:,1]<Z1-3)]
        ps.append(p)
    fine=(-2700,-2100,1470,2020)
    mid=(-5700,-3000,2100,3400)
    edge=(-7300,-4300,3900,5200)
    layer(19,fine,None);layer(31,mid,fine);layer(64,edge,mid);layer(143,LIMITS,edge)
    return np.concatenate(ps)
def segments(line):
    c,i=sh.get_coordinates(line,return_index=True)
    if line.geom_type=='MultiLineString':c,i=sh.get_coordinates(sh.get_parts(line),return_index=True)
    return np.stack((c[:-1],c[1:]),axis=1)[i[:-1]==i[1:]]
def bank_distances(water,p):
    # Nearest segments are indexed, as the shore has thousands of bends.
    sg=segments(sh.line_merge(water.boundary))
    tree=sh.STRtree(sh.linestrings(sg))
    j,dist=tree.query_nearest(sh.points(p),return_distance=True,all_matches=False)
    d=np.zeros(len(p))
    d[j[0]]=dist
    d[inside(water,p)]*=-1
    d[np.abs(d)<.006]=0
    return d
def mesh_plan(water,paved,garden):
    # Hard constraints: three separate surface zones, abutments and the
    # outer residual extent. Snap and node lines before constrained Delaunay.
    faces=[water.boundary.segmentize(7.5),paved.boundary.segmentize(6.),
           garden.boundary.segmentize(6.5),box(*LIMITS).boundary.segmentize(112)]
    # Re-sample the sloping bank at six depth bands. The centre contour is
    # a hard constraint. The rest are interior support points.
    soft=[background(),extra_points()]
    for offset,step,tol in [(0.44,7,.09),(1.9,9,.22),(6,13,.45),
                            (-.36,7,.09),(-1.65,8.5,.22),(-6,13,.5)]:
        q=water.buffer(offset,quad_segs=1,join_style=2,mitre_limit=1.6).simplify(tol)
        soft.append(sh.get_coordinates(q.boundary.segmentize(step)))
    lines=join(faces)
    edges=segments(lines)
    allp=np.concatenate(soft)
    status('sites',len(allp),'constrained edges',len(edges))
    # Keep isolated fractional vertices away from exceptionally slim facets.
    tree=sh.STRtree(sh.linestrings(edges))
    hit=tree.query(sh.points(allp),predicate='dwithin',distance=.085)[0]
    keep=np.ones(len(allp),bool);keep[hit]=False
    allp=np.round(allp[keep]/DT)*DT
    pts,idx=np.unique(np.concatenate([edges.reshape(-1,2),allp]),axis=0,return_inverse=True)
    idx=idx.reshape(-1)[:2*len(edges)].reshape(-1,2)
    d=triangle.triangulate({'vertices':pts,'segments':idx},'pQ')
    p=d['vertices'];tri=d['triangles']
    status('triangulated',len(p),'vertices',len(tri),'faces')
    assert len(tri)<1000000
    bank=bank_distances(water,p)
    center=p[tri].mean(axis=1)
    labels=np.zeros(len(tri),dtype=np.uint32)
    labels[inside(garden,center)]=1
    labels[inside(paved,center)]=2
    labels[inside(water,center)]=3
    return p,tri,bank,labels

def elevation(p,bank):
    x,z=p.T
    dem=np.load(HERE/'glo30.npz')['height']
    pixels=np.vstack((2718.-2420+z*3600/110850,522.-80+x*3600/96250))
    assert pixels[0].min()>0 and pixels[1].min()>0
    assert pixels[0].max()<dem.shape[0]-1 and pixels[1].max()<dem.shape[1]-1
    # Copernicus pixel-as-point, GLO-30. The water plateau within this tile is
    # 7.5 m. Filter canopy spikes outside parks while retaining the ridge crests.
    raw=map_coordinates(gaussian_filter(dem,.54),pixels,order=1,mode='nearest')-7.5
    y=np.maximum(1.35,raw-3.1)
    # A far city backdrop receives low urban relief, not a second forested ridge.
    city=ease(630,1950,x)*(1.-ease(0.,800.,z))
    y=mix(y,np.minimum(14.,y*.58+2.1),city)
    # Tie two separately mapped summits to the published approximate heights;
    # north and south remain distinct from the Hongchun Bridge inscription.
    for key,y0 in [('north',305.5),('south',249.5)]:
        r=np.linalg.norm(p-pos(key),axis=1)
        y=mix(y,y0-.066*r-.00044*r*r,1-ease(0,119,r))
    # Graded shore with turf, some eroded lips and an underwater envelope.
    # The bottom is a visual depth model, not hydrographic survey data.
    micro=np.sin(x*.062+z*.034)*np.cos(z*.113-x*.028)
    swell=.5*np.cos(x*.022+z*.013)+.5*np.sin(x*.036-z*.019)
    shore=np.interp(bank,[0,.42,1.6,3.8,7,15],[0,.58,.915,1.015,1.06,1.06])
    shore+=ease(.2,1.6,bank)*(.033*micro+.041*swell)
    near=ease(16,135,bank)
    # Retain the measured hill north of Gushan, natural wooded slopes and
    # the ridges west of the lake, while flattening the maintained garden sites.
    sudi=merge(SU).buffer(20.,quad_segs=1)
    baidi=merge(BAI).buffer(22.,quad_segs=1)
    grades=[sudi,baidi,way(975710351),way(975340430),way(975360503),G['r13132005'],
            box(-1160,-1030,-1030,-960),box(-370,-1110,-285,-995),
            box(425,725,555,1140),box(-750,1110,-655,1250)]
    garden=unary_union(grades)
    # Restrict the distance calculation to the shore belt.
    edge=segments(sh.line_merge(garden.boundary))
    j,d=sh.STRtree(sh.linestrings(edge)).query_nearest(sh.points(p),max_distance=56,
                                                  return_distance=True,all_matches=False)
    gd=np.full(len(p),56.)
    gd[j[0]]=d
    gd[inside(garden,p)]=0
    near*=ease(1,56,gd)
    y=mix(shore,y,near)
    for i in (1,2):
        g=merge(SU if i==1 else BAI)
        zone=inside(g.buffer(26.),p)
        d=sh.distance(g,sh.points(p[zone]))
        grade=1-ease(3.2 if i==1 else 4.8,12.,d)
        y[zone]=mix(y[zone],1.06,grade*ease(.2,1.35,bank[zone]))
    for i,key,_,length,width,clear in BRIDGES:
        c=midpoint(i);u=axis(i)
        a,b=np.abs((p-c)@u),np.abs((p-c)@perpendicular(u))
        keep=(1-ease(length*.5+3,length*.5+7,a))*(1-ease(width*.5,width*.5+3,b))
        top=mix(.93,1.06,ease(length*.5-2,length*.5+.75,a))
        y=mix(y,top,keep*ease(.05,.95,bank))
    # Leifeng terrace and its southern approach. The closest terrain faceting
    # is sampled every few metres, independent of the DSM pixel size.
    c=pos('leifeng'); rel=p-c
    r=np.linalg.norm(rel,axis=1)
    cone=40.-np.maximum(0.,r-34)*.43
    y=mix(y,np.maximum(1.06,cone),1-ease(40,127,r))
    south=ease(-1,9,rel[:,1])*(1-ease(5,31,np.abs(rel[:,0])))
    south*=1.-ease(94,123,rel[:,1])
    y=mix(y,np.interp(rel[:,1],[0,35,90,107,126],[40.,40.,6.6,5.8,4.9]),south)
    # Baochu platform uses the lower envelope of the DSM (trees and tower).
    r=np.linalg.norm(p-pos('baochu'),axis=1)
    y=mix(y,63.,1-ease(14,48,r))
    # Temple elevation model in its local court frame.
    rel=p-[-70.55,1484.96]
    u=rel@np.array([.992,-.126]);v=rel@np.array([.126,.992])
    grade=np.interp(v,[-29,49,58,92,156],[5.,5.,10.,10.,24.])
    weight=(1-ease(54.,107.,np.abs(u)))*ease(-77,-28,v)*(1-ease(94,154,v))
    y=mix(y,grade,weight)
    for k,r,high in [('hongchun',14,4.2),('xiying',6,1.06),('quyuan_marker',8,1.06),('mucai',4,1.06)]:
        y=mix(y,high,(1-ease(r,r+14,np.linalg.norm(p-pos(k),axis=1)))*ease(.12,1,bank))
    # Ensure shallow pond fish are actually below the water column.
    bed=np.interp(-bank,[0,.32,1.25,4,15,35,80],[0,-.48,-.86,-1.25,-1.62,-2.10,-2.45])
    bed+=ease(1.5,6.,-bank)*(.072*micro+.14*swell)
    y=np.where(bank<=0,bed,y)
    return y
def save(path,p,t,b,l,tracks):
    y=elevation(p,b)
    # Bank in metres, bounded at 80; surface class fully ordered by the
    # constrained triangles, no overlapping road decals at far distances.
    vertices=np.stack((p[:,0],y,p[:,1],np.clip(b,-80,80)),axis=1).astype('<f4')
    faces=np.column_stack([t[:,0],t[:,2],t[:,1],l]).astype('<u4')
    assert np.isfinite(vertices).all()
    assert (np.sign(y)==np.sign(b)).all()
    assert len(vertices)<500000 and len(faces)<1000000
    delta=p[t[:,1]]-p[t[:,0]];other=p[t[:,2]]-p[t[:,0]]
    area=(delta[:,0]*other[:,1]-delta[:,1]*other[:,0])*.5
    assert abs(area.sum()-(X1-X0)*(Z1-Z0))<1.
    assert area.min()>0
    print('sites',len(p),'faces',len(t),'class counts',np.bincount(l),'area',round(area.sum()))
    print('water area',round(area[l==3].sum()),'shore',round(p[b==0].shape[0]),'vertices')
    print('range',vertices.min(axis=0),vertices.max(axis=0))
    with path.open('wb') as f:
        f.write(struct.pack('<8sIII',b'WLXH2026',len(p),len(t),len(tracks)))
        f.write(vertices.tobytes());f.write(faces.tobytes());f.write(tracks.astype('<f4').tobytes())
    return vertices,faces
def build(dest):
    water=engineered_water()
    status('water',round(water.area),round(water.length))
    tracks,paved,garden=routes(water)
    status('paths',len(tracks),round(paved.area),round(garden.area))
    p,t,b,l=mesh_plan(water,paved,garden)
    save(dest,p,t,b,l,tracks)
    status('done',dest.name,dest.stat().st_size)
if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('output',nargs='?',type=Path,default=HERE.parents[1]/'assets'/'WestLake.bin')
    build(cli.parse_args().output)
