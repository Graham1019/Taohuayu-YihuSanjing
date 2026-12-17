"""Offline selection of shore lanterns. All spatial dimensions in metres."""
import argparse,csv,hashlib,json,math,os,sys,subprocess
from itertools import product
from scipy.spatial.distance import pdist
from pathlib import Path
import numpy as np
import shapely as sh
from scipy.spatial import cKDTree
sys.dont_write_bytecode=True
BASE=Path(__file__).resolve().parent
def project_root():
    if os.environ.get("WL_ROOT"):
        return Path(os.environ["WL_ROOT"]).resolve()
    for p in BASE.parents:
        if (p/"final/westlake/geo/Geo.hpp").is_file():
            return p
    raise RuntimeError("Set WL_ROOT to the CG-WestLake source tree")
ROOT=project_root()
GEO=ROOT/"final/westlake/geo"
sys.path.insert(0,str(GEO))
from survey import G,T,A,pos,unproject
from bake import engineered_water

def nearest(shapes,xy):
    p=sh.points(xy)
    tree=sh.STRtree(shapes)
    ii,dist=tree.query_nearest(p,all_matches=False,return_distance=True)
    order=np.argsort(ii[0])
    return ii[1,order],dist[order]
def shortest(lines,xy,radius):
    # Exact signed distance outside capsules within 35 m.
    tree=sh.STRtree(lines)
    points=sh.points(xy)
    i,j=tree.query(points,predicate="dwithin",distance=35.)
    val=sh.distance(points[i],lines[j])-radius[j]
    out=np.full(len(points),35.)
    np.minimum.at(out,i,val)
    return out
def prepare():
    tracks=np.loadtxt('paths.tsv')
    rows=np.loadtxt('verges.tsv')
    idx=rows[:,0].astype(int)
    track=tracks[idx]
    p=rows[:,2:4]
    along=rows[:,4:6]
    lake=np.column_stack([-along[:,1],along[:,0]])
    center=p-lake*(track[:,5:6]*.5+.71)
    # A width of 2.28 m marks derived Bai pedestrian lanes. Keep the
    # whole Bai and Su thresholds clear, including the two bridge approaches.
    mask=(rows[:,10]==31)&(rows[:,7]<9.9)&(rows[:,8]>.59)&(rows[:,9]<.09)
    mask &= (np.abs(track[:,5]-2.28)>.01)
    ways=[k for k,t in T.items() if t['role']=='path']
    pathshape=np.array([G[k] for k in ways])
    ids,err=nearest(pathshape,center)
    osm=np.array(ways)[ids]
    names=np.array([T[k]['name'] or '' for k in osm])
    kind=np.array([T[k]['kind'] for k in osm])
    mask &= np.array([not T[k]['bridge'] for k in osm]) & (err<.28)
    mask &= np.isin(kind,['pedestrian','path','footway','cycleway','secondary'])
    mask &= ((kind!='secondary')|(names=='北山街'))
    bridges=[G[k] for k in ways if T[k]['bridge']]
    _,br=nearest(bridges,p)
    mask &= br>24.
    causeway=sh.linestrings(tracks[tracks[:,-1]!=3,1:5].reshape(-1,2,2))
    _,cause=nearest(causeway,p)
    mask &= cause>62
    views=np.loadtxt('views.tsv',dtype=str)
    eye=cKDTree(views[:,[1,3]].astype(float)).query(p)[0]
    anchors=np.stack([pos(k) for k in A])
    landmark=cKDTree(anchors).query(p)[0]
    park=sh.distance(sh.points(p),G['r13132005'])
    mask &= (eye>115)&(landmark>104)&(park>42)
    roots=np.loadtxt('roots.tsv')
    tree=sh.points(roots[:,:2])
    trunk=shortest(tree,p,roots[:,2])
    crown=shortest(tree,p,np.abs(roots[:,3]))
    mask &= trunk>1.65
    # Reject walls and all deck footprints. Road centre remains reachable
    # in the C++ walk test using the engine's actual step and capsule.
    walls=np.loadtxt('walls.tsv')
    wall=shortest(sh.linestrings(walls[:,:4].reshape(-1,2,2)),p,walls[:,4])
    decks=np.loadtxt('decks.tsv')
    along1=decks[:,2:4]
    x=decks[:,4:5]*along1
    z=decks[:,5:6]*np.column_stack([-along1[:,1],along1[:,0]])
    corners=np.stack([decks[:,:2]+a*x+b*z for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]],axis=1)
    _,deck=nearest(sh.polygons(corners),p)
    lights=np.loadtxt('lights.tsv')
    existing=cKDTree(lights[:,[0,2]]).query(p)[0]
    mask &= (wall>1.35)&(deck>8)&(existing>32.)
    water=engineered_water()
    # Require a continuous open sweep, not an isolated culvert, pool or canal.
    part=max(sh.get_parts(water),key=lambda h:h.area)
    sh.prepare(part)
    mask &= sh.contains_xy(part,*(p+lake*25).T)
    bank=sh.distance(sh.points(p),part.boundary)
    mask &= (bank>1.15)&(bank<10.5)

    return dict(rows=rows,idx=idx,track=track,p=p,along=along,center=center,mask=mask,osm=osm,
                trunk=trunk,crown=crown,wall=wall,deck=deck,eye=eye,landmark=landmark,park=park,
                br=br,cause=cause,existing=existing,bank=bank)

