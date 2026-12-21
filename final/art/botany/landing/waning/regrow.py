"""Reconstruct the two crowns' shared L3 mesh from Grove.blend.

Run inside Blender with -- <Grove.blend> <new-output-directory>. For ordinary
edits and recooks, open Waning.blend directly and export it without rebuilding.
"""
from collections import Counter, defaultdict
import json
from math import sin, cos, sqrt, tau
from pathlib import Path
from random import Random
import sys

import bmesh
import bpy
from mathutils import Euler
import numpy as np

sys.dont_write_bytecode=True
botany=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(botany),str(botany.parents[1]/'tools'/'studio')]
from arbor import Tree
from atelier import V, X, Y, Z, Sheet, Materials, gold, unit, ip, collection, smooth
from sprays import Sprays, Nursery
import inspect_master
import export


class Survey(Tree):
    """Recover the authored wooden joint of each evaluated cluster.

    A paired fold can share the same wl_part. Tile, profile and the stored
    position distinguish its halves. Existing free tips are already pinned
    to their own wood and use the stored position itself.
    """
    def __init__(self):
        super().__init__('honey',3)
        self.axes=defaultdict(list)
        self.parent=None

    def clusterlet(self,root,axis,radial,turn,seed,*args,**kwargs):
        self.parent=(root.copy(),axis.copy(),radial.copy(),seed)
        super().clusterlet(root,axis,radial,turn,seed,*args,**kwargs)
        self.parent=None

    def cluster(self,tile,profile,start,axis,width,up,tone,part,aspect=None):
        joint=self.parent or (start.copy(),axis.normalized(),up.normalized(),0)
        if profile=='flat':
            joint=(start.copy(),axis.normalized(),up.normalized(),-1)
        tag=tile,profile,float(np.float32(part))
        self.axes[tag].append((start.copy(),*joint))

    def read(self):
        self.broadleaf()
        return self.axes


class Shoots:
    """Smaller sprays on tapered side shoots. All siblings share one age."""
    def __init__(self,nursery):
        self.sprays=Sprays(nursery)
        self.wood=Sheet(32)
        self.bark=V((.378,.342,.297))*.866
        self.stats=Counter()

    def pencil(self,base,end,r):
        run=end-base
        if run.length<.001:return
        side=unit(run.cross(Y if abs(run.normalized().z)>.784 else Z),X)
        normal=unit(side.cross(run),Z)
        c=self.bark
        w=self.wood
        a=w.v(base-side*r,c,(0,0),r,normal)
        w.v(base+side*r,c,(0,r*2),r,normal)
        w.v(end,c,(run.length,r),r,normal)
        w.face(a,a+1,a+2)

    def branch(self,tile,i,pos,matrix,size,color,key,cap,anchor,primary,radial):
        across,along,face=(matrix@v for v in (X,Y,Z))
        x,y,_=size
        rand=Random(round(float(key)*9987841)+tile*37+i*673)
        old=pos+along*(y*.495)
        depth=sqrt(x*y)
        rise=smooth(3.6,8.8,anchor.z)
        d=old-anchor
        ray=unit(unit(d,primary)*.78+primary*.247+radial*.193+along*rand.uniform(.09,.43))
        centre=anchor+d*.883+ray*.073*depth
        start=anchor.copy()
        target=centre+ray*depth*.176
        run=target-start
        stem=unit(run,ray)
        axis=unit(across-stem*across.dot(stem),unit(stem.cross(Z),X))
        edge=unit(stem.cross(axis),X)
        knee=start.lerp(target,.47)+Z*(.119*depth)+axis*(depth*rand.uniform(-.117,.134))
        nodes=[start,knee,target]
        r=min(.0145,max(.0063,run.length*.018))
        self.wood.strand(nodes,[r,r*.671,.0029],1,self.bark)
        n=max(3,min(8,round(2.73+depth*2.12)))
        pitch=rand.random()*tau
        for j in range(n):
            f=(j+rand.uniform(.364,.909))/n
            turn=pitch+j*gold+rand.uniform(-.368,.367)
            outward=unit(axis*cos(turn)+edge*(.771*sin(turn)))
            base=ip(nodes,.166+.834*f)
            lift=rand.uniform(-.476,.484)+.312*rise-.251
            direction=unit(stem*(.154+.476*f)+outward*(1.086-.421*f)+Z*lift+along*rand.uniform(-.243,.237))
            normal=unit(cap*.721+Z*.255+outward*.334+face*rand.uniform(-.422,.433))
            tangent=unit(direction.cross(normal),across)
            tilt=rand.uniform(-.536,.428)
            tangent=unit(tangent+normal*tilt)
            # Divide the old envelope between several differently tilted shoots.
            h=depth/sqrt(n)
            span=min(.712,h*rand.uniform(.764,1.077))
            width=min(.697,h*rand.uniform(.830,1.181))
            span*=.879+.184*rise+.061*(1.-f)
            width*=.913+.123*rise
            color2=color*(1.+rand.uniform(-.056,.057))
            cell=rand.choice((0,1,3,8,8,9,9,10,tile))
            if span>.545 and j%3!=1:
                self.pencil(base,base+direction*span*.466,.0049)
            self.sprays.spray(34,cell,'flat',base,base+direction*span,tangent*width,normal,color2,key)
            self.stats['leaflets']+=1
        self.stats['systems']+=1


