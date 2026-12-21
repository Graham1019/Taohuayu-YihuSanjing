"""Build the offline evidence tables using the same geometry, controls and route as the app."""
import sys, argparse, subprocess, itertools, hashlib, shutil, struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from survey import *
from bake import engineered_water,source_water,bank_distances,OMITTED,LIMITS
from scipy.ndimage import map_coordinates
from shapely.geometry import mapping,MultiLineString
from pyproj import Geod
import skyline

OUT=HERE/'atlas'
OUT.mkdir(exist_ok=True)
ASSETS=HERE.parents[1]/'assets'
DATE='2026-12-18'
VERSION='WL1'
GEOD=Geod(ellps='WGS84')
SITES=['sudi','quyuan','pinghu','duanqiao','liulang','huagang','leifeng','shuangfeng','jingci','santan']
LABELS=['苏堤春晓','曲院风荷','平湖秋月','断桥残雪','柳浪闻莺','花港观鱼','雷峰夕照','双峰插云','南屏晚钟','三潭印月']
TARGETS=['sudi','quyuan_marker','pinghu','duan','orioles','fishpond','leifeng','hongchun','bell','xiaoying']
# w975869949 is a nearby unnamed footprint, kept as a rejected match.
# The red two-storey pavilion sits over water on a rotated white plinth.
UNNAMED=Polygon(project([[120.1274420,30.2531896],[120.1274298,30.2531290],
                         [120.1275334,30.2531238],[120.1275456,30.2531843]]))
YINGXUN=rect(np.array([-1697.8,-893.4]),unit(np.array([.98915,.14695])),6.936/2,7.063/2)
POND_AXES={'lotus_bridge':(51714392,.5,[-1653.4306,-871.7632]),
           'lotus_rear':(51714399,.73,[-1764.4691,-881.277]),
           'jiuqu_roof':(51714396,24.75,[-1529.1791,-798.5168])}
OTHER={
    'sudi':'向北看压堤桥','sudi-walk':'堤上近看桥面','sudi-arch':'西侧看压堤桥孔',
    'quyuan':'九曲桥远望迎薰阁候选','quyuan-fir':'杉岸与两拱','quyuan-walk':'阁东茶台','quyuan-lotus':'隔荷望九曲桥','yudai':'玉带桥',
    'pinghu':'临水御书楼','pinghu-walk':'沿平台向东北望','pinghu-windows':'窗内借景','pinghu-maple':'窗边秋枫',
    'pinghu-rain':'灯影与湿石','jingci-rain':'净慈山门听雨','jingci-strike':'悬木与铜钟',
    'pinghu-fret':'月波亭花窗','pinghu-cat':'窗旁狸花猫','pinghu-portrait':'狸花猫肖像',
    'duanqiao':'北岸望断桥','duanqiao-walk':'断桥向西南回望','duanqiao-arch':'单孔桥洞',
    'xiling':'西泠桥与保俶塔','skiff':'西泠桥外摇橹舟','liulang':'柳巷与小桥','liulang-walk':'清波门方向','liulang-bird':'林下听鸟',
    'huagang':'红鱼池水岸','huagang-walk':'池畔步道','huagang-fish':'观鱼平台','huagang-maple':'西池枫影',
    'leifeng':'双投桥方向远眺','leifeng-walk':'南台基仰望','leifeng-balcony':'塔上眺湖','leifeng-overview':'俯看雷峰塔','leifeng-gallery':'檐下望层塔','leifeng-roof':'塔身与檐角',
    'shuangfeng':'南北两峰合景','shuangfeng-walk':'洪春桥题景处','shuangfeng-ridge':'湖面远眺群峰',
    'jingci':'山门与南屏山','jingci-walk':'钟楼外廊','jingci-bell':'楼上听钟','jingci-hall':'净慈寺中轴','jingci-aerial':'寺前俯看南屏山',
    'santan':'外湖西石塔','santan-walk':'我心相印亭','santan-west':'西石塔透孔','santan-pond':'岛园内湖','santan-circle':'圆门框三塔',
    'boat':'行舟初始视角','landing':'岛侧上船点','landing-su':'苏堤侧上船点',
    'tea':'湖畔茶席','teacup':'回程茶壶','map':'俯瞰全湖','lake':'北侧空中观景','canal':'侧望游船'}
DAYS=['O01/T01/D04/P01','O02/T02/D02/_K1A1566/_K1A1575','O03/T03/D10/P10','O04/T04/D01/P05','O05/T05/P02',
      'O06/T06/D05','O07/T07/D03','O08/T08','O09/T09/D09/P03/P04','O10/T10/D06/D07/D08/P06/P07']
def zone(view):
    for i,s in enumerate(SITES):
        if view.startswith(s):return i
    return {'xiling':3,'skiff':3,'tea':2,'teacup':2,'boat':9,'landing':9,'landing-su':0,'canal':9,'yudai':1}.get(view,-1)
def view_source(view):
    if view=='huagang-maple':return 'flora/Flora.cpp'
    if view=='skiff':return 'Scull.inl'
    if view in ('pinghu-cat','pinghu-portrait'):return 'Tabby.inl'
    if view in ('boat','landing','landing-su','tea','teacup','map','canal','lake','liulang-bird'):return 'Life.cpp'
    return 'architecture/ArchitectureViews.inl'
