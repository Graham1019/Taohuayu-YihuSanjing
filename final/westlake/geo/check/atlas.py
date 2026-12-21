"""North-up diagrams rendered from exact runtime terrain samples and mapped vectors."""
from pathlib import Path
import argparse, subprocess, sys, math, os, functools
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from survey import *
from PIL import Image, ImageFont, ImageDraw
from scipy.ndimage import gaussian_filter

OUT=HERE/'atlas'
OUT.mkdir(exist_ok=True)
BG='#f8f4e7';INK='#173f3a';SOFT='#485f56';TERRA='#a5412c';AGE='#8c6750'
GOLD='#a47736';DARK='#103d42';LAKE='#286d71';FOAM='#f8f8eb';SHIP='#952d25'
SEA='#47918e';FOREST='#4a6a53'
SIZE=(3280,2320)
S=2
# x,z upper left, ground metres per pixel, width, height, page X,Y.
PLANS={'lake':(-3000,-2260,2.2,2080,1960,64,186),
       'peaks':(-5850,-2680,7.25,1020,784,2196,257),
       'boat':(-960,178,.75,1020,740,2196,1258)}
PLAN_FONTS=[
 ('/System/Library/Fonts/Supplemental/Songti.ttc',0),
 ('/System/Library/Fonts/Supplemental/Songti.ttc',1),
 ('/System/Library/Fonts/Hiragino Sans GB.ttc',0),
 ('/System/Library/Fonts/Hiragino Sans GB.ttc',2),
 ('/System/Library/Fonts/Supplemental/Georgia.ttf',0),
 ('/System/Library/Fonts/Supplemental/Georgia Bold.ttf',0)]
@functools.lru_cache(None)
def font(style,size):
    path,index=PLAN_FONTS[style]
    if not Path(path).exists():
        path=os.environ.get('ATLAS_CJK','')
        if not path:raise FileNotFoundError('Set ATLAS_CJK to a locally available Chinese TrueType font')
        index=0
    return ImageFont.truetype(path,size*S,index=index)
def pair(p):return tuple(int(round(float(x)*S)) for x in p)
def px(d):return max(1,int(round(d*S)))
class Page:
    def __init__(self,width,height,bg):
        self.img=Image.new('RGB',(width*S,height*S),bg);self.p=ImageDraw.Draw(self.img)
        self.w=width;self.h=height
    def text(self,xy,s,size=27,style=2,color=INK,anchor='mm',stroke=0,halo=BG):
        self.p.text(pair(xy),s,font=font(style,size),fill=color,anchor=anchor,
                    stroke_width=round(stroke*S),stroke_fill=halo)
    def line(self,points,fill,width=1):self.p.line([pair(pt) for pt in points],fill=fill,width=px(width),joint='curve')
    def poly(self,points,fill):self.p.polygon([pair(pt) for pt in points],fill=fill)
    def box(self,p0,p1,fill,outline=None,width=1,r=0):
        self.p.rounded_rectangle([pair(p0),pair(p1)],radius=r*S,fill=fill,outline=outline,width=px(width))
    def dot(self,xy,r,fill,outline=None,width=1):
        x,y=xy;self.p.ellipse([pair((x-r,y-r)),pair((x+r,y+r))],fill=fill,outline=outline,width=px(width))
    def inset(self,src,x,y):self.img.paste(src.img,pair((x,y)))
    def save(self,path):self.img.resize((self.w,self.h),Image.Resampling.LANCZOS).save(path,optimize=True)
    def dash(self,a,b,fill,width=1,dash=8,period=14):
        d=np.subtract(b,a);l=np.linalg.norm(d)
        if l<.1:return
        for t in np.arange(0,l,period):
            self.line([a+d*t/l,a+d*min(t+dash,l)/l],fill,width)
