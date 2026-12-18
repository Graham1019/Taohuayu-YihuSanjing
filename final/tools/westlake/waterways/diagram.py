"""North-up plan generated from scene vectors and measured data."""
from validate import *
from PIL import Image,ImageFont,ImageDraw
from functools import lru_cache

os.chdir(BASE)
SIZE=(1720,1440)
S=2
PAPER='#f8f4e9'
INK='#173c3b'
MUTED='#4a6964'
TEAL='#006e73'
BROWN='#84442a'
GOLD='#b36e22'
RUST='#ad3927'
BLUE='#285778'
WATER='#cde1db'
LAND='#ede4c9'
PLAN=(48,132,1060,1312)
SCALE=.365
ORIGIN=(-1530,-1860)
SHIFT=np.array([PLAN[0],PLAN[1]])-SCALE*np.array(ORIGIN)
PAL=[RUST,BLUE,'#896017','#405c34','#793d68','#cb6740']
LABEL=['平湖秋月东南','长桥以北','双峰船阵外侧','外西湖东部','三潭西南','三潭东南']
LOCATION=['距茶席 184 米，向画面左侧掠去','距雷峰夕照机位 408 米，位于桥拱左侧',
          '在近景船阵左上方横穿远处的开阔湖面','远离东岸亭榭，留给自由眺望偶遇',
          '与可控船航线净距至少 72 米','从西石塔看过去，篷船缓缓驶过东石塔后方']
IMG=Image.new('RGB',(SIZE[0]*S,SIZE[1]*S),PAPER)
D=ImageDraw.Draw(IMG)
def px(p):return tuple(round(x*S) for x in p)
def world(p):return tuple(np.asarray(p)*SCALE+SHIFT)
def line(seq,color,width=1):D.line([px(p) for p in seq],color,max(1,round(width*S)),joint='curve')
def poly(seq,color):D.polygon([px(p) for p in seq],fill=color)
def dot(p,r,color,edge=None):
 x,y=p
 D.ellipse([px((x-r,y-r)),px((x+r,y+r))],fill=color,outline=edge,width=2*S)
@lru_cache(None)
def font(sz,style):
 path,index=[('/System/Library/Fonts/Hiragino Sans GB.ttc',0),('/System/Library/Fonts/Hiragino Sans GB.ttc',2),('/System/Library/Fonts/Supplemental/Georgia.ttf',0),('/System/Library/Fonts/Supplemental/Georgia Bold.ttf',0),('/System/Library/Fonts/Supplemental/Songti.ttc',1)][style]
 if not Path(path).exists():path,index=os.environ['ATLAS_CJK'],0
 return ImageFont.truetype(path,S*sz,index=index)
def label(x,y,t,sz=21,col=INK,style=0,align='lm',bg=None):
 D.text(px((x,y)),t,font=font(sz,style),anchor=align,fill=col,stroke_width=2*S if bg else 0,stroke_fill=bg)
def dashed(a,b,col):
 a,b=np.asarray(a),np.asarray(b)
 n=np.linalg.norm(b-a)
 for i in np.arange(0,n,10):
  line([a+(b-a)*i/n,a+(b-a)*min(n,i+6)/n],col,1.65)
def polygon(g,c,stroke):
 xy=[world(p) for p in g.coords]
 poly(xy,c)
 line(xy,stroke,.88)
def pointer(p,v,color):
 n=np.array([v[1],-v[0]])
 poly([p+v*13,p+5*n-4*v,p-5*n-4*v],color)
 dot(p,3.1,PAPER)
def measures():
 return list(csv.DictReader(open('Clearances.csv',encoding='utf-8-sig')))
def title():
 label(48,58,'西 湖  ·  湖 上 舟 影',40,INK,4)
 label(50,101,'六条艺术化环线与可控船航道',20,MUTED)
 label(1668,53,'WEST LAKE      06 / BOAT STUDY',19,TEAL,3,'rm')
 label(1668,94,'局部坐标以米计   ·   北向上   ·   水面高程 0 米',20,MUTED,0,'rm')
