"""Two small branch substitutions on the land side of the four redwoods.

Run in Blender with -- <Grove.blend> <new folder>. This creates a starting
point. Regular recooks read Underbranches.blend directly without rebuilding
the shoots. Survey positions are in the original two masters' local metres.
"""
import sys
from pathlib import Path
from math import sin,cos,pi,sqrt
from random import Random
from collections import Counter
import json
import bpy
import bmesh
from mathutils import Vector as V,Euler
from mathutils.bvhtree import BVHTree

here=Path(__file__).resolve().parent
sys.path[:0]=[str(here.parent),str(here.parents[2]/'tools'/'studio')]
from atelier import Sheet, Materials, unit, X, Y, Z, gold, ip
import inspect_master
import export

# name, family, world scale, local centre of the overhanging branch system, radius
edits=[
    ('laurel',33,1.264,(3.32,4.02,9.52),1.567),
    ('honey',34,.695,(2.36,-1.29,9.54),1.290),
]
# Part keys in Grove.blend. These sprays cross the sky through QY Lee.
# Identify the same axes even if a neighbouring branch is edited.
shoulder=(.8546131,.7710336,.9018195,.7803220,.6987036)

class Twig:
    """Inherit crown colours, season and support. Subdivide into shoots at the crotch."""
    def __init__(self,family,scale,wood,lod=0):
        self.scale=scale
        self.lod=lod
        self.tree=BVHTree.FromPolygons([v.co for v in wood.vertices],[p.vertices[:] for p in wood.polygons])
        self.stem=Sheet(32)
        self.leaf=Sheet(43,family)
        self.olive=family==33
        self.wood=V((.335,.259,.172) if self.olive else (.379,.312,.212))
        self.stats=Counter()

    def blade(self,root,axis,normal,tone,key,rand,shade):
        right=unit(normal.cross(axis),X)
        up=unit(axis.cross(right),Z)
        length=rand.uniform(.072,.113) if self.olive else rand.uniform(.061,.109)
        length*=shade/self.scale
        reach=length*rand.uniform(.204,.251 if self.olive else .323)
        stalk=rand.uniform(.018,.029)/self.scale
        base=root+axis*stalk
        roll=rand.uniform(-.28,.31)
        hook=rand.uniform(-.046,.066)
        droop=rand.uniform(.042,.284 if self.olive else .37)
        # Converge to the actual node. A petiole and its leaf have an identical
        # seasonal key, colour family and zero motion at the root of the petiole.
        p=None
        stamp=(5 if self.olive else 6)+min(key,.99999)
        shape=((-.1,.0),(0.,.077),(.061,.133),(.173,.234),(.326,.368),(.499,.526),
               (.712,.722),(.904,.908),(1.,1.))
        grid=((0,1,2,3,4,5,6,7,8),(0,1,3,5,6,8),(0,1,4,6,8))[self.lod]
        profile=(-1,1) if self.lod else (-1,0,1)
        for index in grid:
            t,frac=shape[index]
            if t<0.:
                pos=root
                half=.00064/self.scale
            else:
                pos=base+axis*(t*length)+right*(hook*sin(pi*t)*length)
                pos+=up*length*(.045*sin(pi*t)-droop*t*t)
                width=sin(t*pi)**(.656 if self.olive else .84)
                width*=1.+(.41 if self.olive else -.16)*(.46-t)
                half=max((.00067 if t<.1 else .00036)/self.scale,width*reach)
            row=[]
            for s in profile:
                m=max(0.,t)
                v=pos+right*half*s+up*half*(s*roll*m-.166*abs(s)+s*.051*sin(14*m+22*key))
                n=up+right*(.29*s-roll*m)+axis*(droop*1.88*m-.11)
                color=tone*(.869+.105*m+.084*(1-abs(s)))
                if t<=0:color*=V((.937,.856,.717))
                row.append(self.leaf.v(v,color,(frac,.5+.5*s),stamp,n))
            if p:
                for j in range(len(row)-1):
                    self.leaf.face(p[j],row[j],row[j+1],p[j+1])
            p=row
        self.stats['leaves']+=1

    def grow(self,pt,size,rotation,tone,part,anchor=None):
        rand=Random(round(float(part)*9987841))
        across,axis,face=(rotation@v for v in (X,Y,Z))
        x,y,z=size
        centre=pt+axis*(y*.495)
        start,_,_,_=self.tree.find_nearest(centre-axis*(.26*y))
        if anchor is not None:
            # Keep the same phyllotaxy and crown even when the older
            # branch is represented by a different pencil at L2.
            near,_,_,dist=self.tree.find_nearest(anchor)
            if dist>.001:
                self.stem.strand([near,anchor],[.0052,.0047],3,self.wood)
            self.stats['tie_mm']=max(self.stats['tie_mm'],round(1000*dist*self.scale))
            start=anchor
        if (centre-start).dot(axis)<.0:axis=-axis
        run=unit(centre-start+axis*.24)
        lens=unit(run*.76+axis*.3+Z*.164)
        point=centre+lens*y*rand.uniform(.288,.474)
        d=(point-start).length
        elbow=start.lerp(point,.492)+Z*(.113*d)+across*(rand.uniform(-.098,.076)*d)
        nodes=[start,elbow,point]
        thick=min(.0077,max(.0018,d*.0094))
        self.stem.strand(nodes,[thick,.72*thick,.0009],5-self.lod,self.wood,
                         steps=1 if self.lod else 2,tip=True)
        if self.olive:self.bud(point,unit(point-elbow),part)
        self.stats['systems']+=1
        self.stats['longest_mm']=max(self.stats['longest_mm'],round(1000*d*self.scale))
        count=max(3,round(3+(x*y)**.5*self.scale*6.74))
        branch=unit(point-start)
        side=unit(across-branch.dot(across)*branch,unit(branch.cross(Z),Y))
        upright=unit(branch.cross(side))
        for j in range(count):
            turn=j*gold+part*2*pi+rand.uniform(-.193,.22)
            f=(j+rand.uniform(.46,.811))/count
            # Branches narrow near the apex, and a few go through the former
            # plane. Width follows the actual woody fork and its old envelope.
            radial=unit(side*cos(turn)+upright*(.648*sin(turn)))
            base=ip(nodes,.166+.812*f)
            shoot=unit(branch*(.209+f*.722)+radial+Z*rand.uniform(-.064,.467))
            run=max(.134/self.scale,x*rand.uniform(.288,.521)*(1.177-.614*f))
            tip=base+shoot*run
            joints=[base,base.lerp(tip,.536)+Z*(run*.068)+branch*(.078*run),tip]
            r=min(thick*.59,.0027*sqrt(run/.34))
            self.stem.strand(joints,[r,.665*r,.00068/self.scale],4-self.lod,self.wood*1.067,tip=True)
            if self.olive:self.bud(tip,unit(tip-joints[1]),(part+j*.381966)%1.)
            self.stats['laterals']+=1
            normal=unit(Z+face*.247+radial*.319)
            sideLeaf=unit(normal.cross(shoot),X)
            leaves=min(13,max(4,round(run*self.scale/.041)))
            for m in range(leaves):
                along=(m+rand.uniform(.54,.967))/leaves
                pos=ip(joints,.105+.891*along)
                tilt=rand.uniform(-.6,.539)
                aim=unit(shoot*(.43+.691*along)+sideLeaf*(-1 if m%2 else 1)+normal*tilt)
                cap=unit(normal+radial*rand.uniform(-.672,.692))
                pigment=tone*rand.uniform(.834,1.17)*(.942+.111*along)
                age=(part+.134*j+rand.uniform(-.086,.069))%1.
                self.blade(pos,aim,cap,pigment,age,rand,.79+.213*sin(pi*along))
        return start

    def bud(self,end,axis,seed):
        if self.lod:return
        # The short terminal bud has an ovate base and overlapping russet
        # scales. These dimensions and colour are inferred at local scale.
        lean=unit(axis*.872+Z*.235+V((.149*cos(31*seed),.13*sin(39*seed),0)))
        length=(.00346+.0027*seed)/self.scale
        radius=length*(.291+.073*cos(29*seed))
        knots=[end+lean*(length*s) for s in (-.107,.244,.552,.756,.932)]
        shape=[max(.00054,radius*.546),radius,radius*.923,radius*.593,radius*.246]
        color=V((.431,.282,.161)).lerp(V((.623,.48,.277)),seed)
        def scale(t,p):
            return color*(.64+.533*t- .243*abs(cos(t*9.424+seed)))
        self.stem.strand(knots,shape,6,scale,tip=True)
        self.stats['buds']+=1

