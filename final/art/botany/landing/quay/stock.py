"""Local meshes of the catalogue Camphor, recovered in emitted growth order.

Reads the temporary arrays from extract.cpp. All arrays are in Blender E,N,Z metres.
Main stems, lateral order and original vertices are retained without rounding.
"""
from dataclasses import dataclass
from pathlib import Path
import numpy as np

@dataclass
class Patch:
    label: str
    data: np.ndarray
    triangles: np.ndarray
    first: int

    def root(self):
        return self.data[1,:3]

    def tip(self):
        return self.data[7,:3]


class Stock:
    def take(self,label,count,kind=32):
        v=self.v[self.index:self.index+count]
        end=self.index+count
        i=self.tri
        while self.tri < len(self.faces) and self.faces[self.tri].min()<end:self.tri+=1
        faces=self.faces[i:self.tri]-self.index
        if len(v)!=count or not np.all(v[:,11]==kind) or not len(faces) or faces.min()!=0 or faces.max()!=count-1:
            raise ValueError(f'Planting order changed at {label} ({self.index})')
        self.index=end
        result=Patch(label,v,faces,i)
        self.parts.append(result)
        return result

    def __init__(self,directory,level):
        self.level=level
        source=Path(directory)/f'camphor-{level}'
        v=np.fromfile(source.with_suffix('.vertices'),'<f').reshape(-1,13)
        for col in (0,3):
            v[:,col+1:col+3]=v[:,[col+2,col+1]]*[-1.,1.]
        self.v=v
        self.faces=np.fromfile(source.with_suffix('.indices'),'<u4').reshape(-1,3).astype(int)
        self.index=self.tri=0
        self.parts=[]
        self.bones=[]
        self.shoots=[]
        self.sprays=[]
        self.end=[]
        if level<=2:
            self.bones.append(self.take('bole',[154,88,55][level]))
            if level<2:
                for root in range(9):
                    self.bones.append(self.take(f'root.{root}',[32,16][level]))
            for limb in range(9):
                self.bones.append(self.take(f'limb.{limb}',[88,30,40][level]))
                for arm in range(5):
                    k=limb*5+arm
                    self.bones.append(self.take(f'arm.{k}',[42,16,4][level]))
                    if level==0:
                        for twig in range(5):
                            branch=self.take(f'twig.{k*5+twig}',12)
                            self.shoots.append(branch)
                            if twig%2==0:self.end.append(self.take(f'spare.{k*5+twig}',8))
                            for spray in range(4):
                                sheet=self.take(f'spray.{len(self.sprays)}',9,33)
                                base=branch.data[8:11,:3].mean(axis=0)
                                if np.linalg.norm(sheet.root()-base)>.00001:raise ValueError('Detached crown')
                                self.sprays.append(sheet)
                            self.end.append(self.take(f'buds.{k*5+twig}',16,43))
                    else:self.take(f'old.{k}',[0,48,20][level],33)
        elif level==3:
            self.bones.append(self.take('bole',64))
            for limb in range(9):
                self.bones.append(self.take(f'limb.{limb}',8))
                self.take(f'old.{limb}',16,33)
        else:
            self.bones.append(self.take('bole',4))
            self.take('old',16,33)
        if self.index!=len(self.v) or self.tri!=len(self.faces):raise ValueError('Unexpected geometry')

if __name__=='__main__':
    import sys
    for level in range(5):
        s=Stock(sys.argv[1],level)
        print(level,len(s.parts),len(s.sprays),len(s.faces),s.v[:,:3].min(0),s.v[:,:3].max(0))