# Authored islands of light, with chainages in metres on the source
# OSM paths. A gap here is intentional: never fill it because the previous
# polyline segment ended, or because there is another nearby road.
PLAN=[
    ('N1','w32078513',2.82,[296,336,378]),
    ('N2','w32078513',2.88,[580,618,655,695]),
    ('N3','w32078513',2.84,[961,1004,1047,1084,1127]),
    ('N4','w32078513',2.97,[1840,1879,1921,1962]),
    ('E1','w109587429',3.04,[982,945,902]),
    ('E2','w109587429',3.04,[785,739,699,658]),
    ('E3','w109587429',3.04,[532,503,463]),
    ('E4','w109587429',3.04,[294,245]),
    ('E5','w62124957',2.89,[254,215,173,134]),
    ('E6','w109587419',2.80,[137,174,205])]
# Sweep longer windows than the final group. Start a fresh decimation
# interval at the two major bends of the long east-shore walk.
WINDOWS=[(g,w,h,min(s)-42,max(s)+42) for g,w,h,s in PLAN[:4]]+[
    ('E1','w109587429',3.04,682,1036),
    ('E3','w109587429',3.04,388,682),
    ('E4','w109587429',3.04,0,388),
    ('E5','w62124957',2.89,0,260),
    ('E6','w109587419',2.80,0,260)]
def sweep(data):
    with open('targets.tsv','w') as f:
        for code,way,h,lo,hi in WINDOWS:
            m=data['mask']&(data['osm']==way)&(data['crown']>.25)
            idx=np.where(m)[0]
            stations=sh.line_locate_point(G[way],sh.points(data['center'][idx]))
            previous=-10.
            for i in np.argsort(stations):
                k=idx[i]
                s=stations[i]
                if s<lo or s>hi or s-previous<1.64:
                    continue
                previous=s
                print(code,k,*np.round(data['p'][k],4),*np.round(data['along'][k],7),h,file=f)

def readrays():
    rays=np.loadtxt('rays.tsv',dtype=str)
    return {int(r[1]):r[2:].astype(float) for r in rays}
def valid(r):
    y,bank,path,pole,water,mirror,depth,long=r
    return pole==5 and water==31 and mirror==1 and depth>.5 and long>0
def optimize(data,rays,plan):
    p=data['p']
    result=[]
    for group,way,h,stations in plan:
        items=[]
        current=[idx for idx,r in rays.items() if data['osm'][idx]==way and valid(r)]
        for target in stations:
            slot=[]
            # Prefer an airy, level verge and a gap in the canopy.
            # Rank equally accessible sites by the desired spacing and
            # the number of longer unobstructed views across water.
            for i in current:
                s=float(G[way].project(sh.Point(data['center'][i])))
                if abs(s-target)>22:continue
                d=data['rows'][i,9]*22
                d+=abs(data['bank'][i]-3.5)*.68
                d+=max(4.-data['trunk'][i],0)*1.6
                d-=min(4.,data['crown'][i])*1.2
                d-=int(rays[i][-1]).bit_count()*1.8
                slot.append((d+abs(s-target),i,s))
            slot.sort()
            assert slot,(group,target)
            items.append(slot[:9])
        best=math.inf
        chosen=None
        # At most five lamps in a group. Search small tuples offline.
        for combo in product(*items):
            q=np.array([p[q[1]] for q in combo])
            ds=np.linalg.norm(np.diff(q,axis=0),axis=1)
            if ds.min()<25 or ds.max()>54:continue
            score=sum(a[0] for a in combo)+np.sum(np.abs(ds-40))*.39
            if score<best:
                best=score
                chosen=combo
        assert chosen,(group,stations,items)
        for j,(_,i,s) in enumerate(chosen):
            name=group+chr(j+97)
            result.append((name,i,s,way,h,rays[i]))
    return result