def refs(view):
    index=zone(view)
    if view=='sudi-arch':return 'P01/P09/D04'
    if view=='shuangfeng-ridge':return 'T08/O08/S04'
    if view=='quyuan':return '_K1A1566/_K1A1575/Q01/Q02'
    if view=='quyuan-fir':return '_K1A1558/_K1A1566/Q01'
    if view=='quyuan-lotus':return 'T02/Q01/Q02/Q03'
    if view=='quyuan-walk':return 'O02/T02/Q01/Q04'
    if view=='leifeng-roof':return 'D03/O07/T07'
    if view=='santan-circle':return 'T10/P07'
    if view=='pinghu-cat':return '_K1A1438/_K1A1443'
    if view=='pinghu-portrait':return '_K1A1443/_K1A1438'
    if view in ('pinghu-maple','pinghu-windows','pinghu-fret'):return '_K1A1473/D10'
    if view=='huagang-maple':return '_K1A1365/_K1A1398/_K1A1404'
    if view=='yudai':return '_K1A1595/_K1A1603'
    if view=='xiling':return '_K1A1526'
    if view=='skiff':return '_K1A1526/_K1A1459'
    if view in ('tea','teacup'):return 'D10/_K1A1473'
    return DAYS[index] if index>=0 else 'D03/D04'
def write(name,rows):
    if not rows:raise RuntimeError(name+' has no data')
    with (OUT/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,lineterminator='\n',fieldnames=list(rows[0]));w.writeheader()
        for r in rows:w.writerow(r)
def tofloat(value,decimals=3):return float(round(float(value),decimals))
def wgs(p):
    lon,lat=unproject(p)
    return {'longitude':round(float(lon),7),'latitude':round(float(lat),7)}
def loc(p):return {**wgs(p),'x_m':tofloat(p[0]),'z_m':tofloat(p[1])}
def bearing(v):return float(np.degrees(np.arctan2(v[0],-v[1]))%360)
def axis_line(route):
    line=merge(route)
    if line.coords[-1][1]>line.coords[0][1]:line=sh.reverse(line)
    return line
def axis_samples(tmp):
    lines={}
    for k,idx in [('su',SU),('bai',BAI),('xi',[28538250])]:
        g=axis_line(idx)
        if k=='xi':
            a,b=sh.get_coordinates(g)[[0,-1]]
            u=unit(b-a);g=LineString([a-u*15,b+u*15])
        lines[k]=g
    with (tmp/'axis.tsv').open('w') as f:
        for k,g in lines.items():
            for direction,line in [('SN',g),('NS',sh.reverse(g))]:
                ds=np.r_[np.arange(0,line.length,.15),line.length]
                for d,(x,z) in zip(ds,sh.get_coordinates(sh.line_interpolate_point(line,ds))):
                    f.write(f'{k}_{direction} {d:.5f} {x:.6f} {z:.6f}\n')
