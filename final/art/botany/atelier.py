"""Local-space botanical authoring in metres. Run inside Blender via cultivate.py."""
from math import atan2, cos, sin, pi, tau, exp, floor
from collections import defaultdict
from pathlib import Path
from random import Random
import bpy
import numpy as np
from mathutils import Matrix, Vector

V = Vector
X, Y, Z = V((1,0,0)), V((0,1,0)), V((0,0,1))
gold = pi * (3 - 5 ** .5)

def clear_browser_history():
    """Save portable masters without the local file-browser directory."""
    for screen in bpy.data.screens:
        for area in screen.areas:
            for space in area.spaces:
                if space.type=='FILE_BROWSER' and space.params:
                    n=len(space.params.directory)
                    if n:
                        space.params.directory=b'/'*n
                        space.params.directory=b'//'

def relative_packing(image,relative):
    """Do not retain tails of longer local paths behind the final NUL."""
    if not relative.startswith('//') or not image.packed_files:
        raise ValueError('Expected a packed image and a Blender relative path')
    image.filepath_raw='/'*len(image.filepath_raw.encode('utf8'))
    image.filepath_raw=relative
    for layer in image.packed_files:
        layer.filepath='/'*len(layer.filepath.encode('utf8'))
        layer.filepath=relative

def orient(angle):
    return V((cos(angle), sin(angle), 0))

def unit(vector, fallback=Z):
    return vector.normalized() if vector.length_squared > 1.e-12 else fallback.copy()

def smooth(a,b,x):
    t = min(1.,max(0.,(x-a)/(b-a)))
    return t*t*(3-2*t)

def ip(points,t):
    s = min(len(points)-1.,max(0., t*(len(points)-1)))
    i = min(len(points)-2, int(s))
    return points[i]*(1-(s-i)) + points[i+1]*(s-i)

def resample(points,steps):
    """Interpolating Catmull-Rom keeps every live fork on the parent path."""
    if steps <= 1:
        return points
    out = []
    for i in range(len(points)-1):
        a, b, c, d = points[max(i-1,0)], points[i], points[i+1], points[min(i+2,len(points)-1)]
        for j in range(steps):
            t = j/steps
            out.append(b + .5*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(3*(b-c)+d-a))))
    return out+[points[-1]]

def collection(name, parent=None):
    root = parent or bpy.context.scene.collection
    result = bpy.data.collections.new(name)
    root.children.link(result)
    return result

def attribute(me, name, typ, data):
    channel = me.attributes.new(name, typ, 'POINT')
    # Adding a generic attribute may invalidate a previous RNA reference.
    prop = {'FLOAT_COLOR':'color','FLOAT_VECTOR':'vector','FLOAT':'value'}[typ]
    channel.data.foreach_set(prop, np.asarray(data,dtype=np.float32).ravel())

def object_for(me, name, root, key):
    ob = bpy.data.objects.new(name,me)
    root.objects.link(ob)
    if key:
        ob['wl_asset'] = 'botany/'+key
    return ob

def image_from_atlas(path):
    """Pack the same premultiplied coverage and botanical data sampled by GL."""
    data = np.fromfile(path, dtype=np.uint8).astype(np.float32) / 255.
    assert data.size == 1024*1024*4 and np.ptp(data[3::4]) == 1
    img = bpy.data.images.new('枝叶版画 · RGBA 数据通道',width=1024,height=1024,
                              alpha=True, float_buffer=False, is_data=True)
    img.alpha_mode = 'CHANNEL_PACKED'
    img.pixels.foreach_set(data)
    img.update()
    img.pack()
    return img

def node(nodes,typ,name,x,y):
    n = nodes.new(typ)
    n.location = x,y
    n.label = name
    return n