def ground_colors(elev,step):
    h=np.maximum(0.,elev)
    smooth=gaussian_filter(h,1.65)
    shade=gaussian_filter(h,3.5)
    gz,gx=np.gradient(smooth,step)
    bigz,bigx=np.gradient(shade,step)
    light=(gx+gz)*.64+(bigx+bigz)*.48
    value=.952+.285*np.tanh(light*2.9)+.055*np.tanh(.32*(h-shade))
    # A light sectional wash on the ridges, gently fading into the plane.
    grad=np.hypot(gx,gz)
    dist=np.abs(((smooth+12.5)%25)-12.5)/np.maximum(.05,grad*step)
    value-=.077*np.clip(1-dist,0,1)*np.clip((h-10)*.1,0,1)
    levels=[0.,3.,12.,28.,64.,128.,232.,325.,425.]
    cols=np.array([[234,224,188],[238,229,196],[225,225,192],[207,219,184],
                   [167,196,160],[136,174,143],[101,149,130],[75,125,112],[60,105,95]])
    bath=[0,.45,1.1,2.18,3.0]
    tones=np.array([[236,239,220],[202,232,216],[162,218,209],[134,199,197],[126,193,194]])
    result=np.empty((*h.shape,3),np.uint8)
    for channel in range(3):
        land=np.interp(smooth,levels,cols[:,channel])*value
        lake=np.interp(-elev,bath,tones[:,channel])
        result[:,:,channel]=np.clip(np.where(elev<-.002,lake,land),0,255)
    return Image.fromarray(result)
class Map(Page):
    def __init__(self,root,id):
        self.id=id
        self.left,self.top,self.step,w,h,*_=PLANS[id]
        super().__init__(w,h,BG)
        elev=np.fromfile(root/(id+'.f32'),dtype='<f4').reshape(h,w)
        self.img.paste(ground_colors(elev,self.step).resize((w*S,h*S),Image.Resampling.BICUBIC))
        self.bounds=box(self.left,self.top,self.left+w*self.step,self.top+h*self.step)
    def xy(self,xz):
        return (np.asarray(xz)-[self.left,self.top])/self.step
    def label(self,x,z,text,size=24,color=INK,style=3,halo=BG,stroke=3,anchor='mm'):
        self.text(self.xy((x,z)),text,size,style,color,anchor,stroke,halo)
    def path(self,ls,color,width):
        if not self.bounds.intersects(ls):return
        for part in sh.get_parts(ls.intersection(self.bounds)):
            if part.geom_type not in ('LineString','LinearRing'):continue
            self.line(self.xy(sh.get_coordinates(part)),color,width)
    def base(self,water):
        simplify=.36*self.step
        self.path(water.boundary.simplify(simplify),'#538b7d',1.2 if self.id=='lake' else .85)
        if self.id!='peaks':
            for k,region in G.items():
                if T[k]['role']!='path' or not self.bounds.intersects(region):continue
                if T[k]['kind'] not in ('footway','path','pedestrian','cycleway','secondary','tertiary','primary'):continue
                if not T[k]['bridge']:
                    if self.id=='lake':
                        if not region.intersects(box(-2600,-1960,1240,1820)): continue
                        self.path(region.simplify(1.7),'#c5b595',.88)
                    else:self.path(region,'#efe6ce',2.2)
                elif self.id=='boat':
                    self.path(region,'#836749',3.3)
                    self.path(region,'#ecce90',1.5)
        for route in (SU,BAI):
            g=merge(route)
            width={'boat':7,'lake':4.6,'peaks':1.8}[self.id]
            self.path(g,FOAM,width+2.4);self.path(g,'#a46537',width)
    def compass(self,x=50,y=50):
        self.text((x,y-15),'N',27,5,DARK,'mm',2,BG)
        self.poly([(x,y),(x-14,y+56),(x,y+44),(x+14,y+56)],DARK)
        self.poly([(x,y+6),(x,y+42),(x+11,y+52)],BG)
    def scale(self,x,y,length):
        k=length/self.step
        self.box((x-17,y-29),(x+k+71,y+21),BG,None,r=7)
        self.line([(x,y-6),(x+k,y-6)],INK,3)
        for j in (0,.5,1):
            self.line([(x+k*j,y-13),(x+k*j,y+1)],INK,2)
        self.text((x,y+11),'0',16,5,INK)
        self.text((x+k,y+10),f'{length} m',17,5,INK)
    def leader(self,p,q,txt,size=26,color=INK,side='lm'):
        a,b=self.xy(p),self.xy(q)
        self.line([a,b],FOAM,3);self.line([a,b],SOFT,1.35)
        self.dot(a,5,color,FOAM,1.9)
        self.text(b,txt,size,1,color,side,3,FOAM)
    def spot(self,key,k,txt,label):
        a,b=self.xy(pos(key)),self.xy(label)
        end=(b[0]+109,b[1])
        self.line([a,b],BG,5);self.line([a,b],TERRA,1.7)
        self.dot(a,7.5,TERRA,BG,2.7)
        self.box((b[0]-23,b[1]-22),(b[0]+23,b[1]+22),TERRA,BG,1.9,r=5)
        self.text((b[0],b[1]-1),f'{k:02d}',23,5,FOAM)
        self.text((b[0]+32,b[1]),txt,36,0,INK,'lm',4,BG)
    def bridge(self,key,txt,dx,dz):
        p=self.xy(pos(key));q=p+[dx,dz]
        self.line([p,q],INK,1.6)
        self.box(p-5,p+5,'#2c5c52',BG,1.6,r=1)
        self.text(q,txt,23,3,INK,'lm' if dx>0 else 'rm',3.1,FOAM)
    def boat(self,route):
        pts=self.xy(route[::6]);w=5 if self.id=='boat' else 3.4
        self.line(pts,FOAM,w+3.5);self.line(pts,SHIP,w)
        if self.id=='boat':
            for i in (800,2170,3650,5940,8440):
                x=self.xy(route[i]);u=unit(route[i+20]-route[i-20]);v=perpendicular(u)
                self.poly([x+u*11,x-10*u+v*7.4,x-6*u,x-10*u-v*7.4],SHIP)
        for p in (route[0],route[-1]):self.dot(self.xy(p),w*1.72,SHIP,FOAM,2.2)
    def border(self):self.box((0,0),(self.w-.5,self.h-.5),None,'#837956',1.6)