def stable_sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
class Inspector:
    def __init__(self,exe,tmp):
        self.exe=exe.resolve();self.tmp=tmp.resolve();self.tmp.mkdir(exist_ok=True,parents=True)
        axis_samples(self.tmp)
        self.run('terrain');self.run('world')
        self.waypoints=np.loadtxt(self.tmp/'views.tsv',dtype=str)
        self.views={r[0]:r[1:].astype(float) for r in self.waypoints}
        self.route=np.loadtxt(self.tmp/'cruise.tsv')
        self.water=engineered_water();self.orig=source_water()
        self.info={'date':DATE,'version':VERSION,'sha256':stable_sha(ASSETS/'WestLake.bin')}
    def run(self,mode):subprocess.run([self.exe,ASSETS,self.tmp,mode],check=True)
    def sample(self,points):
        p=np.asarray(points).reshape(-1,2)
        p.astype('<f4').tofile(self.tmp/'points.f32')
        self.run('sample')
        a=np.fromfile(self.tmp/'samples.f32',dtype='<f4').reshape(-1,3)
        assert len(a)==len(p) and np.isfinite(a).all() and a[:,0].min()>-2.9
        return a
    def binary(self):
        with (ASSETS/'WestLake.bin').open('rb') as f:
            magic,n,k,t=struct.unpack('<8sIII',f.read(20))
            assert magic==b'WLXH2026'
            v=np.fromfile(f,dtype='<f4',count=4*n).reshape(n,4)
            triangles=np.fromfile(f,dtype='<u4',count=4*k).reshape(k,4)
            tracks=np.fromfile(f,dtype='<f4',count=6*t).reshape(t,6)
            assert f.read()==b''
        self.v=v;self.tris=triangles;self.tracks=tracks
        # Re-evaluate the area after storing the vertices as runtime floats.
        q=v[triangles[:,:3]][:,:,[0,2]].astype('f8')
        a=q[:,1]-q[:,0];b=q[:,2]-q[:,0];area=(a[:,1]*b[:,0]-a[:,0]*b[:,1])*.5
        x,z,r,s=LIMITS
        assert area.min()>0 and abs(area.sum()-(r-x)*(s-z))<.5
        wet=area[triangles[:,3]==3].sum()
        assert abs(wet-self.water.area)<1.
        counts=np.loadtxt(self.tmp/'mesh.tsv',dtype=int)
        self.info.update({'vertices':n,'triangles':k,'paths':t,'water_m2':tofloat(wet),
                          'shore_vertices':int((v[:,3]==0).sum()),'ground_batches':int(counts[0]),
                          'draw_vertices':int(counts[1]),'draw_triangles':int(counts[2]),
                          'decks':int(counts[3]),'walls':int(counts[4])})
        self.info['area']={'main_relation':tofloat(G['r2308774'].area),'source':tofloat(self.orig.area),
            'island':tofloat(way(4335999).area),'inner_source':tofloat(min(g.area for g in sh.get_parts(G['r2308774']))),
            'land_delta':tofloat(self.orig.area-self.water.area)}
        # Match probe values to actual engine mesh vertices and triangle centroids.
        rng=np.random.default_rng(1334)
        indices=rng.choice(len(triangles),min(12000,len(triangles)),replace=False)
        tri=v[triangles[indices,:3]]
        # Exclude ultra-thin facets whose centroid does not survive a float cast.
        tri=tri[area[indices]>.15]
        q=tri[:,:,:3].mean(axis=1,dtype=np.float64)
        p=self.sample(q[:,[0,2]])
        self.info['terrain_sample']={'count':len(q),'max_m':tofloat(np.max(np.abs(q[:,1]-p[:,0])),6)}
        assert np.max(np.abs(q[:,1]-p[:,0]))<.02
        side=tracks[np.isclose(tracks[:,4],2.28),:4].reshape(-1,2,2)
        pts=(side[:,0,None]+(side[:,1,None]-side[:,0,None])*np.linspace(0.,1.,20)[None,:,None]).reshape(-1,2)
        h=self.sample(pts)
        self.info['bai_walks']={'number':len(pts),'min_y':tofloat(h[:,0].min()),'max_y':tofloat(h[:,0].max()),
                                  'min_bank':tofloat(h[:,1].min())}
        assert h[:,0].min()>.7 and h[:,1].min()>.5
    def references(self):
        rows=[dict(row) for row in A.values()]
        # Model-only offsets are kept separate from the source point. No
        # projected viewpoint is substituted for a mapped hero footprint.
        def model(id,name,kind,p,src,uncertainty,photos,note):
            rows.append(dict(id=id,name=name,type=kind,ref=src,sourceCRS='WL1 local',
                   **loc(p),basis='lake=0',range_m=uncertainty,refs=photos,
                   note=note,observed=DATE,version=VERSION))
        center=np.array([-342.56,-1039.71]);u=unit(np.array([1.,-1.]))
        model('reading_room','御书楼模型参考心','building',center,'w1470146570','5-15','D10/O03',
              '临水平台局部轴朝东北，御书楼、翼廊和曲桥依此展开')
        model('pinghu_stele','平湖秋月御碑亭模型','marker',frame(center,u,[9,-7]),'n13686504507','7-15','D10/P10',
              '东北曲桥头，另保留数据库名点 pinghu_marker')
        model('yuebo_model','月波亭模型','building',frame(center,u,[-9,-7]),'n13686504506','7-15','D10/T03',
              '对侧桥头，另保留数据库名点 yuebo')
        model_center=pt(YINGXUN)
        err=np.linalg.norm(model_center-pt(UNNAMED))
        assert err>15 and way(975710351).covers(YINGXUN)
        fit={}
        for k,(ref,t,center) in POND_AXES.items():
            line=way(ref)
            point=np.array(line.interpolate(t,normalized=(t<=1)).coords[0])
            fit[k]=dict(way=ref,chainage=t if t>1 else t*line.length,
                        line_point=loc(point),computed_delta_m=tofloat(np.linalg.norm(center-point),5))
            assert fit[k]['computed_delta_m']<.04,fit[k]
        self.info['yingxun_candidate']={'ref':'w975710351','building_tag':None,'axes':fit,
               'rejected_ref':'w975869949','rejected_center':loc(pt(UNNAMED)),
               'model_center':loc(model_center),'rejected_distance_m':tofloat(err,5),
               'guide':'https://apiv4.cst123.cn/cst/news/shareDetail?id=395214228333527040'}
        model('yingxun','迎薰阁模型（候选）','building',model_center,'w975710351','5-15','O02/_K1A1566/_K1A1575/Q01/Q04/Q05',
              '用航拍、正射与两焦段视线定位。w975710351 只标园区，未具名楼 w975869949 与双拱、匾额朝向及白台不合')
        model('lotus_bridge','荷塘东短拱','bridge',POND_AXES['lotus_bridge'][2],'w51714392','3-12','_K1A1558/_K1A1566/_K1A1575/T02/Q01/Q02',
              '桥段中点，正反视线经过同一座桥，跨径、阶高及接岸依据航拍与栏柱尺度推定')
        model('lotus_rear','荷塘西短拱','bridge',POND_AXES['lotus_rear'][2],'w51714399','5-15','_K1A1558/Q01',
              '从南向北约 73% 处。拱顶偏离中点，西岸尽端植被遮蔽，形制推定')
        model('jiuqu_roof','九曲桥南段歇山亭','building',POND_AXES['jiuqu_roof'][2],'w51714396','4-12','T02/Q01/Q02/Q03',
              '自南端沿折桥 24.75 米，T02 白山面与正脊按此视线相交，名称未定')
        model('willow_gate','柳浪闻莺门楼','building',[810.5,354.8],'r13132005','15-40','O05/T05',
              '东入口方向，区别于闻莺碑亭')
        model('willow_bridge','柳浪小桥','bridge',[541.51,339.19],'w1391161158','6-16','T05',
              '以南侧柳荫道接岸和水巷定位')
        model('huagang_marker','花港观鱼御碑模型','marker',pos('huagang_entry'),'n1881729397','15-40','O06/D05',
              '与花港东侧景名点共址的解释性建模，非红鱼池中心')
        model('xizhao_marker','雷峰夕照碑亭模型','marker',pos('leifeng')+[-80,0],'w975360504','20-40','D03',
              '塔西复原，缺少独立精确碑位测量')
        model('temple_gate','净慈寺山门基准','building',[-70.55,1484.96],'w445291616','6-18','D09',
              '沿寺院中轴向南抬升，另记钟楼')
        model('nanping_marker','南屏晚钟碑亭模型','marker',
              frame([-70.55,1484.96],unit(np.array([.992,-.126])),[17.7,-18.42]),'w445291616','8-20','O09/T09/D09',
              '山门前东侧，沿门庭坐标轴定位')
        model('huxin_model','湖心亭模型','building',[-513.671,-397.61],'w4337963','8-20','D04',
              '位于湖心亭岛，另保留名点 huxinting')
        model('north_mast','北高峰发射塔轮廓','tower',pos('north')+[-12,4],'n2763362675','20-50','T08/S04',
              '历史 75 米为轮廓依据，主塔相对峰顶位移与副塔高度为远景设计，非现状实测')
        pts=np.array([[float(a['x_m']),float(a['z_m'])] for a in rows])
        # Raw GLO-30 samples at the same positions. EGM2008 heights are
        # surface returns, not a reference for the top of each monument.
        px=np.vstack((298.+pts[:,1]*3600/110850,442.+pts[:,0]*3600/96250))
        raw=map_coordinates(np.load(HERE/'glo30.npz')['height'],px,order=1,mode='nearest')
        samples=self.sample(pts)
        for a,s,y in zip(rows,samples,raw):
            a.update(terrain_y=tofloat(s[0]),bank_m=tofloat(s[1]),DSM_m=tofloat(y,1),
                     map_link=link(a['ref']))
        write('GeoAnchor',rows)
        self.anchors=rows
        self.info['anchors']=len(rows)
        errors=[np.linalg.norm(project([float(e['longitude']),float(e['latitude'])])-p) for e,p in zip(rows,pts)]
        self.info['wgs_roundtrip_m']=tofloat(max(errors),5)
        estimates={'leifeng':(120+8/60+42/3600,30+14/60+2/3600,'雷峰塔'),
                   'duan':(120+8/60+49/3600,30+15/60+39/3600,'断桥'),
                   'baochu':(120+8/60+37/3600,30+15/60+48/3600,'保俶塔')}
        self.info['controls']={k:dict(**loc(project([x,z])),error_m=tofloat(np.linalg.norm(pos(k)-project([x,z])),2),
            url='https://zh.wikipedia.org/wiki/'+title) for k,(x,z,title) in estimates.items()}
        pairs=[]
        for a,b in itertools.combinations(A.keys(),2):
            p,q=pos(a),pos(b)
            az,az2,dist=GEOD.inv(*unproject(p),*unproject(q))
            length=float(np.linalg.norm(q-p))
            angle=bearing(q-p)
            pairs.append(dict(start=a,end=b,distance_m=tofloat(length),azimuth_deg=tofloat(angle),
                       geodesic_m=tofloat(dist),geodesic_azimuth_deg=tofloat(az%360),projection_delta_m=tofloat(length-dist,5),
                       azimuth_delta_deg=tofloat((angle-az+180)%360-180,6)))
        all_dist=np.abs([row['projection_delta_m'] for row in pairs])
        self.info['geodesic']={'pairs':len(pairs),'max':tofloat(all_dist.max()),'worst':pairs[int(all_dist.argmax())],
                               'max_azimuth':max(abs(row['azimuth_delta_deg']) for row in pairs)}
        write('Pairs',pairs)
    def viewpoints(self):
        rows=[]
        for id,p in self.views.items():
            u=p[3:6]-p[:3];i=zone(id)
            row=dict(id=id,name=OTHER.get(id,id),scene=LABELS[i] if i>=0 else '全湖',type='Viewpoint',
                     sourceCRS='WL1 local',**loc(p[[0,2]]),eye_y=tofloat(p[1]),basis='lake=0',
                     azimuth_deg=tofloat(bearing(u[[0,2]])),pitch_deg=tofloat(np.degrees(np.arctan2(u[1],np.hypot(u[0],u[2])))),
                     FOV_vertical_deg=tofloat(p[6],2),
                     FOV_horizontal_16x9_deg=tofloat(np.degrees(2*np.arctan(np.tan(np.radians(p[6]*.5))*16/9)),2),
                     aim_x=tofloat(p[3]),aim_y=tofloat(p[4]),aim_z=tofloat(p[5]),
                     terrain_y=tofloat(p[7]),support_y=tofloat(p[8]),refs=refs(id),
                     source=view_source(id),
                     uncertainty='创作机位，经纬度由局部坐标反算，非摄影者定位',observed=DATE,version=VERSION)
            rows.append(row)
        write('Viewpoint',rows)
        self.info['viewpoints']=len(rows)
        assert len(self.views)==len(self.waypoints) and all(x in self.views for x in SITES)
    def routes(self):
        data=np.loadtxt(self.tmp/'walk.tsv',dtype=str)
        checks=[];walks={};navigation=[]
        def nav(id,name,typ,p,src,refs):
            navigation.append(dict(id=id,name=name,type=typ,sourceCRS='WL1 local',**loc(p[[0,2]]),
                        floor_y=tofloat(p[1]),basis='lake=0',source=src,refs=refs,uncertainty='模型导航节点',observed=DATE,version=VERSION))
        for k in np.unique(data[:,0]):
            row=data[data[:,0]==k,1:].astype(float);walks[k]=row
            drift=row[:,5].max();blocked=np.count_nonzero(row[:,6]==0)
            a=dict(route=k,count=len(row),length_m=tofloat(row[-1,0]),min_y=tofloat(row[:,3].min()),
                   max_y=tofloat(row[:,3].max()),max_step_m=tofloat(np.abs(np.diff(row[:,3])).max(),4),
                   max_error_m=tofloat(drift,6),blocked=int(blocked))
            checks.append(a)
            assert drift<.05 and blocked==0,k+' blocked or off route'
            if k.endswith('SN'):
                group=k.split('_')[0];ch={'su':'苏堤','bai':'白堤','xi':'西泠桥'}[group]
                lead={'su':'D04/P01','bai':'D01/O04','xi':'_K1A1526'}[group]
                for i in [*range(0,len(row),800),len(row)-1]:
                    r=row[i]
                    nav(f'{group}-{i:05d}',f'{ch}自南向北 {r[0]:.0f} 米','walk',r[[1,3,2]],'World::walk',lead)
        write('Traversal',checks)
        self.info['walks']=checks
        summary=[]
        for w,k,label,length,width,clear in BRIDGES:
            group='su' if w in SU else 'bai' if w in BAI else 'xi'
            route=walks[group+'_SN']
            i=np.argmin(np.linalg.norm(route[:,1:3]-pos(k),axis=1))
            row=route[i]
            p=midpoint(w);u=axis(w)
            # Span endpoints are measured on the *engine* shoreline, not
            # inferred by subtracting the public arch length a second time.
            cross=LineString([p-u*10,p+u*10]).intersection(self.water)
            water_run=next(piece.length for piece in sh.get_parts(cross) if piece.distance(Point(p))<.01)
            survey_obj='w'+str(w)
            nav('deck-'+k,label+'桥面','bridge',row[[1,3,2]],survey_obj,A[k]['refs'])
            summary.append(dict(id=k,name=label,axis=group,ref=survey_obj,station_m=tofloat(row[0]),
                azimuth_deg=tofloat(bearing(u)),osm_segment_m=tofloat(way(w).length),published_clear_m=clear,
                terrain_gap_m=tofloat(water_run),margin_m=tofloat(water_run-clear),width_m=width,
                top_y=tofloat(row[3]),bed_y=tofloat(row[4]),refs=A[k]['refs']))
            assert water_run>clear-.01 and row[4]<-.6 and row[3]>2.2
        assert all(summary[i]['station_m']<summary[i+1]['station_m'] for i in range(5))
        self.info['bridges']=summary
        write('Bridges',summary)
        q=self.route
        info=dict(length=tofloat(q[-1,0]),samples=len(q),shallowest_m=tofloat(-q[:,4].max(),5),
                  center_min_m=tofloat(-q[:,3].max(),5),tower_clearance=[tofloat(v,5) for v in q[:,5:].min(axis=0)])
        assert info['shallowest_m']>.7 and min(info['tower_clearance'])>6.5 and np.all(np.diff(q[:,0])>0)
        with gzip.GzipFile(filename=str(OUT/'Cruise.csv.gz'),mode='wb',mtime=0) as stream:
            stream.write(b's_m,x_m,z_m,bed_m,highest_bed_m,west_m,east_m,third_m\n')
            np.savetxt(stream,q,delimiter=',',fmt='%.5f')
        dock=np.loadtxt(self.tmp/'docks.tsv')
        piers=np.loadtxt(self.tmp/'piers.tsv')
        pier_samples=[]
        info['docks']=[]
        for j,name in enumerate(('小瀛洲','苏堤')):
            pts=dock[dock[:,0]==j,2:]
            dist=float(np.linalg.norm(pts[-1,:2]-pts[0,:2]))
            surface=piers[piers[:,0]==j,1:]
            assert len(surface)==161*17 and np.isfinite(surface).all()
            gap=surface[:,5]-surface[:,4]
            end=surface[surface[:,0]==160]
            info['docks'].append(dict(name=name,land_walk_m=tofloat(dist),min_deck=tofloat(pts[:,3].min()),
                                      end_terrain=tofloat(pts[-1,2]),pier_count=len(surface),
                                      pier_land_y=tofloat(end[0,5],5),min_top_gap_m=tofloat(gap.min(),5),
                                      land_gap_min_m=tofloat((end[:,5]-end[:,4]).min(),5)))
            for station,col,x,z,ground,deck in surface:
                pier_samples.append(dict(pier=j,station=int(station),across=int(col),x_m=tofloat(x,5),z_m=tofloat(z,5),
                                terrain_y=tofloat(ground,5),deck_y=tofloat(deck,5),above_terrain_m=tofloat(deck-ground,5)))
            assert gap.min()>0, name+' pier intersects terrain'
            assert dist>7.9 and pts[-1,2]>.65 and pts[:,4].all()
            nav('landing-'+str(j),name+'栈桥上船处','pier',pts[0,[0,3,1]],'Cruise::build','P06' if j==0 else 'D04')
            nav('ashore-'+str(j),name+'栈桥接岸处','land',pts[-1,[0,3,1]],'World::walk','P06' if j==0 else 'D04')
            r=self.route[0 if j==0 else -1]
            nav('mooring-'+str(j),name+'泊船点','mooring',np.array([r[1],0,r[2]]),'Cruise::build','P06' if j==0 else 'D04')
        write('Navigation',navigation)
        write('Piers',pier_samples)
        self.info['cruise']=info
    def line_of_sight(self):
        tops={r['id']:r['top_y'] for r in self.info['bridges']}
        plans=[('shuangfeng','north',305.5),('shuangfeng','south',249.5),('xiling','baochu',108.3),
               ('leifeng','leifeng',111.65),('duanqiao','duan',tops['duan']),('sudi','yadi',tops['yadi'])]
        rays=[];out=[];coords=[]
        for view,k,height in plans:
            v=self.views[view];start=v[[0,2]]
            target=pos(k);vec=target-start;dist=np.linalg.norm(vec)
            t=np.linspace(0,1,int(np.ceil(dist/1.5))+1)
            xy=start+vec*t[:,None];coords.append(xy)
            rays.append((view,k,height,start,target,vec,dist,t,xy))
        values=iter(self.sample(np.vstack(coords))[:,0])
        for view,k,height,start,target,vec,dist,t,xy in rays:
            y=self.views[view][1];samples=np.fromiter(itertools.islice(values,len(t)),float)
            grade=y+t*(height-y)
            pitch=np.degrees(np.arctan2(height-y,dist))
            delta=(bearing(vec)-bearing(self.views[view][[3,5]]-start)+180)%360-180
            close=t*dist>min(.02*dist,60)
            segments=close & (t<.97)
            i=np.argmin(np.where(segments,grade-samples,1e5))
            occupied=np.where(samples>.18,15.,0.)
            canopy=pitch-np.degrees(np.arctan2(samples+occupied-y,np.maximum(t*dist,.01)))
            near=close&(t<.68)
            a=dict(view=view,target=k,range_m=tofloat(dist),azimuth_deg=tofloat(bearing(vec)),
                 az_offset_deg=tofloat(delta),angle_deg=tofloat(pitch),height_y=tofloat(height),
                 bare_min_m=tofloat((grade-samples)[i]),bare_limit_x=tofloat(xy[i,0]),bare_limit_z=tofloat(xy[i,1]),
                 upper_canopy_gap_deg=tofloat(np.min(canopy[near])) if view=='shuangfeng' else '')
            out.append(a)
            if view=='shuangfeng':
                assert a['bare_min_m']>0.
                assert a['upper_canopy_gap_deg']>1.5
                assert abs(delta)<np.degrees(np.arctan(np.tan(np.radians(self.views[view][6]/2))*16/9))
        self.info['los']=out
        write('Sightlines',out)
        v=self.views['xiling']
        f=unit(v[3:6]-v[:3])
        right=unit(np.cross(f,[0.,1.,0.]));up=np.cross(right,f)
        px=460/(16/9*math.tan(math.radians(v[6]*.5)))
        projection={}
        for k,h in [('mucai',5.),('xiling',0.),('baochu',108.3),('duan',0.)]:
            x,z=pos(k);ray=np.array([x,h,z])-v[:3]
            projection[k]=[tofloat(460+px*(ray@right)/(ray@f),1),tofloat(306.5-px*(ray@up)/(ray@f),1)]
        self.info['projection_1526']=projection
    def photo(self):
        # Image positions manually read from the supplied references at the
        # stated sizes. Compare horizontal coverage after matching frame width.
        # No survey claim and no photographic pixels in any runtime asset.
        frames=[
          ('_K1A1526','xiling',920,613,[
              ('mucai',5.,54,None,'慕才亭中线'),('xiling',0.,327,410,'西泠桥孔水位'),
              ('baochu',108.3,415,191,'保俶塔尖'),('duan',0.,None,None,'断桥孔水位，作为反例')]),
          ('T04','duanqiao',800,581,[('duan',0.,525,320,'断桥孔水位')]),
          ('O07','leifeng',740,430,[('leifeng',111.65,103,151,'雷峰塔尖'),('xiying',4.,664,None,'夕影亭中线')]),
          ('T08','shuangfeng',800,488,[('south',249.5,177,126,'左峰推定南高峰'),
                                      ('north',305.5,668,143,'右峰天线下坡顶推定北高峰')]),
          ('O10','santan',740,430,[('west',2.32,181,176,'西石塔顶'),('west',0.,181,383,'西石塔水位'),
               ('east',2.32,333,272,'东石塔顶'),('east',0.,333,293,'东石塔水位'),('leifeng',111.65,595,217,'雷峰塔尖')]),
          ('T10','santan-walk',800,684,[('east',2.32,176,359,'左框东石塔顶'),('third',2.32,409,360,'中框南石塔顶'),
                                        ('west',2.32,658,361,'右框西石塔顶')])]
        measured=[]
        for image,view,width,height,targets in frames:
            v=self.views[view]
            forward=unit(v[3:6]-v[:3])
            right=unit(np.cross(forward,[0.,1.,0.]))
            up=np.cross(right,forward)
            focal=width*.5/(16/9*math.tan(math.radians(v[6]*.5)))
            for k,h,x,y,label in targets:
                p=pos(k)
                ray=np.array([p[0],h,p[1]])-v[:3]
                u=width/2+focal*(ray@right)/(ray@forward)
                w=height/2-focal*(ray@up)/(ray@forward)
                measured.append(dict(photo=image,view=view,anchor=k,object=label,width_px=width,height_px=height,
                    azimuth_deg=tofloat(bearing(ray[[0,2]])),range_m=tofloat(np.linalg.norm(ray[[0,2]])),
                    height_y=h,read_u=x,read_v=y,model_u=tofloat(u,1),model_v=tofloat(w,1),
                    dx_px=tofloat(u-x,1) if x is not None else None,dy_px=tofloat(w-y,1) if y is not None else None,
                    in_frame=int(0<=u<width and 0<=w<height and ray@forward>0),
                    use='机位拟合' if image in ('_K1A1526','O10','T08') else '构图参照'))
        write('PhotoFit',measured)
        self.info['photo']={'images':len(frames),'rows':len(measured)}
    def coast(self):
        dropped=[]
        for k in OMITTED:
            g=way(k)
            removed=next(q for q in sh.get_parts(self.orig) if q.covers(g.representative_point()))
            points=sh.get_coordinates(removed.boundary.segmentize(.8))
            y=self.sample(points)[:,0]
            dropped.append(dict(ref='w'+str(k),**loc(pt(removed)),source_m2=tofloat(removed.area),
                nearest_water_m=tofloat(removed.distance(self.water)),rim_min_y=tofloat(y.min()),rim_max_y=tofloat(y.max()),
                link=link('w'+str(k))))
        self.info['peripheral_exclusions']=dropped
        write('Peripheral',dropped)
        exceptions=[way(k).buffer(2) for k in (*OMITTED,1470146570)]
        exceptions.extend(rect(midpoint(w),axis(w),.5*length+13,22) for w,k,n,length,width,clear in BRIDGES)
        mask=sh.union_all(exceptions)
        def compare(before,after):
            # Sample each ring at nearly uniform 1.5-m arc intervals.
            points=[]
            for line in sh.get_parts(before.boundary):
                n=int(math.ceil(line.length/1.5))
                pts=sh.get_coordinates(sh.line_interpolate_point(line,np.arange(n)*line.length/n))
                points.append(pts)
            p=np.concatenate(points)
            off=np.abs(bank_distances(after,p));idx=int(off.argmax())
            stable=off[~sh.intersects_xy(mask,p[:,0],p[:,1])]
            return dict(count=len(p),normal_count=len(stable),normal_max=tofloat(stable.max(),4),
                        normal_p95=tofloat(np.quantile(stable,.95),4),p50=tofloat(np.median(off),4),p95=tofloat(np.quantile(off,.95),4),
                        p99=tofloat(np.quantile(off,.99),4),maximum=tofloat(off[idx]),max_at=list(p[idx].round(2)))
        self.info['shore_change']={'source_to_render':compare(self.orig,self.water),
                                   'render_to_source':compare(self.water,self.orig)}
        major=sorted(sh.get_parts(self.water),key=lambda g:-g.area)[0]
        assert all(major.contains(Point(pos(k))) for k in ['west','east','third'])
        assert all(not self.water.contains(Point(pos(k))) for k in ['ruan','huxin','sudi','bell','leifeng'])
        self.info['shore_length_m']=tofloat(self.water.length)
        self.info['tower_island_distances_m']=[tofloat(Point(pos(k)).distance(way(4335999))) for k in ('west','east','third')]
        self.info['tower_lengths_m']=[tofloat(np.linalg.norm(pos(k)-pos(l))) for k,l in [('west','east'),('east','third'),('third','west')]]
        self.info['sudi_marker_south_m']=tofloat(-axis(30072130)@(pos('sudi')-pos('yadi')))
        self.info['bridge_outline_diff_m']={k:tofloat(np.linalg.norm(pos(k)-pt(way(i)))) for k,i in
                                            [('jindai',1466925248),('duan',1466925249)]}
    def contours(self,level):
        xyz=self.v[self.tris[:,:3],:3].astype(float)
        active=(xyz[:,:,0].mean(axis=1)<650)&(xyz[:,:,1].min(axis=1)<level)&(xyz[:,:,1].max(axis=1)>=level)
        tri=xyz[active]
        nxt=np.roll(tri,-1,axis=1)
        edges=(tri[:,:,1]<level)!=(nxt[:,:,1]<level)
        a,b=tri[edges],nxt[edges]
        t=(level-a[:,1])/(b[:,1]-a[:,1])
        p=(a+(b-a)*t[:,None])[:,[0,2]].reshape(-1,2,2)
        line=sh.line_merge(sh.multilinestrings(np.round(p,3)))
        bounds=box(-6400,-2900,500,3470)
        return MultiLineString([g.simplify(3.0) for g in sh.get_parts(line.intersection(bounds)) if g.length>110])
    def regions(self):
        rows=[];geo=[]
        def add(k,label,typ,g,src,accuracy,photos,note):
            c=pt(g)
            rec=dict(id=k,name=label,type=typ,ref=src,sourceCRS='WGS84' if src[0] in 'wr' else 'WL1 local',
                **loc(c),basis='lake=0',area_m2=tofloat(g.area,1),length_or_perimeter_m=tofloat(g.length,1),
                range_m=accuracy,refs=photos,note=note,observed=DATE,version=VERSION)
            rows.append(rec)
            geo.append(dict(type='Feature',id=k,properties=rec,geometry=mapping(sh.transform(g,lambda p:unproject(p).round(8)))))
        add('lake','西湖原始水域','water',G['r2308774'],'r2308774','5-20','D04/P06','外湖和小瀛洲内水，含多岛孔环')
        add('source','导入全部水体','water',self.orig,'OSM + 0.02 m','5-20','D02/D04/D05/P06','叠加园池和外围水体，未修改桥孔')
        add('shore','运行时湖岸与池岸','water',self.water,'bake.py','5-20','D02/D04/D05/P06','建筑架空处回填水域，以实有桥跨修正接岸')
        add('su','苏堤中轴','walk',axis_line(SU),'/'.join('w'+str(i) for i in SU),'3-12','D04/P01','南向北，含桥段')
        add('bai','白堤中轴','walk',axis_line(BAI),'/'.join('w'+str(i) for i in BAI),'3-12','D01/O04','孤山东侧至北山街')
        add('xing','西泠桥段','walk',way(28538250),'w28538250','5-15','_K1A1526','道路映射范围，行走核验向两端各延长15米')
        for k,id in [('quyuan','w975710351'),('pinghu','w1470146570'),('liulang','r13132005'),
                     ('huagang','w975340430'),('fishpond','r2134798'),('jingci','w445291616'),
                     ('xiaoying','w4335999'),('huxin','w4337963'),('ruan','w4337964'),('santan','w975360503')]:
            a=A[k];add(k,a['name'],a['type'],G[id],id,a['range_m'],a['refs'],'示意轮廓，面积重心不作为导航点')
        add('yingxun_candidate','迎薰阁白台推定轮廓','building',YINGXUN,'WL1/Q01/Q05','5-15','O02/_K1A1566/_K1A1575/Q01/Q05',
            '7 米见方，沿建筑轴投影，位置和方向来自航拍、正射与相反视线。名称待现场核对')
        add('unnamed_949','未具名邻楼（对照）','building',UNNAMED,'w975869949','10-25','_K1A1575/Q01',
            '保留旧候选用于对照，不再作为壶中双檐楼的定位依据')
        for k,(ref,_,_) in POND_AXES.items():
            add(k+'_axis',{'lotus_bridge':'东短拱','lotus_rear':'西短拱','jiuqu_roof':'九曲桥'}[k]+'轴线',
                'bridge',way(ref),'w'+str(ref),'3-15','Q01/Q02/_K1A1558','实际采用的步道线，拱形、接岸段与桥亭为模型细化')
        for k in ('chang','chang_wing','yue_walk','fuxing','jiuyao_tea','jiuyao_rest'):
            a=A[k]
            add(k,a['name'],a['type'],G[a['ref']],a['ref'],a['range_m'],a['refs'],a['note'])
        add('yue_lift','岳湖水下台推定外框','platform',
            rect([-1402.1,-812.0],unit(np.array([.8787,.4773])),27.,27.72),'WL1/Y02/Y03/Y06','8-25','Y02/Y03/Y06',
            '由约三千平方米、航片方位和灯排反推。昼夜两态仅作工程示意')
        add('leifeng','雷峰夕照园区','region',way(975360504),'w975360504','15-40','D03/O07','南岸夕照山一带')
        add('inner','小瀛洲内湖','water',min(sh.get_parts(G['r2308774']),key=lambda x:x.area),'r2308774','4-15','P06','岛内独立外环，保留局部陆地孔')
        for i in OMITTED:
            add('excluded'+str(i),'离湖独立水体','excluded',way(i),'w'+str(i),'5-20','无',
                '保留源轮廓，未按统一湖面下挖，见 Peripheral.csv')
        add('cruise','行舟采样线','boat',LineString(self.route[:,1:3]).simplify(.02),'Cruise::sample','游戏内设计','D06/D07/D08/P06','栈桥间实际运行路径，图示简化至0.02米')
        for k in ('north','south'):
            add('sight_'+k,'观景位至'+A[k]['name'],'sight',LineString([self.views['shuangfeng'][[0,2]],pos(k)]),
                'ArchitectureViews.inl',A[k]['range_m'],'O08/T08','地图投影线，详见通视表')
        for h in (100,200,275):
            add('ridge'+str(h),f'山地等高线 +{h} m','contour',self.contours(h),'WestLake.bin',
                '约30米栅格','O08/T08','三角网等高线，简化至3米，仅保留110米以上的线段')
        paths=sh.multilinestrings(self.tracks[:,0:4].reshape(-1,2,2))
        add('paths','全部已载入路线','paths',paths,'WestLake.bin','3-20','D02/D04/D05/P06',
            '线段含铺装路径、桥梁、连接段及避植线，各段可行性需结合建筑与水面')
        write('SiteRegion',rows)
        obj=dict(type='FeatureCollection',attribution='© OpenStreetMap contributors, ODbL 1.0. Copernicus WorldDEM-30. See NOTICE.md.',features=geo)
        with gzip.GzipFile(filename=str(OUT/'SiteRegion.geojson.gz'),mode='wb',mtime=0) as f:
            f.write(json.dumps(obj,separators=(',',':'),ensure_ascii=False).encode())
        self.info['regions']=len(rows)
    def urban(self):
        city=skyline.collect()
        ps=np.asarray([[b['x'],b['z']] for b in city])
        heights=self.sample(ps)
        rows=[]
        for b,xy,h in zip(city,ps,heights):
            ref='w'+str(b['ref'])
            rows.append(dict(ref=ref,name=b['name'],**loc(xy),long_axis_deg=tofloat(bearing(b['u']),1),
                width_m=tofloat(b['width'],1),depth_m=tofloat(b['depth'],1),height_m=tofloat(b['h'],1),
                height_source=b['source'],shore_m=tofloat(b['shore'],1),model=int(h[0]<=28 and h[1]>=43),link=link(ref)))
        write('City',rows)
        kept=[r for r in rows if r['model']]
        self.info['city']={'candidate':len(rows),'modelled':len(kept),
            'by_source':{kind:sum(e['height_source']==kind for e in kept) for kind in ('design','OSM levels','OSM height','document')}}
    def build(self):
        self.binary();self.references();self.viewpoints();self.routes()
        self.line_of_sight();self.photo();self.coast();self.regions();self.urban()
        shutil.copyfile(HERE/'NOTICE.md',OUT/'NOTICE.md')
        (OUT/'metrics.json').write_text(json.dumps(self.info,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
        print('Evidence',self.info['anchors'],'points',self.info['regions'],'regions',self.info['viewpoints'],'views')
def link(k):return 'https://www.openstreetmap.org/'+{'n':'node','w':'way','r':'relation'}[k[0]]+'/'+k[1:]
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('probe',type=Path)
    parser.add_argument('tmp',type=Path)
    args=parser.parse_args()
    Inspector(args.probe,args.tmp).build()
