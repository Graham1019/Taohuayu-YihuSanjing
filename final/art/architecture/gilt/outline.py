"""Trace the *existing* three type outlines into a shallow gilded relief.

Author-only recipe. Dependencies are fontTools, Shapely 2.1 and Pillow.
Normal Blender exports need no font, extension or network connection.
"""
import argparse
import hashlib
import json
import math
from collections import Counter
from pathlib import Path

from PIL import Image
from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont
import shapely as sh
from shapely.affinity import affine_transform
from shapely.ops import polygonize,unary_union

font_sha='f4b8a34d1f838fe411540cb7c97b1c384ac9738a876c4104500bc42508b2312a'
atlas=Path(__file__).resolve().parents[3]/'assets'/'plaques.png'
W,H=1.787,.456
words='迎薰閣'

class Trace(BasePen):
    def __init__(self,glyphs):
        super().__init__(glyphs)
        self.lines=[]
    def _moveTo(self,p):
        self.contour=[p]
    def _lineTo(self,p):
        self.contour.append(p)
    def _qCurveToOne(self,b,c):
        a=self.contour[-1]
        deviation=math.hypot(*(a[i]-2*b[i]+c[i] for i in (0,1)))
        # The midpoint departure of a quadratic from its chord is d/4.
        count=max(1,math.ceil(math.sqrt(deviation/.68)))
        for j in range(1,count+1):
            t=j/count
            self.contour.append(tuple((1.-t)**2*a[i]+2*t*(1.-t)*b[i]+t*t*c[i] for i in (0,1)))
    def _closePath(self):
        self.lines.append(self.contour+[self.contour[0]])

def char_shape(face,c,idx,ink):
    pen=Trace(face.getGlyphSet())
    face.getGlyphSet()[face.getBestCmap()[ord(c)]].draw(pen)
    strokes=[sh.LineString(loop) for loop in pen.lines]
    # Resolve overlapping brush strokes under the non-zero winding rule.
    def filled(sample):
        x,y=sample.x,sample.y
        level=0
        for loop in pen.lines:
            for (a,b),(p,q) in zip(loop,loop[1:]):
                if (b>y)!=(q>y) and a+(p-a)*(y-b)/(q-b)>x:
                    level+=1 if q>b else -1
        return level!=0
    glyph=unary_union([poly for poly in polygonize(unary_union(strokes)) if filled(poly.representative_point())])
    # Match the area occupied by this glyph, not the advance of its cell.
    base=512+idx*128
    cell=ink.crop((base,1536,base+128,1664))
    lo,top,hi,bot=cell.point(lambda v:255 if v>100 else 0).getbbox()
    x0,x1=((1-idx)*W/3+(t-64)*W/384 for t in (lo,hi))
    z0,z1=((64-t)*H/128 for t in (bot,top))
    l,b,r,t=glyph.bounds
    sx,sz=(x1-x0)/(r-l),(z1-z0)/(t-b)
    glyph=affine_transform(glyph,[sx,0,0,sz,x0-l*sx,z0-b*sz])
    glyph=sh.set_precision(glyph.simplify(.000128),.00002)
    assert glyph.is_valid and all(isinstance(p,sh.Polygon) for p in sh.get_parts(glyph))
    # Check correspondence to project raster at pixel centres, including
    # counters, relative order and handedness. The two are subpixel shifted.
    hits=combined=0
    for x in range(128):
        for z in range(128):
            a=cell.getpixel((x,z))>=128
            b=sh.contains_xy(glyph,(1-idx)*W/3+(x-63.5)*W/384,(63.5-z)*H/128)
            hits+=int(a and b)
            combined+=int(a or b)
    return glyph,hits/combined

def shell(glyph,bevel):
    # Positions are (reader right, up, out). Convert axes in Blender.
    pts=[]
    index={}
    faces=[]
    edges=Counter()
    def point(xy,level):
        key=(round(xy[0],6),round(xy[1],6),level)
        if key not in index:
            index[key]=len(pts)
            pts.append(key)
        return index[key]
    def face(ids,kind):
        assert len(set(ids))==len(ids)
        faces.append([kind,*ids])
        edges.update(zip(ids,ids[1:]+ids[:1]))
    def rims(region):
        for poly in sh.get_parts(sh.orient_polygons(region)):
            for ring in [poly.exterior,*poly.interiors]:
                yield list(ring.coords)
    def fill(region,kind,depth,front=True):
        for poly in sh.get_parts(sh.constrained_delaunay_triangles(region)):
            coords=list(poly.exterior.coords)[:-1]
            if poly.exterior.is_ccw!=front:
                coords.reverse()
            face([point(p,depth(p)) for p in coords],kind)
    sole=.049
    shoulder=.0536
    for row in rims(glyph):
        for a,b in zip(row,row[1:]):
            face([point(a,sole),point(b,sole),point(b,shoulder),point(a,shoulder)],'side')
    prior=glyph
    level=shoulder
    for fraction,h in [(.338,.05486),(1.,.05568)]:
        narrow=sh.set_precision(glyph.buffer(-fraction*bevel,quad_segs=2,join_style='round')
                                 .simplify(.000108),.00002)
        assert prior.covers(narrow)
        ring=set(tuple(p) for row in rims(narrow) for p in row)
        fill(prior.difference(narrow),'bead',lambda p:h if p in ring else level)
        prior,level=narrow,h
    fill(prior,'gold',lambda p:level)
    defects=sum(n!=1 or (edges[b,a]!=n and (pts[a][2]!=sole or pts[b][2]!=sole))
                for (a,b),n in edges.items())
    if defects:raise ValueError(f'Nonmanifold shell ({defects} oriented edges)')
    return dict(points=pts,faces=faces)

def panel(shapes):
    # Triangulate the actual sockets around the relief. There must never
    # be a second depth surface directly behind the letters on a long lens.
    base=sh.box(-W*.5,-H*.5,W*.5,H*.5)
    wood=base.difference(unary_union(shapes))
    triangles=[]
    for poly in sh.get_parts(sh.constrained_delaunay_triangles(wood)):
        points=list(poly.exterior.coords)[:3]
        triangles.append(points if poly.exterior.is_ccw else points[::-1])
    return triangles

def run(font,dst,bevel):
    assert hashlib.sha256(font.read_bytes()).hexdigest()==font_sha
    face=TTFont(font)
    ink=Image.open(atlas).convert('L')
    pieces=[]
    shapes=[]
    for i,c in enumerate(words):
        region,score=char_shape(face,c,i,ink)
        assert score>.86,(c,score)
        s=shell(region,bevel)
        shapes.append(region)
        print(c,region.bounds,len(s['points']),len(s['faces']),round(score,4))
        pieces.append(dict(letter=c,overlap128=round(score,6),box=region.bounds,**s))
    with dst.open('x',encoding='utf8') as out:
        json.dump(dict(source=font_sha,cells=words,shape=pieces,field=panel(shapes)),
                  out,ensure_ascii=False)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('font',type=Path)
    parser.add_argument('dst',type=Path)
    parser.add_argument('--bevel',type=float,default=.00226)
    run(**vars(parser.parse_args()))
