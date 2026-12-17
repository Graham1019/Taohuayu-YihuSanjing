"""Distant east-bank massing. Uses an ODbL building extract (NOTICE.md).
Way identities and plan bearings survive simplification. This is neither a
complete building inventory nor a legal height zoning map.
"""
import argparse, re
from xml.etree import ElementTree as ET
from shapely.geometry import mapping
from survey import *

BBOX={'lake_n':'120.114,30.244,120.163,30.264','lake_s':'120.114,30.221,120.163,30.244',
      'city_n':'120.163,30.244,120.200,30.263','city_s':'120.163,30.224,120.200,30.244',
      'city_wulin':'120.134,30.264,120.166,30.284','city_e':'120.166,30.263,120.202,30.282',
      'city_cbd':'120.200,30.223,120.222,30.252'}
CACHE=HERE/'city.geojson.gz'
def extract(src):
    nodes={};buildings={}
    for tile in BBOX:
        for el in ET.parse(src/(tile+'.osm')).getroot():
            if not el.get('id'):continue
            key=int(el.get('id'))
            if el.tag=='node':
                nodes[key]=float(el.get('lon')),float(el.get('lat'))
            if el.tag!='way':continue
            tags={r.get('k'):r.get('v') for r in el.findall('tag') if r.get('k') in
                  ('building','building:part','building:levels','height','name','tourism')}
            if not ('building' in tags or 'building:part' in tags):continue
            p=[nodes[int(r.get('ref'))] for r in el.findall('nd')]
            if len(p)<4 or p[0]!=p[-1]:continue
            g=Polygon(p)
            if not g.is_valid or g.area*96250*110850<175:continue
            x,z=project(pt(g))
            if (x<450 and z>-2600) or z>1490 or x<0 or x>6900 or z<-4390:continue
            buildings[key]={'type':'Feature','id':'w'+str(key),'properties':tags,'geometry':mapping(g)}
    data=dict(type='FeatureCollection',created='2026-12-18',
              attribution='© OpenStreetMap contributors, ODbL 1.0',
              features=[buildings[i] for i in sorted(buildings)])
    with gzip.GzipFile(filename=str(CACHE),mode='wb',mtime=0) as f:
        f.write(json.dumps(data,separators=(',',':'),ensure_ascii=False).encode())
    print('archived',len(buildings),'ways')
def number(s):
    m=re.search(r'[0-9.]+',s or '')
    return float(m.group()) if m else 0.
# Documented vertical references and distinctive silhouettes. The base and
# roofline are artistic interpretations tied to mapped building footprints.
# 1: Zhejiang Global Centre, 2: revolving restaurant, 3: Raffles,
# 4: Hangzhou Tower, 5: stepped tower block, 6: hotel with setback.
SPECIAL={586065223:(170,1,'浙江环球中心'),543828802:(70,2,'友好饭店旋转餐厅'),
         513264350:(250,3,'来福士中心双塔'),28789916:(103.6,4,'杭州大厦A座'),
         618266782:(48,5,'嘉里中心'),626835682:(258,5,'财富金融中心主塔'),
         626835683:(188,5,'财富金融中心副塔')}