def emit(data,selection):
    coords=[]
    report=[]
    with open('ShoreLamps.inl','w') as f:
        print('// WL1 x,z in metres. Normal {-u.z,u.x} faces the water. Last value is lamp height above ground.',file=f)
        print('// Lighting design on mapped verges. No measured lamp positions. © OpenStreetMap contributors, ODbL 1.0.',file=f)
        for name,i,s,way,h,r in selection:
            x,z=np.round(data['p'][i],4)
            coords.append((x,z))
            ux,uz=np.round(data['along'][i],7)
            y,bank,path,pole,water,mirror,depth,long=r
            long_mask=int(long)
            print('{{%.4ff,%.4ff},{%.7ff,%.7ff},%.2ff}, // %s'%(x,z,ux,uz,h,name),file=f)
            lng,lat=unproject([x,z])
            report.append(dict(id=name,way=way,chainage_m=round(s,3),path_index=int(data['idx'][i]),path_width_m=round(data['track'][i,5],2),
                               x=x,z=z,ux=ux,uz=uz,lens_h=h,y=round(y,5),lens_y=round(y+h,5),lon=round(lng,7),lat=round(lat,7),
                               bank_m=round(bank,4),edge_m=round(path,5),rise_m=round(data['rows'][i,9],4),
                               **{k+'_m':round(data[k][i],3) for k in ('trunk','crown','wall','deck','eye','landmark','park','br','cause','existing')},
                               water_depth_min=round(depth,3),pole_clear=int(pole),water_rays=int(water).bit_count(),mirror=int(mirror),
                               distant_mask=long_mask))
    distance=pdist(coords).min()
    assert distance>=25
    with open('ShoreLamps.csv','w',encoding='utf-8-sig',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=report[0].keys(),lineterminator='\n')
        writer.writeheader()
        writer.writerows(report)
    print('Lamps',len(report),'min spacing',round(distance,3))
    for k in ('edge_m','bank_m','trunk_m','crown_m','wall_m','deck_m','eye_m','landmark_m','park_m','br_m','cause_m','existing_m','rise_m'):
        print(k,min(d[k] for d in report),max(d[k] for d in report))
    return report

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True)
    parser.add_argument('--installed',type=Path)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--generate',action='store_true',help='report candidate differences without failing')
    args=parser.parse_args()
    output=args.output.resolve()
    if output==BASE or (ROOT/'final') in [output,*output.parents]:
        raise ValueError('Keep probe artifacts in a separate build directory')
    output.mkdir(exist_ok=True,parents=True)
    probe=args.exe.resolve()
    installed=args.installed.resolve() if args.installed else None
    os.chdir(output)
    assets=ROOT/'final/assets'
    subprocess.run([str(probe),str(assets),'sample'],check=True)
    data=prepare()
    sweep(data)
    subprocess.run([str(probe),str(assets),'audit'],check=True)
    rays=readrays()
    selected=optimize(data,rays,PLAN)
    report=emit(data,selected)
    with open('placement.tsv','w') as f:
        for d in report:
            print(*(d[key] for key in ('id','path_index','x','z','ux','uz','lens_h')),file=f)
    assert sum(len(lamps) for _,_,_,lamps in PLAN)==len(report)
    ref=GEO/'ShoreLamps.inl'
    site_hash=sha('ShoreLamps.inl')
    keys=['trunk_m','crown_m','bank_m','edge_m','eye_m','br_m','cause_m','existing_m','wall_m','deck_m','rise_m']
    lowhigh={k:[float(min(r[k] for r in report)),float(max(r[k] for r in report))] for k in keys}
    d=np.array([[r['x'],r['z']] for r in report])
    spacing=np.linalg.norm(np.diff(d,axis=0),axis=1)
    within=np.array([r['id'][:2]==q['id'][:2] for r,q in zip(report[:-1],report[1:])])
    def span(v):
        return [round(float(v.min()),3),round(float(v.max()),3)]
    installation={}
    if args.installed and not args.generate:
        completed=subprocess.run([str(installed),str(assets),'placement.tsv'],
                                  check=True,capture_output=True,text=True)
        last=completed.stdout.strip().splitlines()[-1]
        print(last)
        installation={'result':last, 'table':sha(ref)}
    digest=dict(installation=installation,source_sha256={str(p.relative_to(ROOT)):sha(p) for p in [
                   assets/'WestLake.bin',GEO/'survey.geojson.gz',GEO/'bake.py',GEO/'survey.py',GEO/'Geo.cpp',GEO.parent/'Promenade.cpp',GEO.parent/'Model.hpp']},
                model_sha256={p:sha(p) for p in ['paths.tsv','roots.tsv','views.tsv','walls.tsv','decks.tsv','lights.tsv']},
                probe_sha256={p:sha(BASE/p) for p in ['Survey.cpp','Installed.cpp','choose.py','run.sh']},
                result_sha256={p:sha(p) for p in ['ShoreLamps.inl','ShoreLamps.csv']},
                baseline_match=(site_hash==sha(ref)),
                candidate_count=len(data['p']),filtered=int(data['mask'].sum()),
                ray_tests=len(rays),eligible=sum(int(valid(r)) for r in rays.values()),
                selected=len(report),groups=len(PLAN),within_group_metres=span(spacing[within]),
                between_group_chords_metres=span(spacing[~within]),ranges=lowhigh,
                near_lake_sightlines=sum(r['water_rays'] for r in report),
                far_lake_sightlines=sum(r['distant_mask'].bit_count() for r in report))
    Path('Audit.json').write_text(json.dumps(digest,ensure_ascii=False,indent=2)+'\n')
    print('Table SHA-256',site_hash, 'matches reference',digest['baseline_match'])
    if not args.generate and not digest['baseline_match']:
        raise RuntimeError('Candidate table differs from reference. Check the run directory. The reference has not been touched.')
if __name__=='__main__':
    main()
