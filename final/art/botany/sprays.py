"""Geometry Nodes instancer for tip clusters and winter forks.

Each point carries the attachment, orientation, scale, bent lighting normal and a
seasonal identity. Move a point or edit the shared UV template in the master.
The graph realizes the result before the common WLX exporter reads it.
"""
from collections import defaultdict
from math import pi,sin,cos
from mathutils import Matrix,Vector
import bpy
from atelier import Sheet,attribute,node,object_for,unit,V,X,Y,Z

class Nursery:
    def __init__(self,templates,materials):
        self.root,self.materials=templates,materials
        self.groups={}

    def template(self,kind,tile,profile):
        key=kind,tile,profile
        if key in self.groups:
            return self.groups[key]
        blade=Sheet(kind)
        # Each drawing starts at the branch, with the flexible end towards +Y.
        # Curved profiles split direct lighting across the middle of the spray.
        label=f'{kind}.{tile} · {profile}'
        options={'flat':(1,1,0.,0.),'sway':(2,1,.106,0.),'curl':(3,1,.11,0.),
                 'drape':(5,1,.096,0.),'cupped':(2,2,.096,.092),'cypress':(2,2,.044,.06),
                 'whorl':(2,2,.193,.158),'tuft':(2,1,.178,0.)}
        # A six-sided domed cap keeps a rounded leaf outline even at
        # grazing incidence. A tapering willow strip uses a separate
        # normal scale driven by the lateral reach of this actual branch.
        if profile=='awning':
            # On the old camphors, mature sprays overlap like shelves on
            # either side of the fork. Hand-trim a shallow, asymmetric lip.
            bend=.094+.013*cos(tile*1.71)
            blade.v(V((.043*sin(tile),.371+.049*sin(tile),bend)),V((1,1,1)),
                    (1.+(tile%4+.51)*.25,(tile//4+.391)*.25))
            contour=((.228,.033),(.793,.084),(.986,.409),(.784,.934),(.327,.966),(.018,.592))
            for i,(s,t) in enumerate(contour):
                u=s-.5
                pos=V((u*1.011+.059*sin(t*4.94+tile),t+.097*u,
                       .049*sin(tile+i*1.714)-.11*t*t+.067*u))
                uv=(1.+(tile%4+s)*.25,(tile//4+t)*.25)
                blade.v(pos,V((1,1,1)),uv)
            for j in range(6):
                blade.face(0,j+1,(j+1)%6+1)
            rows,cols,rise,curl=-1,0,0.,0.
        elif profile=='fold':
            # Broad side of a shallow forked branch. Split the upper and
            # lower tiers at the shoulders, keeping the full atlas mapping.
            contour=((.287,.038),(.761,.063),(.982,.537),(.693,.947),(.221,.911),(.023,.465))
            for i,(s,t) in enumerate(contour):
                arch=.091 if i in (2,5) else -.057
                u=s-.5
                pos=V((u+.077*sin(4.317*t),t+.073*u,
                       arch+.057*cos(.817*tile+1.841*i)+.037*u))
                uv=(1.+(tile%4+s)*.25,(tile//4+t)*.25)
                blade.v(pos,V((1,1,1)),uv)
            blade.face(0,1,2)
            blade.face(0,2,5)
            blade.face(5,2,3)
            blade.face(5,3,4)
            rows,cols,rise,curl=-1,0,0.,0.
        elif profile=='round':
            blade.v(V((.024*sin(tile),.484,.176+.039*cos(2.238*tile))),V((1,1,1)),(1.+(tile%4+.5)*.25,(tile//4+.5)*.25))
            contour=((.238,.059),(.778,.071),(.988,.481),(.726,.932),(.281,.951),(.012,.543))
            for i,(s,t) in enumerate(contour):
                pos=V(((s-.5)*1.063,t+.087*(s-.5),.066*sin(2.21*i+tile)))
                uv=(1.+(tile%4+s)*.25,(tile//4+t)*.25)
                blade.v(pos,V((1,1,1)),uv)
            for j in range(6):
                blade.face(0,j+1,(j+1)%6+1)
            rows,cols,rise,curl=-1,0,0.,0.
        elif profile=='pendant':
            rows,cols,rise,curl=6,1,0.,0.
        else:
            rows,cols,rise,curl=options[profile]
        for j in range(rows+1):
            t=j/rows
            for i in range(cols+1):
                s=i/cols
                side=s-.5
                # Mature shoots broaden at the centre and narrow again at
                # the tip. Vary the two shoulders, even on the two-triangle
                # distant mesh. No large rectangle survives in profile.
                willow=tile in (4,5)
                sharp=tile in (6,7)
                root=.643 if sharp else .721 if willow else .851
                tip=.452 if sharp else .597 if willow else .785
                arc=sin(pi*t)
                width=(1.-t)*root+t*tip+arc*(.424 if sharp else .37 if willow else .31)
                if rows==1:
                    width+=.237
                sweep=.073*t*sin(tile*.941)+.09*arc
                pos=V((side*width+sweep,t+.127*side*(t-.338),rise*arc-4*curl*side*side))
                if profile=='pendant':
                    pos.z=1.-(1.-t)**4-t
                    pos.x+=.061*sin(2.*pi*t)
                    pos.y=t+.03*side*t
                if profile in ('drape','curl','sway'):
                    pos.x+=.089*arc-.066*sin(2*pi*t)
                # Second repeat of the same atlas enables the fine outline
                # in GL. This also works in Blender's regular Repeat mode.
                uv=(1.+(tile%4+.009+.982*s)*.25,(tile//4+.006+.987*t)*.25)
                n=blade.v(pos,V((1,1,1)),uv)
                if i and j:
                    blade.face(n-cols-2,n-cols-1,n,n-1)
        source=blade.finish(label,self.root,None,self.materials)
        source['seed']='UV in the same 16-cell coverage atlas used by plantDepth().'
        group=bpy.data.node_groups.new('叶簇 · '+label,'GeometryNodeTree')
        group.is_modifier=True
        sockets=group.interface
        sockets.new_socket(name='锚点',in_out='INPUT',socket_type='NodeSocketGeometry')
        sockets.new_socket(name='出枝',in_out='OUTPUT',socket_type='NodeSocketGeometry')
        size=sockets.new_socket(name='叶簇尺度',in_out='INPUT',socket_type='NodeSocketFloat')
        size.default_value=1.
        size.min_value=.28
        size.max_value=1.84
        graph=group.nodes
        connect=group.links.new
        def named(name,text,x,y):
            att=node(graph,'GeometryNodeInputNamedAttribute',text,x,y)
            att.data_type='FLOAT_VECTOR'
            att.inputs['Name'].default_value=name
            return att.outputs['Attribute']
        inp=node(graph,'NodeGroupInput','分叉锚点',-920,240)
        output=node(graph,'NodeGroupOutput','求值网格',904,230)
        proto=node(graph,'GeometryNodeObjectInfo','叶簇原型',-727,68)
        proto.inputs['Object'].default_value=source
        proto.inputs['As Instance'].default_value=True
        scale=node(graph,'ShaderNodeVectorMath','局部尺度',-445,-297)
        scale.operation='SCALE'
        connect(named('spray_size','展幅与长度',-734,-375),scale.inputs[0])
        connect(inp.outputs[1],scale.inputs['Scale'])
        inst=node(graph,'GeometryNodeInstanceOnPoints','依枝梢定向',-185,230)
        connect(inp.outputs[0],inst.inputs['Points'])
        connect(proto.outputs['Geometry'],inst.inputs['Instance'])
        connect(named('spray_turn','局部转角',-431,-73),inst.inputs['Rotation'])
        connect(scale.outputs[0],inst.inputs['Scale'])
        real=node(graph,'GeometryNodeRealizeInstances','传递色彩与物候',54,230)
        connect(inst.outputs[0],real.inputs[0])
        # A folded spray receives a shared outward normal from the parent
        # crown and retains some of its own curvature in the light.
        geo=node(graph,'GeometryNodeInputNormal','局部褶面',-138,-261)
        mix=node(graph,'ShaderNodeVectorMath','冠层散射',72,-185)
        mix.operation='ADD'
        connect(geo.outputs[0],mix.inputs[0])
        connect(named('spray_out','冠层法线',-147,-396),mix.inputs[1])
        normal=node(graph,'ShaderNodeVectorMath','单位法线',287,-174)
        normal.operation='NORMALIZE'
        connect(mix.outputs[0],normal.inputs[0])
        setNormal=node(graph,'GeometryNodeSetMeshNormal','叶片向光',609,230)
        setNormal.mode='FREE';setNormal.domain='POINT'
        connect(real.outputs[0],setNormal.inputs['Mesh'])
        connect(normal.outputs[0],setNormal.inputs['Custom Normal'])
        connect(setNormal.outputs[0],output.inputs[0])
        self.groups[key]=group
        return group

class Sprays:
    def __init__(self,library):
        self.library=library
        self.points=defaultdict(list)

    def spray(self,kind,tile,profile,start,end,across,up,color,identity):
        axis=end-start
        d=unit(axis)
        spread=unit(across-d.dot(across)*d,d.orthogonal())
        normal=spread.cross(d)
        cap=unit(up)
        if normal.dot(cap)<0:
            spread=-spread
            normal=-normal
        turn=Matrix((spread,d,normal)).transposed().to_euler()
        # Expose a little of the volumetric envelope instead of lighting a
        # whole twig as if all leaves lay in one vertical plane.
        size=V((across.length,axis.length,min(axis.length,1.6*across.length)))
        if profile=='round':
            depth=.781+.337*sin(2.418*start.z+1.957*start.x-1.37*start.y+3.738*identity)
            size.z*=depth
        if profile=='pendant':
            reach=max(.059,Vector((axis.x,axis.y,0.)).length)
            # A short shoot cannot rise above the carrying fork and fold
            # back through itself. Limit the initial vertical derivative.
            size.z=min(.973*reach,.291*abs(axis.z)*axis.length/reach)
        reach=unit(cap+.119*normal)
        tone=tuple(max(.0,min(1.,v)) for v in color)+(1.,)
        self.points[kind,tile,profile].append((tuple(start),tuple(size),tuple(turn),
                                             tuple(1.931*reach),tone,identity))

    def finish(self,root,key):
        for (kind,tile,profile),entries in sorted(self.points.items()):
            name=key+f' · {kind}/{tile} · {profile}'
            coords,size,turn,cap,color,part=zip(*entries)
            me=bpy.data.meshes.new(name)
            me.from_pydata(coords,[],[])
            me.update()
            attribute(me,'spray_turn','FLOAT_VECTOR',turn)
            attribute(me,'spray_size','FLOAT_VECTOR',size)
            attribute(me,'spray_out','FLOAT_VECTOR',cap)
            attribute(me,'wl_color','FLOAT_COLOR',color)
            attribute(me,'wl_part','FLOAT',part)
            obj=object_for(me,name,root,key)
            modifier=obj.modifiers.new('末梢分叶 · 保留方向和物候','NODES')
            modifier.node_group=self.library.template(kind,tile,profile)
