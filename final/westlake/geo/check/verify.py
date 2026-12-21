"""Offline structural checks for the delivered WL1 evidence. Run after gallery.py."""
from pathlib import Path
from html.parser import HTMLParser
from xml.etree import ElementTree
import csv, gzip, hashlib, json, re
from PIL import Image
from measure import OUT, ASSETS, HERE, LABELS, zone, view_source, refs
import shapely as sh
from shapely.geometry import shape

def rows(name):
    with (OUT/(name+'.csv')).open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def index(name):return {r['id']:r for r in rows(name)}
def verify():
    m=json.loads((OUT/'metrics.json').read_text())
    assert m['sha256']==hashlib.sha256((ASSETS/'WestLake.bin').read_bytes()).hexdigest()
    assert (OUT/'NOTICE.md').read_bytes()==(HERE/'NOTICE.md').read_bytes()
    photos=index('PhotoReference');views=index('Viewpoint')
    assert len(views)==m['viewpoints']
    assert len(index('GeoAnchor'))==m['anchors']
    assert len(index('SiteRegion'))==m['regions']
    assert len(rows('PhotoFit'))==m['photo']['rows']
    for file in OUT.glob('*.csv'):
        data=rows(file.stem)
        for r in data:
            assert None not in r and None not in r.values(),file
            for photo in r.get('refs','').split('/'):
                assert photo in ('','无') or photo in photos,(file,photo)
        if 'id' in data[0]:assert len({r['id'] for r in data})==len(data),file
    assert all(r['photo'] in photos and r['view'] in views for r in rows('PhotoFit'))
    assert '迎薰閣' in photos['_K1A1575']['visible_or_use']
    assert index('GeoAnchor')['yingxun']['ref']=='w975710351'
    assert m['yingxun_candidate']['rejected_distance_m']>15
    for k,item in m['yingxun_candidate']['axes'].items():
        assert index('GeoAnchor')[k]['ref']=='w'+str(item['way'])
        assert item['computed_delta_m']<.04
    assert index('GeoAnchor')['quyuan']['ref']=='w975710351'
    assert index('SiteRegion')['unnamed_949']['ref']=='w975869949'
    assert index('SiteRegion')['yingxun_candidate']['sourceCRS']=='WL1 local'
    assert len(rows('Piers'))==sum(x['pier_count'] for x in m['cruise']['docks'])
    assert min(float(r['above_terrain_m']) for r in rows('Piers'))>0
    assert all(r['blocked']=='0' for r in rows('Traversal'))
    with gzip.open(OUT/'SiteRegion.geojson.gz','rt') as f:features=json.load(f)['features']
    assert {g['id'] for g in features}==set(index('SiteRegion'))
    for g in features:
        geom=shape(g['geometry'])
        assert geom.is_valid,(g['id'],sh.is_valid_reason(geom))
    html=(OUT/'index.html').read_text()
    for k,v in views.items():
        n=zone(k)
        assert v['scene']==(LABELS[n] if n>=0 else '全湖'),k
        assert v['refs']==refs(k) and v['source']==view_source(k) and v['name']!=k,k
        assert (HERE.parent/v['source']).is_file(),k
        assert '<td>'+k+'</td>' in html,k
    class Links(HTMLParser):
        def handle_starttag(self,tag,attrs):
            for k,url in attrs:
                if k in ('href','src') and not url.startswith('#'):
                    assert (OUT/url).is_file(),url
    Links().feed(html)
    svgs=re.findall('<svg.*?</svg>',html,re.S)
    assert len(svgs)==10
    for svg in svgs:ElementTree.fromstring(svg)
    for png in OUT.glob('*.png'):Image.open(png).verify()
    for file in OUT.glob('*.md'):
        for url in re.findall(r'\]\(([^)]+)\)',file.read_text()):
            if not url.startswith('http'):
                assert (file.parent/url.split('#',1)[0]).is_file(),url
    print('Verified',len(views),'bookmarks,',len(photos),'references,',len(features),'regions, 10 SVG maps and both pier decks.')
if __name__=='__main__':verify()
