"""Plot measured angular profiles. Both viewpoints use the production model."""
from atlas import *
from measure import Inspector,bearing,write
import json

W,H=2850,1890
RUST='#ad4839'
RULE='#b4bea5'
SIGN='#f9f3db'
WASH=['#315e5c','#54857a','#85ad9b','#b5cbb8']
def read(name):return list(csv.DictReader((OUT/(name+'.csv')).open(encoding='utf-8-sig')))
def primary(v):
    forward=unit(v[3:6]-v[:3])
    right=unit(np.cross(forward,[0,1,0]))
    return np.stack((right,np.cross(right,forward),forward))
def mountains(inspector,view,n,bands):
    v=inspector.views[view]
    # Trace rays every 8 m at the horizontal bearings in a rectilinear image.
    # The angular ordinate is the true angle to the horizontal, not exaggerated
    # terrain or an artistic drawing of the summits.
    yaw=bearing(v[[3,5]]-v[[0,2]])
    h=math.tan(math.radians(v[6]*.5))*16/9
    ang=np.arctan(np.linspace(-h,h,n))
    theta=np.radians(yaw)+ang
    rays=np.stack((np.sin(theta),-np.cos(theta)),axis=1)
    climbs=[];ranges=[]
    for start,stop in zip(bands,bands[1:]):
        d=np.linspace(start,stop,1+int(math.ceil((stop-start)/8.)))
        xy=v[[0,2]]+rays[:,None,:]*d[None,:,None]
        a=inspector.sample(xy)[:,0].reshape(n,-1)
        pitch=np.degrees(np.arctan2(np.maximum(a,0)-v[1],d[None,:]))
        idx=np.argmax(pitch,axis=1)
        climbs.append(pitch[np.arange(n),idx]);ranges.append(d[idx])
    top=np.max(climbs,axis=0)
    which=np.argmax(climbs,axis=0)
    distance=np.take_along_axis(np.stack(ranges),which[None,:],axis=0)[0]
    return ang,yaw+np.degrees(ang),climbs,top,distance,yaw
def divider(page,y):
    page.line([(77,y),(W-77,y)],RULE,2)
def text(page,x,y,s,sz=29,style=2,c=INK,a='lm'):
    page.text((x,y),s,sz,style,c,a)
def peakplot(page,inspector):
    v=inspector.views['shuangfeng']
    bands=[56,1500,2900,5300,8200]
    ang,az,climbs,top,distance,yaw=mountains(inspector,'shuangfeng',2350,bands)
    write('Horizon',[dict(x_16x9=round(float(i/(len(az)-1)),6),azimuth_deg=round(float(a),5),
        bare_angle_deg=round(float(t),5),range_m=round(float(d),2)) for i,(a,t,d) in enumerate(zip(az,top,distance))])
    x0,x1=168,W-109
    y0=831
    X=lambda a:x0+(x1-x0)*(.5+.5*np.tan(np.deg2rad(a-yaw))/np.tan(ang[-1]))
    Y=lambda a:y0-a*95
    text(page,78,208,'01',42,5,RUST);text(page,154,205,'湖上望双峰',41,1)
    text(page,442,208,'沿横向视场逐列取样，纵轴为地平线以上的仰角。',29,2,SOFT)
    text(page,W-84,208,f'机位高 {v[1]:.2f} m      方位 {yaw:.2f}°      横向视场 {az[-1]-az[0]:.2f}°',29,2,SOFT,'rm')
    for a in range(6):
        y=Y(a)
        page.dash((x0,y),(x1,y),'#c9cdb7',1.5,5,13)
        text(page,x0-35,y,f'{a}°',27,4,SOFT,'rm')
    for a in range(220,278,5):
        x=X(a);page.line([(x,Y(5)),(x,y0)],'#ddddc9',1)
    xs=X(az)
    for i in reversed(range(len(climbs))):
        pts=list(zip(xs,Y(np.maximum(-.08,climbs[i]))))
        page.poly([(x0,y0+10),*pts,(x1,y0+10)],WASH[i])
        page.line(pts,'#548572' if i>0 else DARK,1.55)
    page.line([(x0,y0+10),(x1,y0+10)],INK,2)
    for a in range(220,278,5):
        x=X(a);page.line([(x,y0+10),(x,y0+23)],SOFT,2);text(page,x,y0+53,f'{a}°',27,4,SOFT,'mm')
    for row in read('Sightlines'):
        if row['view']!='shuangfeng':continue
        k=row['target'];x=X(float(row['azimuth_deg']));y=Y(float(row['angle_deg']))
        n=1 if k=='south' else -1
        left='lm' if n==1 else 'rm'
        x3=x+n*146
        page.line([(x,y),(x,y-37),(x+n*61,321),(x3,321)],RUST,2)
        page.dot((x,y),9,RUST,SIGN,3)
        text(page,x3+n*18,292,A[k]['name']+'    '+row['height_y']+' m',35,1,INK,left)
        text(page,x3+n*18,336,
             '{:.3f} km  ·  {}°  ·  仰角 {:.2f}°'.format(float(row['range_m'])/1000,row['azimuth_deg'],float(row['angle_deg'])),
             26,2,SOFT,left)
    for i,t in enumerate(['56 m–1.5 km','1.5–2.9 km','2.9–5.3 km','5.3–8.2 km']):
        x=169+i*270
        page.box((x,932),(x+40,958),WASH[i])
        text(page,x+57,945,t,26,4,SOFT)
    text(page,x1,945,'仅绘地表。林冠、云雾、屋顶和北高峰天线会改变画面中的轮廓。',27,2,SOFT,'rm')