def plan():
 bounds=(np.array(PLAN).reshape(2,2)-SHIFT)/SCALE
 clip=sh.box(*bounds.ravel())
 poly([(PLAN[0],PLAN[1]),(PLAN[2],PLAN[1]),(PLAN[2],PLAN[3]),(PLAN[0],PLAN[3])],LAND)
 water=engineered_water().intersection(clip)
 for g in sorted(sh.get_parts(water),key=lambda g:g.area,reverse=True):
  if g.geom_type!='Polygon' or g.area<4:continue
  polygon(g.exterior,WATER,'#749691')
  for h in g.interiors:polygon(h,LAND,'#749691')
 D.rectangle([px(PLAN[:2]),px(PLAN[2:])],outline=MUTED,width=S)
 v={v[0]:v[1:].astype(float) for v in np.loadtxt('liveviews.tsv',dtype=str)}
 for k in ('tea','leifeng','shuangfeng','boat'):
  station=world(v[k][[0,2]])
  idx={'tea':0,'leifeng':1,'shuangfeng':2,'boat':4}[k]
  p=orbit(routes[idx])[0][0]
  dashed(station,world(p),PAL[idx])
  dot(station,5,INK,PAPER)
 cruise=np.loadtxt('livecruise.tsv')[:,1:3]
 route=[world(p) for p in cruise[::10]]
 line(route,PAPER,6)
 line(route,TEAL,3.5)
 for p in (route[0],route[-1]):dot(p,4.2,TEAL,PAPER)
 for id in ('west','east','third'):dot(world(pos(id)),4.5,BROWN,PAPER)
 for d,c,(a,b),i in zip(routes,PAL,[(0,-59),(0,48),(0,-58),(-96,-2),(0,57),(52,-24)],range(6)):
  p,t,_=orbit(d)
  path=[world(q) for q in p[::16]]
  path.append(path[0])
  line(path,PAPER,6)
  line(path,c,3)
  pointer(np.array(path[0]),t[0],c)
  x,y=world(d['center'])
  dot((x+a,y+b),15,c,PAPER)
  label(x+a,y+b+1,str(i+1),16,PAPER,3,'mm')
 for k,t,dx,dz,bg in [
  ('gushan','孤山',-3,-2,LAND),('xiling','西泠桥',-34,-19,LAND),('duan','断桥',55,12,LAND),
  ('pinghu','平湖秋月',-23,26,WATER),('kuahong','跨虹桥',-23,-26,LAND),
  ('ruan','阮公墩',0,-32,WATER),('huxin','湖心亭',7,-31,WATER),
  ('yadi','压堤桥',38,5,WATER),('xiaoying','小瀛洲',3,0,LAND),
  ('liulang','柳浪闻莺',4,8,LAND),('leifeng','雷峰塔',6,-21,LAND),
  ('west','三潭印月',76,56,WATER),('shuangtou','长桥',46,-11,LAND),
  ('wangshan','望山桥',-41,6,WATER)]:
  x,y=world(pos(k))
  label(x+dx,y+dz,t,17,INK,0,'mm',bg)
 for p,text in [((-750,545),'可控船'),((-465,-204),'双峰机位'),((-1278,-600),'苏 堤'),((-113,-1392),'白 堤'),((6,-337),'外  西  湖')]:
  x,y=world(p)
  label(x,y,text,18 if text!='外  西  湖' else 26,TEAL if text=='可控船' else MUTED,0,'mm',WATER)
 x,y=978,215
 dot((x,y),33,PAPER,MUTED)
 label(x,y-18,'N',14,INK,3,'mm')
 poly([(x,y-8),(x-10,y+19),(x,y+12)],INK)
 poly([(x,y-8),(x+10,y+19),(x,y+12)],MUTED)
 x,y=84,1279
 line([(x,y),(x+500*SCALE,y)],INK,3)
 for m in (0,250,500):
  q=x+m*SCALE
  line([(q,y-5),(q,y+4)],INK,2)
  label(q,y-19,str(m)+(' m' if m==500 else ''),15,INK,2,'mm',PAPER)
def side():
 label(1104,162,'初始位置与航行范围',28,INK,4)
 line([(1104,194),(1665,194)],MUTED,1)
 for i,row in enumerate(measures()):
  y=230+i*131
  dot((1121,y),16,PAL[i])
  label(1121,y+1,str(i+1),17,PAPER,3,'mm')
  label(1154,y,LABEL[i],22,INK,1)
  label(1657,y,f"{float(row['period_s']):.0f} s",20,MUTED,2,'rm')
  label(1104,y+33,LOCATION[i],19,MUTED)
  speed=f"{float(row['vmin']):.2f}"
  if row['vmax']!=row['vmin']:speed+=f"–{float(row['vmax']):.2f}"
  label(1104,y+68,f"船速 {speed} m/s    最小离岸距离 {float(row['shore_m']):.1f} m",19,INK)
  line([(1104,y+101),(1665,y+101)],'#bdcabf',1)
 label(1104,1032,'读图说明',26,INK,4)
 line([(1104,1079),(1154,1079)],TEAL,4)
 label(1176,1079,'小瀛洲至苏堤的可控航线',19,INK)
 dashed((1104,1124),(1154,1124),RUST)
 dot((1104,1124),5,INK,PAPER)
 pointer(np.array([1150.,1124.]),np.array([1.,0.]),RUST)
 label(1176,1124,'机位、初始视线和运动方向',19,INK)
 dot((1111,1168),5,BROWN,PAPER)
 label(1176,1168,'三座石塔的实际位置',19,INK)
 label(1104,1234,'六条环线间的船身最小净距 214.94 米',19,MUTED)
 label(1104,1277,'沿途水深保守估计不低于 1.91 米',19,MUTED)
def footer():
 line([(48,1340),(1668,1340)],'#b8c6b9',1)
 label(48,1371,'本图用于三维作品的动线核验。六条环线均为艺术创作，水下地形服务于场景表现，实际乘船请遵循现场指引。',18,MUTED)
 label(48,1408,'© OpenStreetMap contributors   ·   openstreetmap.org/copyright   ·   ODbL 1.0     /     WL1 terrain     /     LakeTraffic.inl',16,MUTED,2)
if __name__=='__main__':
 title();plan();side();footer()
 IMG.resize(SIZE,Image.Resampling.LANCZOS).save('TrafficPlan.png',optimize=True)