HOTELS={28538110:31,988508474:27,399028956:22,109882430:13.7,461665067:25}
def collect():
    with gzip.open(CACHE,'rt',encoding='utf-8') as f:features=json.load(f)['features']
    shoreline=G['r2308774']
    result=[]
    for feature in features:
        key=int(feature['id'][1:]);t=feature['properties']
        g=sh.transform(shape(feature['geometry']),project)
        x,z=pt(g)
        if x<490 and z>-2460:continue
        if x<810 and z>-2070:continue
        if x<974 and z>-450:continue
        if x<1650 and z>55:continue  # Wu Hill, gardens and Liu Lang
        if x<2680 and z>840:continue
        if t.get('building') in {'transportation','platform','train_station','train_station_platform','roof','stadium'}:continue
        if t.get('name') in {'武林广场','市民中心'}:continue
        if key in {626826694,626835680,626835681,626826760,611958778,611958785}:continue
        # Grid-orthogonal buildings with nearly coincident directions can
        # produce a harmless GEOS invalid-division warning in the calipers.
        with np.errstate(invalid='ignore',divide='ignore'):
            boxg=sh.oriented_envelope(sh.set_precision(g,.02))
        if boxg.is_empty or boxg.geom_type!='Polygon':continue
        p=sh.get_coordinates(boxg)[:4]
        a=p[1]-p[0];b=p[2]-p[1]
        if np.linalg.norm(a)<np.linalg.norm(b):a,b=b,a
        u=unit(a)
        if u[0]<0:u=-u
        w,d=np.linalg.norm(a),np.linalg.norm(b)
        if d<9 or (w>172 and key not in SPECIAL) or w/d>6.6:continue
        dist=shoreline.distance(g)
        if dist<65 or g.intersects(G['r13132005']):continue
        height=number(t.get('height'))
        storeys=number(t.get('building:levels'))
        name=t.get('name','')
        is_office=t.get('building') in ('commercial','hotel','office','retail') or bool(re.search('大厦|大楼|宾馆|酒店|广场|中心',name))
        seed=(key*2654435761)&0xffffffff
        d0=(seed>>16)/65536.
        zone=0 if dist<330 else (1 if dist<790 else (2 if dist<1920 else 3))
        # Contour design for untagged buildings, inspired by local skyline
        # controls and the low first line on the eastern side of the lake.
        if zone==0:range_h=(8.7,16.8)
        elif zone==1:range_h=(14.,34. if is_office else 24.)
        elif zone==2:range_h=(36.,68.) if is_office else (17.,38.)
        else:range_h=(42.,85.) if is_office else (18.,52.)
        mode=0;source='design'
        if key in SPECIAL:
            height,mode,name=SPECIAL[key];source='document'
        elif key in HOTELS:
            height,mode=HOTELS[key],6
        elif 5<height<300:source='OSM height'
        elif 2<storeys<=60:
            height=storeys*(3.65 if is_office else 3.04);source='OSM levels'
        else:
            if t.get('building:part'):continue
            height=range_h[0]+(range_h[1]-range_h[0])*d0
            if key in (518032727,461665066):height=21.
        # Retain more of the first two rows. Thin the outer districts while
        # always retaining documented anchors and Qianjiang's large towers.
        rank=(2.e7 if mode else 0)+(2.e6 if height>110 else 0)+(1.e5 if source!='design' else 0)
        rank+=(4000 if is_office else 0)+min(6500.,g.area)+height*25
        if key in {513264350}:w,d=171.,145.
        elif key==543828802:w,d=33.,33.
        else:
            ratio=np.clip(np.sqrt(g.area/(w*d)),.58,1.)
            w*=ratio;d*=ratio
            # Do not fill an entire station or plaza with a single block.
            if height>70:w=min(w,62.);d=min(d,50.)
            elif not mode:w=min(w,111.);d=min(d,63.)
        result.append(dict(ref=key,x=x,z=z,u=u,width=w,depth=d,h=height,mode=mode,
                           rank=rank,zone=zone,source=source,name=name,shore=dist))
    selected=[];n=np.zeros(4,int)
    limits=[70,160,255,320]
    # A deterministic spatial sample avoids a regular suburban wall.
    for k in sorted(result,key=lambda item:-item['rank']):
        q=k['zone']
        if n[q]>=limits[q]:continue
        r=.5*math.hypot(k['width'],k['depth'])
        spacing=(31.,39.,57.,86.)[q]
        if k['mode']==0 and k['h']<110:
            if any(math.hypot(k['x']-t['x'],k['z']-t['z'])<max(spacing,.83*(r+t['r'])) for t in selected):continue
        k['r']=r
        selected.append(k);n[q]+=1
    return sorted(selected,key=lambda a:a['ref'])
def write():
    data=collect()
    print('skyline',len(data),'by district',np.bincount([b['zone'] for b in data]))
    print('documented/selected',[(b['name'],b['mode'],round(b['h']),int(b['shore'])) for b in data if b['mode']])
    with open(HERE/'City.inl','w',encoding='utf-8') as f:
        f.write('// Generated by skyline.py, OSM contributors, ODbL 1.0. See NOTICE.md.\n')
        f.write('static const Building city[]={\n')
        for b in data:
            x,z,u=b['x'],b['z'],b['u']
            f.write('    {{%.2ff,%.2ff},{%.6ff,%.6ff},%.1ff,%.1ff,%.1ff,%d,%du},\n'%
                    (x,z,*u,b['width'],b['depth'],b['h'],b['mode'],b['ref']))
        f.write('};\n')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--extract',type=Path,help='optional directory with original eastern map extracts')
    args=parser.parse_args()
    if args.extract:extract(args.extract)
    write()