class Materials:
    """Only wl_kind, wl_part, wl_color and mesh UV data enter the real renderer.

    Summer dye in Blender is for shape review. The runtime evaluates season, snow,
    backlighting and per-plant wind independently for each instance.
    """
    labels = {1:'浅土',15:'岸石',32:'树皮',33:'樟叶',34:'金叶',35:'枫',36:'柳',37:'桃叶',38:'杉',
              39:'灌丛',40:'草',41:'蔷薇',42:'桃花',43:'单叶',44:'荷面',45:'花瓣',
              46:'残荷',47:'莎草',48:'落叶',50:'叶柄',52:'莲蓬',53:'冬枝',54:'月季花瓣',55:'覆雪'}
    dye = {33:(.257,.462,.193),34:(.401,.551,.181),35:(.32,.48,.153),
           36:(.366,.556,.221),37:(.392,.572,.183),38:(.315,.467,.246),
           39:(.316,.488,.207),40:(.424,.578,.237),41:(.89,.48,.33),42:(.951,.385,.45)}
    def __init__(self,source):
        self.atlas = image_from_atlas(source) if source else None
        self.library = {}
    def __call__(self,kind,family=0):
        if kind!=43:
            family=kind
        ident=(kind,family)
        if ident in self.library:
            return self.library[ident]
        m = bpy.data.materials.new('%02d · '%kind+self.labels[kind]+
                                   (' · '+self.labels[family] if kind==43 else ''))
        m['wl_srgb']=(1.,1.,1.)
        m['wl_kind']=kind
        m['wl_part']=0.
        rough = .43 if kind in (43,44,45) else .82 if kind in (32,46,50) else .67
        m.roughness = rough
        tint = self.dye.get(family,(1.,1.,1.))
        view = {1:(.32,.304,.165),15:(.396,.381,.357),47:(.275,.364,.144),32:(.37,.31,.24),44:(.208,.419,.265),45:(.947,.451,.482),
                46:(.554,.432,.279),50:(.322,.441,.196),52:(.476,.334,.21),54:(.941,.341,.527)}
        m.diffuse_color = tuple(c**2.2 for c in view.get(kind,tint))+(1.,)
        m.use_nodes = True
        nt=m.node_tree
        nodes=nt.nodes
        bs=nodes.get('Principled BSDF')
        bs.location=400,200
        bs.inputs['Roughness'].default_value=rough
        nodes.get('Material Output').location=720,200
        src=node(nodes,'ShaderNodeAttribute','分区着色 · GL 原值',-840,240)
        src.attribute_name='wl_color'
        color=node(nodes,'ShaderNodeVectorMath','夏色参考',-570,240)
        color.operation='MULTIPLY'
        nt.links.new(src.outputs['Color'],color.inputs[0])
        color.inputs[1].default_value=tint
        wire=color.outputs[0]
        if 33<=kind<=42 or kind==53:
            tex=node(nodes,'ShaderNodeTexImage','程序叶簇图集',-840,-50)
            tex.image=self.atlas
            test=node(nodes,'ShaderNodeMath','实机裁切阈值',-240,-380)
            test.operation='GREATER_THAN'
            nt.links.new(tex.outputs['Alpha'],test.inputs[0])
            test.inputs[1].default_value=.186 if kind==53 else .479
            nt.links.new(test.outputs[0],bs.inputs['Alpha'])
            split=node(nodes,'ShaderNodeSeparateXYZ','亮度与枝梗',-550,-80)
            nt.links.new(tex.outputs['Color'],split.inputs[0])
            dye=node(nodes,'ShaderNodeMixRGB','母枝木色',-300,135)
            dye.inputs[1].default_value=(.466,.382,.263,1.)
            nt.links.new(split.outputs[1],dye.inputs[0])
            nt.links.new(wire,dye.inputs[2])
            luminance=node(nodes,'ShaderNodeMath','叶面明度',-310,-108)
            luminance.operation='MULTIPLY_ADD'
            nt.links.new(split.outputs[0],luminance.inputs[0])
            luminance.inputs[1].default_value=1.05
            luminance.inputs[2].default_value=.303
            lit=node(nodes,'ShaderNodeVectorMath','疏密',-85,205)
            lit.operation='SCALE'
            nt.links.new(dye.outputs[0],lit.inputs[0])
            nt.links.new(luminance.outputs[0],lit.inputs['Scale'])
            wire=lit.outputs[0]
        gamma=node(nodes,'ShaderNodeGamma','预览转线性',148,210)
        gamma.inputs[1].default_value=2.2
        nt.links.new(wire,gamma.inputs[0])
        nt.links.new(gamma.outputs[0],bs.inputs['Base Color'])
        self.library[ident]=m
        return m