def overview(page,water,route):
    m=page;m.base(water)
    for k in ('w975710351','w975340430','r13132005','w445291616'):
        m.path(G[k].boundary,'#8d896c',1.4)
    m.boat(route)
    for key,title,dx,dz in [
        ('yingbo','映波桥',30,-1),('suolan','锁澜桥',29,2),('wangshan','望山桥',31,-10),
        ('yadi','压堤桥',29,-14),('dongpu','东浦桥',30,8),('kuahong','跨虹桥',27,29),
        ('jindai','锦带桥',33,7),('duan','断桥',28,22),('xiling','西泠桥',-30,-37),
        ('yudai','玉带桥',-31,29),('shuangtou','双投桥',26,30)]:
        m.bridge(key,title,dx,dz)
    for key,k,txt,loc in [
        ('sudi',1,'苏堤春晓',(-1750,-149)),
        ('quyuan_marker',2,'曲院风荷',(-2120,-1200)),
        ('pinghu',3,'平湖秋月',(-130,-903)),
        ('duan',4,'断桥残雪',(483,-1950)),
        ('orioles',5,'柳浪闻莺',(878,155)),
        ('fishpond',6,'花港观鱼',(-1668,1460)),
        ('leifeng',7,'雷峰夕照',(214,1317)),
        ('hongchun',8,'双峰插云',(-2440,-710)),
        ('bell',9,'南屏晚钟',(219,1636)),
        ('xiaoying',10,'三潭印月',(-106,415))]:m.spot(key,k,txt,loc)
    for loc,txt in [((309,-536),'外 西 湖'),((-405,-1440),'北里湖'),((-1160,871),'西里湖'),((-1451,-767),'岳湖'),((-730,1430),'小南湖')]:
        m.label(*loc,txt,35 if txt=='外 西 湖' else 27,LAKE,1,'#e4f3ea',2.8)
    for x,z,txt in [(-747,-1012,'孤 山'),(-798,-527,'阮公墩'),(-486,-520,'湖心亭'),(-416,194,'小瀛洲'),
        (-1514,373,'丁家山'),(-141,1131,'夕照山'),(-40,1834,'南屏山'),(-823,-1848,'葛 岭'),(-480,-1920,'宝石山')]:
        m.label(x,z,txt,25,FOREST,3)
    m.leader(pos('baochu'),(-25,-2131),'保俶塔',24)
    m.leader(pos('hongchun'),(-2790,-405),'洪春桥题景处',23,SOFT)
    m.leader(pos('liulang_marker'),(875,-137),'闻莺碑亭',23,SOFT)
    m.leader(pos('huagang_entry'),(-588,1111),'花港东口',22,SOFT)
    m.leader(pos('jingci'),(-467,1670),'净慈寺',23,SOFT)
    m.label(-1150,110,'苏堤',28,'#704227',1)
    m.label(87,-1473,'白堤',28,'#704227',1)
    m.label(-491,788,'行舟',22,SHIP,3,FOAM)
    center=m.xy([0,0]);m.line([center-[12,0],center+[12,0]],DARK,1.6);m.line([center-[0,12],center+[0,12]],DARK,1.6)
    m.dot(center,3,DARK);m.label(48,-6,'原点',19,DARK,2,'#dcefe6',2,'lm')
    m.compass(74,75);m.scale(52,m.h-52,500)
    m.border()