def build(src,out):
    out.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name='曲院 · 迎湖两株浅金小乔的对岸枝形'
    s.unit_settings.system='METRIC'
    key='qy-honey-3'
    with bpy.data.libraries.load(str(src),link=False) as (items,selection):
        selection.objects=[n for n in items.objects if 'honey-3' in n]
    original=[o for o in selection.objects if o and o.get('wl_asset')=='botany/honey-3']
    sources=collection('02 · 短梢样片')
    branch=collection('01 · 水际疏冠 · '+key)
    mats=Materials(None)
    mats.atlas=next(im for im in bpy.data.images if im.packed_file)
    nursery=Nursery(sources,mats)
    structure=Shoots(nursery)
    joints=Survey().read()
    assigned=[]
    for ob in original:
        md=ob.data
        attrs=md.attributes
        if 'spray_size' not in attrs:
            branch.objects.link(ob)
            ob.hide_set(False)
            ob.hide_render=ob.hide_viewport=False
            ob['wl_asset']='botany/'+key
            continue
        tile,profile=ob.name.split(' · ')[1:]
        tile=int(tile.split('/')[1])
        changed=[]
        for i,v in enumerate(md.vertices):
            size=V(attrs['spray_size'].data[i].vector)
            # Keep short peripheral cards and their Geometry Nodes modifiers.
            if profile=='flat' and max(size)<.76:continue
            turn=Euler(attrs['spray_turn'].data[i].vector).to_matrix()
            color=V(attrs['wl_color'].data[i].color[:3])
            age=attrs['wl_part'].data[i].value
            cap=unit(attrs['spray_out'].data[i].vector)
            entry=min(joints[tile,profile,age],key=lambda e:(e[0]-v.co).length)
            if (entry[0]-v.co).length>.0001:
                raise RuntimeError('The stored attachment has moved on '+ob.name+' #'+str(i))
            structure.branch(tile,i,v.co.copy(),turn,size,color,age,cap,*entry[1:4])
            changed.append(i)
            assigned.append([ob.name,i,age,entry[4],list(entry[1])])
        if len(changed)==len(md.vertices):continue
        branch.objects.link(ob)
        ob.hide_set(False)
        ob.hide_render=ob.hide_viewport=False
        ob['wl_asset']='botany/'+key
        if changed:
            bm=bmesh.new()
            bm.from_mesh(md)
            bm.verts.ensure_lookup_table()
            bmesh.ops.delete(bm,geom=[bm.verts[j] for j in changed],context='VERTS')
            bm.to_mesh(md)
            bm.free()
            md.update()
    structure.wood.finish('迎湖 · 次年细枝',branch,key,mats)
    structure.sprays.finish(branch,key)
    for ob in bpy.data.objects:
        if not ob.users_collection and not ob.get('wl_asset') and ob.type=='MESH':
            sources.objects.link(ob)
    s.view_layers[0].layer_collection.children[sources.name].hide_viewport=True
    sources.hide_render=True
    bpy.context.view_layer.update()
    print('INSERTED',structure.stats)
    (out/'joints.json').write_text(json.dumps(dict(metrics=dict(structure.stats),joints=assigned),ensure_ascii=False))
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Waning.blend'),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(out/'Waning.blend'),load_ui=False,use_scripts=False)
    inspect_master.main(out/'edit.json')
    export.main(out/'wlx')


if __name__=='__main__':
    build(*(Path(t).resolve() for t in sys.argv[sys.argv.index('--')+1:]))