def photo(page,inspector):
    v=inspector.views['xiling']
    f=primary(v)
    px=460/(16/9*math.tan(math.radians(v[6]*.5)))
    eye=v[:3]
    def project(q):
        d=(np.asarray(q)-eye)@f.T
        return [460+px*d[0]/d[2],306.5-px*d[1]/d[2]]
    def at(k,h):
        x,z=pos(k);return project([x,h,z])
    text(page,78,1079,'02',42,5,RUST)
    text(page,154,1076,'桥孔与塔尖',41,1)
    text(page,442,1079,'从实拍 _K1A1526 反推机位',30,2,SOFT)
    text(page,W-84,1079,'参考图缩至 920 × 613 px    ·    模型机位 xiling    ·    保持横向视场 16.10°',29,2,SOFT,'rm')
    w,h=1160,552
    x0,y0=88,1152
    pane=Page(w,h,'#edf0e4')
    ang,az,climbs,top,distance,yaw=mountains(inspector,'xiling',1161,[42,550,1380,1900,3800])
    sub=lambda x,y:(x*w/920,(y-89)*w/920)
    for i in reversed(range(len(climbs))):
        p=np.radians(climbs[i]);p0=math.radians(float(v[6]))
        delta=np.radians(az-yaw)
        pitch=math.asin(f[2,1])
        d=np.cos(delta)*np.cos(p)*math.cos(pitch)+np.sin(p)*math.sin(pitch)
        side=np.sin(delta)*np.cos(p)
        up=np.sin(p)*math.cos(pitch)-np.cos(delta)*np.cos(p)*math.sin(pitch)
        pts=[sub(x,y) for x,y in zip(460+px*side/d,306.5-px*up/d)]
        pane.poly([(-8,h),*pts,(w+8,h)],WASH[i])
    qx,qy=sub(*at('xiling',0))
    pane.box((0,qy),(w,h),'#97c9c2')
    for i in range(16):
        z=qy+5+9*i
        pane.line([(0,z),(w,z)],'#a3d1c8',1)
    # Thin projections stand for architectural axes. They do not trace
    # or reprint the user's image or replace a comparison with a real frame.
    for k,h0,h1 in [('mucai',1,9.),('baochu',63.,108.3)]:
        a=sub(*at(k,h0));b=sub(*at(k,h1))
        pane.line([a,b],DARK,4.2)
        pane.line([(b[0]-11,b[1]),(b[0]+11,b[1])],DARK,2)
    def axis_road(t,y):
        x,z=pos('xiling')+t*axis(28538250)
        return sub(*project([x,y,z]))
    road=[axis_road(t,1.06+3*max(0,math.cos(.5*math.pi*t/35.))**2) for t in np.arange(-35,35.5,.5)]
    pane.line(road,DARK,5)
    opening=[axis_road(3.7*math.cos(t),3.1*math.sin(t)) for t in np.linspace(0,math.pi,45)]
    pane.line(opening,DARK,4)
    for i,(k,h0,label,delta) in enumerate([('mucai',5,'慕才亭',(65,-170)),('xiling',0,'西泠桥',(97,67)),('baochu',108.3,'保俶塔',(73,-48))]):
        a,b=sub(*at(k,h0));tx,ty=a+delta[0],b+delta[1]
        pane.line([(a,b),(tx-18,ty)],RUST,2)
        pane.dot((a,b),8,RUST,SIGN,3)
        pane.text((tx,ty),label,28,3,INK,'lm',3,SIGN)
    pane.text((w-22,h-22),'模型地形与建筑投影轴',24,2,INK,'rd')
    page.inset(pane,x0,y0)
    x=1337
    text(page,x,1181,'横向像素位置',36,1,INK)
    cols=[x,x+411,x+718,x+1004,x+1348]
    for i,s in enumerate(['控制对象','方位角','实拍目读','模型投影','水平偏差']):
        text(page,cols[i],1250,s,27,2,SOFT,'rm' if i else 'lm')
    for j,(k,label,h0,seen) in enumerate([('mucai','慕才亭中线',5,54),('xiling','西泠桥孔中心',0,327),
                                      ('baochu','保俶塔尖',108.3,415),('duan','断桥孔中心',0,None)]):
        y=1320+j*68
        page.line([(x,y-37),(cols[-1],y-37)],RULE)
        a=at(k,h0)[0]
        b=bearing(pos(k)-v[[0,2]])
        entries=[label,f'{b:.2f}°',f'≈ {seen}' if seen else '画外',f'{a:.1f}',f'{a-seen:+.1f} px' if seen else '画外']
        for i,col in enumerate(entries):
            style=2 if i==0 or col=='画外' else 4
            text(page,cols[i],y,col,30,style,INK if i!=4 else RUST,'rm' if i else 'lm')
    text(page,x,1629,'三点参与了构图校准，偏差只反映该机位的画面吻合度。',28,2,SOFT)
    text(page,x,1680,'断桥投影在右边界以外。结合西泠桥旁慕才亭，倾向识别为西泠桥。',28,2,SOFT)
    text(page,89,1753,'实拍未提供可靠机位坐标。投影以画面中心为主点，忽略镜头畸变、二次裁切与遮挡。',26,2,SOFT)
def draw(inspector):
    page=Page(W,H,BG)
    text(page,79,82,'壶中西湖',64,1,INK)
    text(page,414,91,'山脊与桥塔视线核验',40,1,INK)
    text(page,W-84,88,'WEST LAKE     /     ANGULAR PROFILES                           WL1     ·     02',28,4,SOFT,'rm')
    divider(page,146)
    peakplot(page,inspector)
    divider(page,1006)
    photo(page,inspector)
    divider(page,1798)
    text(page,87,1840,'地形取自 WestLake.bin    ·    © OpenStreetMap contributors  /  ODbL 1.0    ·    Copernicus WorldDEM-30，详见 NOTICE.md',25,2,SOFT)
    text(page,W-87,1841,'2026.12.18       杭州西湖',26,2,SOFT,'rm')
    page.save(OUT/'Sightlines.png')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('probe',type=Path);parser.add_argument('tmp',type=Path)
    args=parser.parse_args()
    draw(Inspector(args.probe,args.tmp))
