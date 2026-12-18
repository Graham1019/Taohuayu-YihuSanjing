"""Dataset inspection, local frame and frozen control points. See NOTICE.md."""
from pathlib import Path
import gzip, json, csv, math, numpy as np, shapely as sh
from shapely.geometry import LineString,Polygon,Point,shape,box
from shapely.ops import unary_union
HERE=Path(__file__).resolve().parent
REF=np.array([120.145,30.245])
SCALE=np.array([96250.,-110850.])
def project(p):return (np.asarray(p)-REF)*SCALE
def unproject(p):return np.asarray(p)/SCALE+REF
def pt(g):return np.array(g.centroid.coords[0])
def unit(p):return p/np.linalg.norm(p)
def perpendicular(u):return np.array([-u[1],u[0]])
def frame(c,u,p):return np.asarray(p)@np.array([u,perpendicular(u)])+c
def rect(c,u,dl,dw):
    return Polygon(frame(c,u,[[-dl,-dw],[dl,-dw],[dl,dw],[-dl,dw]]))
with gzip.open(HERE/'survey.geojson.gz','rb') as stream:
    survey=json.load(stream)
G={f['id']:sh.transform(shape(f['geometry']),project) for f in survey['features']}
T={f['id']:f['properties'] for f in survey['features']}
def way(i):return G['w'+str(i)]
def axis(i):
    p=np.array(way(i).coords)
    d=p[-1]-p[0]
    return unit(d*np.sign(-d[1]))
def midpoint(i):return np.array(way(i).interpolate(.5,normalized=True).coords[0])
# Length of the two Bai causeway crossings includes the sloped masonry wings.
# Their clear apertures are separate parameters; see atlas/sources.md.
BRIDGES=[
 (30072147,'yingbo','映波桥',17,7,7.4),
 (30072144,'suolan','锁澜桥',16.9,6.4,6.2),
 (30072139,'wangshan','望山桥',16.9,7,4.7),
 (30072130,'yadi','压堤桥',16.9,4,6.3),
 (30075392,'dongpu','东浦桥',16.8,4.3,5.9),
 (30072125,'kuahong','跨虹桥',21.1,4.3,8.1),
 (28538285,'jindai','锦带桥',120,8.6,5.9),
 (28538289,'duan','断桥',120,8.6,6.1),
 (28538250,'xiling','西泠桥',47,8.5,7.4)]
SU=[30072148,30072147,30072145,30072144,30072138,30072139,30072131,30072130,
    30075393,30075392,30072127,30072125,975869980,4335991]