def author(source,out):
    out.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name='曲院 · 杉林背侧的两段伸枝'
    scene.unit_settings.system='METRIC'
    with bpy.data.libraries.load(str(source),link=False) as (data,selected):
        selected.objects=[s for s in data.objects if any(n+'-0' in s for n,*_ in edits)
                          or any('laurel-'+k in s for k in '12')]
    notes={}
    materials=Materials(None)
    shared={}
    for (name,family,scale,center,radius),lod in [(r,0) for r in edits]+[(edits[0],k) for k in (1,2)]:
        suffix=('-'+str(lod)) if lod else ''
        key='qy-'+name+suffix
        root=bpy.data.collections.new('樟树 · 岸内横伸枝'+suffix if family==33 else '浅金小乔 · 上层背光')
        scene.collection.children.link(root)
        original=[o for o in selected.objects if o and o.get('wl_asset')=='botany/'+name+'-'+str(lod)]
        bones=next(o for o in original if '骨架' in o.name)
        tree=Twig(family,scale,bones.data,lod)
        cut=[]
        for ob in original:
            root.objects.link(ob)
            ob.hide_set(False)
            ob.hide_viewport=ob.hide_render=False
            ob['wl_asset']='botany/'+key
            if not 'spray_size' in ob.data.attributes:continue
            mesh=ob.data
            a=mesh.attributes
            removed=[]
            for i,v in enumerate(mesh.vertices):
                part=a['wl_part'].data[i].value
                tag=next((p for p in shoulder if family==33 and abs(p-part)<.000001),None)
                if lod and tag is None:continue
                rot=Euler(a['spray_turn'].data[i].vector).to_matrix()
                size=V(a['spray_size'].data[i].vector)
                if not tag and (v.co+rot@(Y*size.y*.5)-V(center)).length>radius:continue
                color=V(a['wl_color'].data[i].color[:3])
                if not lod:
                    args=(v.co.copy(),size,rot,color,part)
                    start=tree.grow(*args)
                    if tag:
                        if tag in shared:raise ValueError('Ambiguous fork')
                        shared[tag]=(*args,start)
                removed.append(i)
                cut.append((ob.name,i,part))
            if removed:
                bm=bmesh.new()
                bm.from_mesh(mesh)
                bm.verts.ensure_lookup_table()
                bmesh.ops.delete(bm,geom=[bm.verts[i] for i in removed],context='VERTS')
                bm.to_mesh(mesh)
                bm.free()
                mesh.update()
        if lod:
            for k in shoulder:tree.grow(*shared[k])
        tree.stem.finish('伸枝 · '+name+suffix,root,key,materials)
        tree.leaf.finish('互生叶与叶柄 · '+name+suffix,root,key,materials)
        if family==34 or lod:
            bpy.context.view_layer.layer_collection.children[root.name].hide_viewport=True
            root.hide_render=True
        notes[key]=dict(metrics=dict(tree.stats),removed=cut)
        print(key,tree.stats)
    samples=bpy.data.collections.new('叶簇模板 · 不导出')
    scene.collection.children.link(samples)
    for ob in bpy.data.objects:
        if not ob.users_collection and not ob.get('wl_asset') and ob.type=='MESH':
            samples.objects.link(ob)
    bpy.context.view_layer.layer_collection.children[samples.name].hide_viewport=True
    samples.hide_render=True
    bpy.context.view_layer.update()
    (out/'inserts.json').write_text(json.dumps(notes,indent=2,ensure_ascii=False))
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Underbranches.blend'),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(out/'Underbranches.blend'),load_ui=False,use_scripts=False)
    inspect_master.main(out/'edit.json')
    export.main(out/'wlx')

if __name__=='__main__':
    author(*(Path(arg).resolve() for arg in sys.argv[sys.argv.index('--')+1:]))
