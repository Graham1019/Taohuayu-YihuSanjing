"""Optional reconstruction of the packaged survey from five public OSM map extracts
and Copernicus GLO-30. No accounts, contributor details or image tiles are retained.
See NOTICE.md for credits and database terms. Re-querying current OSM can produce different shapes.
"""
from pathlib import Path
from xml.etree import ElementTree as ET
from collections import defaultdict
import gzip, json, argparse
import numpy as np
from PIL import Image
import shapely as sh
from shapely.geometry import LineString, Polygon, Point, box, mapping
from shapely.ops import linemerge, unary_union

ROOT=Path(__file__).resolve().parent
EXTRACTS=['lake_n.osm','lake_s.osm','hill.osm','hill_s.osm']
def extract(src):
    N,W,T,R,RT,NT={}, {}, {}, {}, {}, {}
    for f in EXTRACTS:
        for element in ET.parse(src/f).getroot():
            if not element.get('id'): continue
            i=int(element.get('id'))
            t={a.get('k'):a.get('v') for a in element.findall('tag')}
            if element.tag=='node':
                N[i]=(float(element.get('lon')),float(element.get('lat')))
                if t:NT[i]=t
            elif element.tag=='way':
                W[i]=[int(a.get('ref')) for a in element.findall('nd')]
                T[i]=t
            elif element.tag=='relation':
                R[i]=[(a.get('type'),int(a.get('ref')),a.get('role')) for a in element.findall('member')]
                RT[i]=t
    def way(i):return [N[n] for n in W[i]]
    def rel(i):
        # Nested outer rings (Xiaoyingzhou's inner water is an outer in OSM).
        rings=[]
        for role in ('inner','outer'):
            ways=[LineString(way(w)) for k,w,y in R[i] if k=='way' and y==role]
            if not ways:continue
            for g in sh.get_parts(linemerge(ways)):
                if not g.is_closed: raise ValueError((i,'unclosed waterway'))
                rings.append(Polygon(g))
        out=sh.GeometryCollection()
        for poly in sorted(rings,key=lambda p:-p.area):out=out.symmetric_difference(poly)
        return out
    out=[]
    def keep(id,role,g,name='',**kw):
        out.append(dict(type='Feature',id=id,properties=dict(role=role,name=name,**kw),geometry=mapping(g)))
    for i,t in sorted(RT.items()):
        if t.get('natural')=='water' and all(w in W for k,w,y in R[i]) and i!=13794810:
            keep('r'+str(i),'water',rel(i),t.get('name',''))
    # Roads with a high likelihood of being seen from the lake and on the ten walks.
    bbox=box(120.116,30.227,120.1585,30.2625)
    for i,t in sorted(T.items()):
        if t.get('natural')=='water' and W[i][0]==W[i][-1]:
            poly=Polygon(way(i))
            if (poly.area*96250*110850>180 and poly.is_valid and
                box(120.112,30.2252,120.1585,30.2675).contains(poly.centroid)):
                keep('w'+str(i),'water',poly,t.get('name',''))
        kind=t.get('highway','')
        if kind not in ('path','pedestrian','footway','cycleway','unclassified','living_street',
                        'secondary','residential','tertiary','service','primary'):continue
        if 'tunnel' in t or t.get('access') in ('private','no') or t.get('area')=='yes':continue
        line=LineString(way(i))
        if not line.intersects(bbox):continue
        keep('w'+str(i),'path',line,t.get('name',''),bridge=t.get('bridge','no')!='no',kind=kind)
    for i in (1470146570,4335999,4337963,4337964,1466919304,975360500,975360501,975360502,
              229726934,676314612,445291616,975710351,975340430,975360503,975360504,
              1576462520,975869993,975869994,706908883,1583618113,1466925248,1466925249,676314605):
        keep('w'+str(i),'outline',Polygon(way(i)),T[i].get('name',''))
    keep('r13132005','outline',rel(13132005),'柳浪闻莺')
    for i in (2763362675,5162287122,1468743763,4427429075,5312284654,13207718884,13207819113,
              4427428629,13207838449,13207839840,13207828924,1468743785,1468743794,1468743804,4427428617,
              4427428624,1468743758,1881729397,4427428610,9025997767,11118276806,4427428615,
              9035381271,9035381272,13686504506,13686504507,4408977189,4427428606,5580634142,
              5580634141,5580634151,13805834563,9025915392,5580634127):
        keep('n'+str(i),'point',Point(N[i]),NT[i]['name'],ele=NT[i].get('ele',''))
    keep('w975869928','jetty',LineString(way(975869928)),man_made=T[975869928]['man_made'])
    # Only two summits and three separate outlines enter this archive.
    # Don't replace lake_s terrain sources or import the other paths a
    # second time where the two southern extracts overlap.
    high=ET.parse(src/'yuhuang-top.osm').getroot()
    nodes={int(n.get('id')):n for n in high.findall('node')}
    def xy(n):return float(n.get('lon')),float(n.get('lat'))
    def tags(n):return {a.get('k'):a.get('v') for a in n.findall('tag')}
    for i in (4943773762,5027557773):
        n=nodes[i];t=tags(n)
        keep('n'+str(i),'point',Point(xy(n)),t['name'],ele=t.get('ele',''))
    for i in (1417737301,743663859,743663850):
        w=high.find(f"way[@id='{i}']")
        g=Polygon([xy(nodes[int(v.get('ref'))]) for v in w.findall('nd')])
        t=tags(w)
        keep('w'+str(i),'outline',g,t.get('name',''),
             **{k:t[k] for k in ('amenity','religion','building','shelter_type') if k in t})
    data=dict(type='FeatureCollection',attribution='© OpenStreetMap contributors, ODbL 1.0',
              created='2026-12-18',features=out)
    with gzip.GzipFile(filename=str(ROOT/'survey.geojson.gz'),mode='wb',mtime=0) as f:
        f.write(json.dumps(data,separators=(',',':'),ensure_ascii=False).encode())
    dem=Image.open(src/'dem.tif')
    assert dem.size==(3600,3600) and tuple(dem.tag_v2[33922][-3:])==(120.,31.,0.)
    # WGS84 point samples. lon = 120+(i+80)/3600, lat = 31-(j+2420)/3600.
    crop=np.array(dem)[2420:3020,80:880]
    np.savez_compressed(ROOT/'glo30.npz',height=crop)
    print('features',len(out),'DEM',crop.shape, np.min(crop),np.max(crop))
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('source',type=Path,help='directory containing lake_n.osm, lake_s.osm, hill.osm, hill_s.osm, yuhuang-top.osm, dem.tif')
    extract(ap.parse_args().source)