def western(m,water,view):
    m.base(water)
    station=view[[0,2]]
    ends=np.stack([pos('north'),pos('south')])
    for k,p in enumerate(ends):
        a,b=m.xy(station),m.xy(p)
        m.dash(a,b,FOAM,4,13,18);m.dash(a,b,TERRA,2,13,18)
    m.dot(m.xy(station),8,TERRA,FOAM,3)
    m.text(m.xy(station)+[18,-26],'远眺机位',23,3,SHIP,'lm',3,FOAM)
    for k,p in enumerate(ends):
        x,z=m.xy(p)
        m.poly([(x-13,z+10),(x,z-14),(x+13,z+10)],FOAM)
        m.poly([(x-9,z+8),(x,z-10),(x+9,z+8)],DARK)
        m.text((x,z-37),['北高峰','南高峰'][k],29,0,INK,'mm',3,FOAM)
    m.leader(pos('hongchun'),(-2775,-1040),'洪春桥',23,INK,'rm')
    m.leader(pos('huxinting'),(0,-1072),'湖心亭',23)
    m.label(-4096,1212,'西 湖 群 山',28,INK,1)
    m.label(-1000,1586,'南屏山',23)
    m.label(-2900,572,'丁家山',21,SOFT,3,BG,2.6)
    m.dot(m.xy(pos('dingjia')),4,INK,FOAM,1)
    m.line([m.xy([-2690,483]),m.xy(pos('dingjia'))],SOFT,1)
    m.compass(52,60);m.scale(37,m.h-49,1000)
    m.border()
def ferry(m,water,route):
    m.base(water)
    order=['west','third','east','west']
    pts=[m.xy(pos(k)) for k in order]
    for a,b in zip(pts,pts[1:]):m.dash(a,b,LAKE,2,7,12)
    m.boat(route)
    for k,q,n,a in [('west',(-603,552),'西塔','rm'),('east',(-407,606),'东塔','lm'),('third',(-465,691),'南塔','lm')]:
        m.leader(pos(k),q,n,24,DARK,a)
    m.leader(route[0],(-550,507),'岛侧栈桥',24,SHIP,'rm')
    m.leader(route[-1],(-828,680),'堤侧栈桥',24,SHIP)
    m.leader(pos('pier'),(-251,394),'码头',22,SOFT)
    m.leader(pos('woxin'),(-384,561),'我心相印亭',21,SOFT)
    m.label(-428,228,'小 瀛 洲',28,DARK,0)
    m.label(-437,377,'内  湖',25,LAKE,1,FOAM)
    m.label(-758,454,'外 西 湖',25,LAKE,1,FOAM)
    m.label(-880,571,'苏 堤',22,'#704227',3)
    m.compass(46,55);m.scale(128,68,100)
    m.border()