class Sheet:
    """Editable topology. Each mesh records a material, UV and vertex variation."""
    def __init__(self, kind, family=0):
        self.kind, self.family = kind,family
        self.p=[];self.colors=[];self.uv=[];self.part=[]
        self.faces=[];self.normals=[]
    def v(self,p,color,uv=(0.,0.),part=0.,normal=None):
        self.p.append(tuple(p))
        self.uv.append(uv)
        self.colors.append(tuple(max(0.,min(1.,x)) for x in color)+(1.,))
        self.part.append(part)
        self.normals.append((0.,0.,0.) if normal is None else tuple(unit(normal)))
        return len(self.p)-1
    def face(self,*v):
        self.faces.append(v)
    def finish(self,name,root,key,materials):
        if not self.faces:
            return
        me=bpy.data.meshes.new(name)
        me.from_pydata(self.p,[],self.faces)
        me.update()
        me.materials.append(materials(self.kind,self.family))
        me.polygons.foreach_set('use_smooth',np.ones(len(me.polygons),dtype=bool))
        indices=np.empty(len(me.loops),dtype=np.int32)
        me.loops.foreach_get('vertex_index',indices)
        layer=me.uv_layers.new(name='UVMap')
        layer.data.foreach_set('uv',np.asarray(self.uv,dtype=np.float32)[indices].ravel())
        if key:
            attribute(me,'wl_color','FLOAT_COLOR',self.colors)
            attribute(me,'wl_part','FLOAT',self.part)
        if any(n!=(0.,0.,0.) for n in self.normals):
            me.normals_split_custom_set_from_vertices(self.normals)
        if self.kind==46 and max(self.part)>.6:
            # Broken surfaces have hard arrises where the lamina has folded.
            # Sharing one smoothed normal across such an edge would light the
            # back of one flap from the front of another.
            me.set_sharp_from_angle(angle=1.03)
        me.update()
        return object_for(me,name,root,key)
    def strand(self,path,radii,sides,dye,*,grain=0.,part=0.,steps=1,tip=False,scar=0.):
        """Parallel-transport sweep with radius modulation and bark seam in metres.

        Small twigs use crossed strips after they fall below the round profile
        threshold. A reduced mesh keeps the same attachment and tip positions.
        """
        if isinstance(dye,tuple):
            dye=V(dye)
        # A fractured stalk doubles back on itself. Keep the sharp break by
        # starting a fresh section at the joint rather than twisting one ring
        # through the previous ring.
        for q in range(1,len(path)-1):
            if unit(path[q]-path[q-1]).dot(unit(path[q+1]-path[q])) < .25:
                self.strand(path[:q+1],radii[:q+1],sides,dye,grain=grain,part=part,
                            steps=steps,tip=sides>2)
                self.strand(path[q:],radii[q:],sides,dye,grain=grain,part=part,
                            steps=steps,tip=tip,scar=scar)
                return
        path=resample(path,steps)
        radii=resample(radii,steps)
        old=None
        arc=0.
        u=None
        for i,(p,r) in enumerate(zip(path,radii)):
            r=max(.00037,r)
            back=path[max(0,i-1)]
            front=path[min(len(path)-1,i+1)]
            axis=unit(front-back)
            arc+=(p-back).length
            if u is None:
                u=unit(axis.cross(Y if abs(axis.z)>.85 else Z))
            else:
                u=unit(u-u.dot(axis)*axis,axis.orthogonal())
            v=axis.cross(u)
            frac=i/(len(path)-1)
            paint=dye(frac,p) if callable(dye) else dye
            organ=radii[len(radii)//2] if self.kind==32 else part
            if sides<3:
                layers=[]
                for tangent in (u,v)[:sides]:
                    normal=tangent.cross(axis)
                    layers.append([self.v(p+sgn*r*tangent,paint,(arc,(sgn+1)*r),
                                         organ,normal+tangent*.54*sgn) for sgn in (-1,1)])
                    if old is not None:
                        a,b=old[len(layers)-1];c,d=layers[-1]
                        self.face(a,b,d,c)
                old=layers
                continue
            row=[]
            slope=(radii[max(0,i-1)]-radii[min(len(path)-1,i+1)])/max(.001,(front-back).length)
            for j in range(sides+1):
                a=tau*(j%sides)/sides
                direction=u*cos(a)+v*sin(a)
                fluting=grain*(.039*sin(3*a+.63*arc)+.031*cos(5*a-.27*arc)+
                              .017*sin(8*a+.23*arc)+.011*cos(11*a+.39*arc))
                root=grain*exp(-max(0.,p.z)*2.13)*max(0.,cos(6*a+sin(3*a)))**4
                wrinkle=fluting+.206*root
                n=unit(direction+axis*slope) if grain==0. else None
                collar=paint*(1.+1.54*fluting-.13*root)
                row.append(self.v(p+direction*(r*(1+wrinkle)),collar,
                                  (arc,j*tau*radii[0]/sides),organ,n))
                if j and old is not None:
                    self.face(old[j-1],old[j],row[j],row[j-1])
            old=row
        if tip and sides>2:
            for j in range(sides):
                uvs=[(.5+.5*cos(k*tau/sides),.5+.5*sin(k*tau/sides)) for k in (j,j+1)]
                raw=paint.lerp(V((.682,.501,.308)),scar)
                a=self.v(self.p[old[j]],raw,uvs[0],organ,axis)
                b=self.v(self.p[old[j+1]],raw,uvs[1],organ,axis)
                c=self.v(path[-1],raw*.713,(.5,.5),organ,axis)
                self.face(a,b,c)

def display(asset,tag,p,root):
    copy=bpy.data.objects.new(tag,None)
    copy.instance_type='COLLECTION'
    copy.instance_collection=asset
    copy.empty_display_size=.15
    copy.location=p
    root.objects.link(copy)
    return copy