BAI=[29416781,28538285,28538286,28538289,28538290]
def merge(route):return sh.line_merge(sh.MultiLineString([way(i) for i in route]))
def geoanchors(*,terrain=False):
    a={}
    def add(key,label,group,ref,uncertainty,photo,note='',p=None):
        g=G[ref]
        xy=np.asarray(p) if p is not None else (pt(g) if g.geom_type!='LineString' else
                                                np.array(g.interpolate(.5,normalized=True).coords[0]))
        lng,lat=unproject(xy)
        a[key]=dict(id=key,name=label,type=group,ref=ref,sourceCRS='WGS84',longitude=f'{lng:.7f}',latitude=f'{lat:.7f}',
                    x_m=f'{xy[0]:.3f}',z_m=f'{xy[1]:.3f}',basis='lake=0',range_m=uncertainty,refs=photo,
                    note=note,observed='2026-12-18',version='WL1')
    for n,(w,key,label,l,b,c) in enumerate(BRIDGES):
        add(key,label,'bridge','w'+str(w),'6-18' if n<6 else '8-22',
            ('D04/P01/P09' if n<6 else ('D01/O04' if n==6 else ('D01/O04/P05' if n==7 else '_K1A1526'))),
            '道路桥段按里程取中点。桥洞净跨与整段长度分别处理')
    add('sudi','苏堤春晓御碑','marker','n4427429075','4-12','D04/P01','压堤桥南、西缘')
    add('quyuan','曲院风荷公园','region','w975710351','20-60','O02/D02','公园示意范围的面积重心')
    add('quyuan_marker','曲院风荷御碑亭','marker','w975869980','15-35','D02',
        '文保西偏22米，以苏堤接北岸一段的北端推定，不使用东浦桥旁信息牌',np.array(way(975869980).coords[0])+[-22,0])
    add('brewery','曲院','area','n4408977189','10-30','D02')
    add('jiuqu','岳湖九曲桥','bridge','w51714396','8-20','O02/D02','折桥中点。与南侧玉带桥同名标注，按走向区分')
    add('yudai','玉带桥','bridge','w590630494','6-16','_K1A1595/_K1A1603/Y07/Y08','金沙堤上三跨梁柱式石桥，中跨设桥亭')
    add('pinghu','平湖秋月临水平台','platform','w1470146570','5-15','O03/D10')
    add('pinghu_marker','平湖秋月御碑亭','marker','n13686504507','7-15','D10/P10',
        '对应御碑地物，细部在东北曲桥头调整。原点记录于 survey.geojson.gz')
    add('yuebo','月波亭','building','n13686504506','7-15','D10/T03')
    add('gushan','孤山','hill','n9035381272','30-60','O03/D10','岛山名点')
    add('duan_marker','断桥残雪碑亭方向','marker','n1468743794','10-25','O04/D01','东北桥头景目点位，碑亭近似')
    add('mucai','慕才亭','building','w1466919304','5-15','_K1A1526')
    add('baochu','保俶塔','tower','n5312284654','5-15','_K1A1526','塔位，不以宝石山山顶替代')
    add('baoshi','宝石山','peak','n5580634142','20-50','_K1A1526')
    add('ge','葛岭东峰','peak','n5580634141','20-50','_K1A1526')
    add('liulang','柳浪闻莺','region','r13132005','30-60','O05/P02','园区示意范围的面积重心')
    add('orioles','柳浪景目','viewpoint','n1468743758','15-40','O05/P02','园中景名点，非亭榭中心')
    add('liulang_marker','柳浪闻莺御碑亭','marker','w979207060','8-22','O05/P02','以钱王祠北池东北约60米、n4427428629信息牌交叉定位',[757.,-91.])
    add('huagang','花港观鱼','region','w975340430','20-60','O06/D05','公园示意范围的面积重心')
    add('huagang_entry','花港观鱼东口','entry','n1881729397','15-40','O06/D05','苏堤侧')
    add('fishpond','红鱼池','water','r2134798','8-20','O06/D05','环池多边形内部代表点，非鱼群生成点',
        np.asarray(G['r2134798'].representative_point().coords[0]))
    add('leifeng','雷峰塔','tower','w229726934','5-15','O07/T07/D03','八边形台基面积重心')
    add('xizhao','夕照山','peak','n5580634151','20-50','D03','塔西山峰')
    add('shuangtou','双投桥','bridge','w1465334694','8-18','D03/O07','长桥方向')
    add('xiying','夕影亭','building','n4427428615','8-18','O07')
    add('north','北高峰','peak','n2763362675','15-40','O08/T08','高程见剖面核验')
    add('south','南高峰','peak','n5162287122','15-40','O08/T08','高程见剖面核验')
    add('hongchun','双峰插云洪春桥碑亭','marker','n1468743763','20-50','O08/T08','景名点近似，非双峰位置')
    add('dingjia','丁家山','peak','n9025915392','15-40','D04/O08')
    add('tianzhu','天竺山','peak','n5580634127','15-40','T08','用于核对山脊')
    add('jingci','净慈寺','region','w445291616','15-40','D09/P03','寺院范围的面积重心')
    add('bell','南屏晚钟钟楼','building','w676314612','6-15','D09/P03/P04','寺院内独立建筑轮廓')
    add('nanping','南屏山','peak','n13805834563','15-40','D09')
    add('xiaoying','小瀛洲','island','w4335999','6-20','O10/P06','外轮廓面积重心，岛内仍有水')
    add('santan','三潭印月景区','region','w975360503','15-40','P06/P07','含外湖三石塔水面')
    add('east','东石塔','tower','w975360500','4-12','D08/P07','独立圆形轮廓')
    add('west','西石塔','tower','w975360501','4-12','D06/P07','独立圆形轮廓')
    add('third','南石塔','tower','w975360502','4-12','D07/P07','独立圆形轮廓')
    add('woxin','我心相印亭','building','n13207718884','6-15','P06/P07')
    add('kaiwang','开网亭','building','n13207819113','6-15','P06')
    add('wan','卍字亭','building','n13207838449','6-15','P06')
    add('nanshu','南舒亭','building','n13207839840','6-15','P06')
    add('pier','小瀛洲码头','pier','n13207828924','6-15','P06','原有码头，与新增行舟起点分开')
    add('huxin','湖心亭岛','island','w4337963','6-20','D04')
    add('huxinting','湖心亭','building','n9035381271','6-20','D04')
    add('ruan','阮公墩','island','w4337964','6-20','D04')
    # Surveyed later to place or identify buildings. They are independent
    # of the original grade controls, so a new sight line cannot remesh the
    # ground, alter an established walk or move the root of an existing tree.
    if terrain:return a
    add('chang','常宅主楼','building','w975869994','6-15','_K1A1601/_K1A1604/Y01','未署名轮廓的面积重心。结合跨虹桥相对位置与成对照片推定，模型以四角均值为基点')
    add('chang_wing','常宅北翼','building','w975869993','8-20','_K1A1601/Y01','与南侧白楼相接，室内分隔与修缮细节未测绘')
    add('yue_walk','岳湖西栈道','pier','w975869928','4-12','_K1A1604/Y02/Y03','以五个折点的水上栈道中程定位。水下升降台另作估计')
    add('yuhuang','玉皇山','peak','n4943773762','15-40','_K1A1595/Y04','与福星观范围分列。地图标高和模型相对湖面的地表高度采用不同基准')
    add('jiuyao','九曜山','peak','n5027557773','15-40','_K1A1595/Y05','山峰节点在阁南约 150 米')
    add('fuxing','福星观','region','w1417737301','10-25','_K1A1595/Y04','宫观用地面积重心。三进院落、屋顶与石阶采用照片推定尺度')
    add('jiuyao_tea','九曜阁','building','w743663859','5-15','_K1A1595/Y05','依据二层茶楼轮廓，观景平台向湖面展开')
    add('jiuyao_rest','九曜山观景亭','building','w743663850','5-15','Y05','无名亭，置于阁东南侧的独立轮廓内。六角屋面及座凳据照片与功能补足')
    return a
A=geoanchors()
def pos(key):return np.array([float(A[key][k]) for k in ('x_m','z_m')])
def write_anchors():
    def fmt(v):return '{'+','.join(f'{x:.7f}f' for x in v)+'}'
    with open(HERE/'Anchors.inl','w',encoding='utf8') as f:
        f.write('// Generated by survey.py. OSM contributors, ODbL 1.0. See NOTICE.md.\n')
        f.write('const std::array<Span,8> spans={{\n')
        for i,k,_,l,b,c in BRIDGES[:8]:
            f.write('    {'+f'{fmt(midpoint(i))}, {fmt(axis(i))}, {l:.2f}f, {b:.2f}f, {c:.2f}f, 1.06f'+'}, // '+k+'\n')
        f.write('}};\nstatic const struct { const char* id; glm::vec2 point; } locations[]={\n')
        for k,v in A.items():
            f.write('    {"'+k+'", '+fmt(pos(k))+'},\n')
        f.write('};\n')
    with open(HERE/'anchors.csv','w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,lineterminator='\n',fieldnames=list(next(iter(A.values())).keys()))
        w.writeheader();w.writerows(A.values())
if __name__=='__main__':write_anchors()