def board(root):
    from bake import engineered_water
    water=engineered_water()
    route=np.loadtxt(root/'cruise.tsv')[:,1:3]
    views={row[0]:row[1:].astype(float) for row in np.loadtxt(root/'views.tsv',dtype=str)}
    page=Page(*SIZE,BG)
    def heading(y,num,title,tag):
        page.text((2196,y),num,27,5,TERRA,'lm')
        page.text((2287,y),title,39,0,INK,'lm')
        page.text((3216,y),tag,23,2,SOFT,'rm')
        page.line([(2196,y+36),(3216,y+36)],'#b3a281',1)
    page.box((64,44),(76,139),TERRA)
    page.text((106,90),'西湖十景图',82,0,INK,'lm')
    page.text((571,77),'桃花源  ·  壶中西湖',36,1,TERRA,'lm')
    page.text((573,126),'HANGZHOU     /     WEST LAKE     ·     TERRAIN STUDY',21,5,SOFT,'lm')
    page.text((2144,78),'北向俯视   /   两堤三岛与游览水路',31,1,INK,'rm')
    page.text((2144,126),'WGS84   ·   120.145° E    30.245° N   ·    X 向东    Z 向南    湖面 Y = 0 m',23,2,SOFT,'rm')
    heading(209,'01','双峰借景','观景机位与碑亭分开标注')
    heading(1200,'02','环塔行舟','小瀛洲西南岸  →  苏堤东侧')
    for name,draw in [('lake',lambda m:overview(m,water,route)),('peaks',lambda m:western(m,water,views['shuangfeng'])),('boat',lambda m:ferry(m,water,route))]:
        m=Map(root,name);draw(m);page.inset(m,*PLANS[name][-2:]);del m
    page.text((2196,1082),'北高峰  +305.5 m     南高峰  +249.5 m',28,3,DARK,'lm')
    page.text((2196,1124),'标高以湖面为零。虚线指向两座山顶，近岸洪春桥标示题景处。',23,2,SOFT,'lm')
    page.text((2196,2045),'航程  %.1f m      三塔分别定位'%np.loadtxt(root/'cruise.tsv')[-1,0],28,3,DARK,'lm')
    page.text((2196,2089),'红线沿实机航线绘制。栈桥为本作游览设施，原有码头另标。',23,2,SOFT,'lm')
    page.text((2196,2131),'三塔的虚线连接仅用于核对方位与间距。',23,2,SOFT,'lm')
    page.text((3216,63),'湖山地理档案  /  01',27,3,TERRA,'rm')
    page.text((3216,113),'杭州    ·    2026.12',24,2,SOFT,'rm')
    page.line([(64,2184),(3216,2184)],'#a69575',1.6)
    for x,color,tx in [(64,TERRA,'十景代表点'),(366,'#a46537','主要步行线'),(678,SHIP,'游船轨迹'),(966,'#2c5c52','重点桥梁')]:
        if x in (64,966):page.box((x,2225),(x+18,2243),color,r=3)
        else:page.line([(x,2234),(x+41,2234)],color,5)
        page.text((x+56,2233),tx,25,3,INK,'lm')
    page.text((64,2284),'底图取自三维地形网格。编号对应十景，详见点位与机位表。近景地表有人工整坡，供美术与方位核验。',22,2,SOFT,'lm')
    page.text((3216,2231),'© OpenStreetMap contributors   ·   ODbL 1.0     /     Copernicus WorldDEM-30',22,4,SOFT,'rm')
    page.text((3216,2280),'临水平台及桥面由建筑模型承载。水下色阶为视觉近似，不能用作行船或测量依据。',22,2,SOFT,'rm')
    page.save(OUT/'WestLake.png')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('probe',type=Path)
    parser.add_argument('tmp',type=Path)
    args=parser.parse_args()
    requests=''.join(name+' '+' '.join(map(str,values[:5]))+'\n' for name,values in PLANS.items())
    subprocess.run([args.probe.resolve(),HERE.parents[1]/'assets',args.tmp,'raster'],input=requests.encode(),check=True)
    board(args.tmp)
