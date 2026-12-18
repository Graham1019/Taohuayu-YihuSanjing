"""Blender source utilities shared by the surveyed buildings after Quyuan."""
from __future__ import annotations

from math import cos, sin, atan2, pi
from pathlib import Path
from dataclasses import dataclass
import sys
import bpy
from mathutils import Matrix

from woodshop import *
from coverage import Cover
from registration import CAMERAS


def metric(lon,lat):
    return (lon-120.145)*96250,(30.245-lat)*110850


def destination():
    directory=Path(sys.argv[sys.argv.index('--')+1]).resolve()
    directory.mkdir(parents=True,exist_ok=True)
    return directory


@dataclass(frozen=True)
class Datum:
    site:tuple    # WL1 east and south
    axis:tuple    # WL1 east and south
    level:float   # metres above lake

    def inverse(self):
        return Matrix.Rotation(atan2(self.axis[1],self.axis[0]),4,'Z') @ Matrix.Translation(
            V((-self.site[0],self.site[1],-self.level)))

    def point(self,x,z,height):
        return V((x,-z,height-self.level))


class Building(Joinery):
    def __init__(self,key,title,datum,frame='a',shots=()):
        new_file(title)
        super().__init__(key,title)
        self.datum=datum
        self.cover=Cover(self,frame,datum.level)
        self.pivot['east_south_m']=datum.site
        self.pivot['axis_east_south']=datum.axis
        self.pivot['level_m']=float(datum.level)
        self.pivot['purpose']='局部 X 沿建筑轴，米制；保留根变换。80、90、95 仅供定位。'
        if shots:
            target=group('95 · 原程序同位相机 | Survey')
            for station in shots:
                q=CAMERAS[station]
                mat=datum.inverse() @ Matrix(q['matrix_world'])
                obj=camera(target,station,mat.translation,V(),36.*q['fx_px']/q['width'])
                obj.matrix_world=mat
                obj.data.clip_end=14500.
                obj['survey_frame']=[q['width'],q['height']]
                self.mount(obj)
            target.hide_viewport=True

    def put(self,stock,title,key,base=None,**kwargs):
        obj=super().put(stock,title,key,base,**kwargs)
        if self.key!='jiuyao' and any(stock.smooth) and not all(stock.smooth):
            # Blender's sharp-from-angle routine resets all flat face tags.
            # Restore authored cut faces on a stock that also has turned work.
            obj.data.polygons.foreach_set('use_smooth',stock.smooth)
            obj.data.update()
        return obj

    def save(self,filename,eye,look,lens=40.):
        path=destination()/filename
        lines=self.cover.finish()
        for obj in self.proxy.objects:
            obj['source']=filename
        self.finish()
        for k,col in self.layers.items():
            if not len(col.objects):
                raise ValueError(f"Layer {k} unused in {filename}")
        if lines:
            with path.with_suffix('.inc').open('x',encoding='utf8') as out:
                for line in lines:
                    out.write('    '+line+'\n')
        save_file(path,eye,look,lens)


def roll(stock,start,end,radius,colour,*,side=None,res=6,tex=(0.,0.),foot=.004):
    """Half-round cover, section across slope. The underside terminates in the pan."""
    a,b=vector(start),vector(end)
    u,v,w=direction(a,b,side)
    if w.z<0:
        v=-v
        w=-w
    profile=[v*(cos(pi*j/res)*radius)+w*(sin(pi*j/res)*radius+foot) for j in range(res+1)]
    stock.sweep([[p+c for c in profile] for p in (a,b)],colour,soft=True,tex=tex)


def downwash(part,row,x,y,z,length=.38,d=.052,paint=SHADELIGHT):
    """A narrow downlight with a recessed core and dark side returns."""
    row.bar(part.m,x,y,z,length+.027,d+.029,.048,IRON,edge=.004)
    row.bar(part.m,x,y,z-.026,length,d,.009,paint)
    for sign in (-1,1):
        row.bar(part.d,x,y+(.5*d+.006)*sign,z-.029,length+.018,.009,.027,BRASS,edge=.002)


def panel_stock(part,row,x,z,u,v,width,depth,height,paint,*,trim=.005):
    """Rebated infill with one face exposed on each side of a raised lip."""
    row.bar(part.m,x,u,z,width,depth,height,paint,edge=trim,direction=2)
    row.bar(part.d,x,v,z,width-.086,depth*.51,height-.097,paint,edge=trim,direction=2)
