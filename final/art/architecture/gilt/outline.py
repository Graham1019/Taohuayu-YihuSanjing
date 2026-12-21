"""Trace three Zhuque Fangsong outlines into a shallow gilded relief.

Author-only recipe. Dependencies are fontTools, Shapely 2.1 and Pillow.
Normal Blender exports need no font, extension or network connection.
"""
import argparse
import hashlib
import json
import math
from collections import Counter
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont
import shapely as sh
from shapely.affinity import affine_transform
from shapely.ops import polygonize,unary_union

font_sha='558c62730844fe54ba220146ed62f859d4e2880188d92d985f8921c6e3743bc4'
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

def char_shape(face,c,idx,reference,weight,em,aspect,pitch):
    pen=Trace(face.getGlyphSet())
    face.getGlyphSet()[face.getBestCmap()[ord(c)]].draw(pen)
    # Resolve overlapping brush strokes under the non-zero winding rule.
    def filled(sample):
        x,y=sample.x,sample.y
        level=0
        for loop in pen.lines:
            for (a,b),(p,q) in zip(loop,loop[1:]):
                if (b>y)!=(q>y) and a+(p-a)*(y-b)/(q-b)>x:
                    level+=1 if q>b else -1
        return level!=0
    def resolve():
        curves=unary_union([sh.LineString(line) for line in pen.lines])
        return unary_union([p for p in polygonize(curves) if filled(p.representative_point())])
    glyph=resolve()
    # Compare the non-zero contours with an independent rendering before
    # giving the carved letters a slightly wider bearing at their foot.
    glyph=sh.orient_polygons(glyph)
    mask=Image.new('L',(1000,1000))
    ImageDraw.Draw(mask).text((0,840),c,font=reference,anchor='ls',fill=255)
    pixels=np.arange(1000)+.5
    ink=np.asarray(mask)>127
    probe=sh.contains_xy(glyph,pixels[None,:],840-pixels[:,None])
    score=np.sum(probe & ink)/np.sum(probe | ink)
    if c=='薰':
        # Allow for the extra bole under the gilding. Keep the white
        # counters above the crossbar open after the 2.2 mm expansion.
        # These two contours belong to the exact face pinned by hash.
        left,right=pen.lines[4],pen.lines[6]
        assert (len(left),len(right))==(28,47)
        pen.lines[4]=[(x+4,315+.762*(y-315)) for x,y in left]
        for i in range(2,30):
            x,y=right[i]
            a=max(0, min(1, (383-y)/110))
            right[i]=(x+(625-x)*a*.225,y+18*a)
        glyph=resolve()
    # A shared baseline and em keep the distinct widths of 閣 and 迎.
    sx,sz=em*aspect/1000.,em/1000.
    cx=(1-idx)*pitch
    glyph=affine_transform(glyph,[sx,0,0,sz,cx-500.*sx,-342.*sz])
    # Widen the cast slightly to allow a rolled face on the narrow stems.
    if weight:glyph=glyph.buffer(weight,quad_segs=4,join_style='round')
    glyph=sh.set_precision(glyph.simplify(.000119),.00002)
    assert glyph.is_valid and sh.box(-.865,-.202,.865,.202).covers(glyph)
    assert all(isinstance(p,sh.Polygon) for p in sh.get_parts(glyph))
    return glyph,score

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

def run(font,dst,bevel,weight,em,aspect,pitch):
    assert hashlib.sha256(font.read_bytes()).hexdigest()==font_sha
    face=TTFont(font)
    reference=ImageFont.truetype(str(font),1000)
    pieces=[]
    shapes=[]
    for i,c in enumerate(words):
        region,score=char_shape(face,c,i,reference,weight,em,aspect,pitch)
        assert score>.97,(c,score)
        s=shell(region,bevel)
        shapes.append(region)
        print(c,len(sh.get_parts(region)),sum(len(p.interiors) for p in sh.get_parts(region)),region.bounds,len(s['points']),len(s['faces']),round(score,4))
        pieces.append(dict(letter=c,overlap1000=round(score,6),box=region.bounds,**s))
    with dst.open('x',encoding='utf8') as out:
        json.dump(dict(source=font_sha,cells=words,bevel=bevel,weight=weight,em=em,aspect=aspect,pitch=pitch,shape=pieces,field=panel(shapes)),
                  out,ensure_ascii=False)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('font',type=Path)
    parser.add_argument('dst',type=Path)
    parser.add_argument('--bevel',type=float,default=.00226)
    parser.add_argument('--weight',type=float,default=.0022)
    parser.add_argument('--em',type=float,default=.404)
    parser.add_argument('--aspect',type=float,default=1.05)
    parser.add_argument('--pitch',type=float,default=.535)
    run(**vars(parser.parse_args()))
