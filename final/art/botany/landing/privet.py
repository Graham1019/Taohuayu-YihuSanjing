"""Hand-tended waterside privet, local metres. Derived from branch tips.

Run in factory-startup Blender, never on an existing master. All levels
share shoots, individual pigments and the same organ identities.
"""
import sys
from pathlib import Path
from math import pi, sin, cos
from random import Random

import bpy

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from atelier import Sheet, Materials, V, X, Y, Z, unit, orient, gold, collection, ip, clear_browser_history


def blade(mesh, lod, start, axis, L, phase, youth, seed):
    r=Random(seed).uniform
    side=unit(Z.cross(axis),Y)
    top=axis.cross(side)
    side=unit(side+top*r(-.74,.74))
    top=axis.cross(side)
    arch=r(-.041,.116)*L
    cup=r(.017,.048)*L
    lean=r(-.048,.049)*L
    length=L*r(.89,1.09)
    half=min(.00903,max(.0049,r(.145,.226)*length))
    value=.84+.15*youth+r(-.17,.08)
    dye=V((.612+r(-.087,.079)+.206*youth,.868+.048*youth,.989-.173*youth))*value
    dye*=.823+.177*min(1.,(start.z+.4*start.xy.length)/.72)
    if r(0,1)<.019:
        dye=V((.928,.676,.543))*value
    # Flutter vanishes at the attachment and increases towards the tip.
    # Width grows beyond the mid-point. Carry the V-shaped central fold.
    def at(u,v,w=0.):
        t=4*u*(1.-u)
        p=start+axis*(length*u)+side*(t*lean+v*half*w)+top*(t*arch+cup*abs(v)*w)
        n=top-axis*(4.*arch/length*(1.-2*u))-side*(v*cup/half)
        return mesh.v(p,dye*(.857+.126*u+.034*abs(v)),(u,.5+.5*v),phase,n)
    base=at(0.,0.)
    end=at(1.,0.)
    if lod==2:
        a,b=at(.548,-1,1.278),at(.548,1,1.278)
        mesh.face(base,a,end)
        mesh.face(base,end,b)
        return
    if lod==1:
        rows=[(.391,.945),(.812,.827)]
        last=None
        for u,w in rows:
            a,b=at(u,-1.,w),at(u,1.,w)
            if last is None:
                mesh.face(base,a,b)
            else:
                mesh.face(last[0],a,b,last[1])
            last=a,b
        mesh.face(a,end,b)
        return
    last=None
    for u,w in ((.084,.091),(.294,.621),(.609,1.),(.859,.822),(.961,.397)):
        row=[at(u,q,w) for q in (-1.,0.,1.)]
        for j in range(2):
            if last is None:
                mesh.face(base,row[j],row[j+1])
            else:
                mesh.face(last[j],row[j],row[j+1],last[j+1])
        last=row
    mesh.face(row[0],end,row[1])
    mesh.face(row[1],end,row[2])



def sprig(mesh,foot,path,angle,amp,seed):
    """Reduce a subpixel spray to a pair of leaves in its true bud plane."""
    right=unit(path.cross(Z),X)
    direction=unit(path)
    axis=right*cos(angle)+unit(direction.cross(right))*sin(angle)
    for side in (-1.,1.):
        along=path*(.836+.202*(seed%7)/6.)+amp*axis*side*.314
        transverse=unit(Z.cross(along),right)
        up=unit(along.cross(transverse),Z)
        dye=V((.526,.698,.692))*(.89+.045*((seed+int(side))%5))
        phase=7.+((seed*353+int(side)*197)%4903+.5)/4903.
        def end(u,v):
            p=foot+along*u+transverse*(v*amp*.151)
            return mesh.v(p,dye,(u,.5+.5*v),phase,up-transverse*(.171*v))
        b=end(0.,0.)
        a=end(.58,-1.)
        c=end(.58,1.)
        t=end(1.,0.)
        mesh.face(b,a,t)
        mesh.face(b,t,c)


def shoot(wood, leaves, lod, foot, bearing, seed):
    rng=Random(seed)
    r=rng.uniform
    pairs=rng.choice((3,4,4,5,5))
    direction=unit(bearing+Z*r(-.12,.27))
    axle=unit(direction.cross(Y if abs(direction.z)>.7 else Z))
    transverse=direction.cross(axle)
    run=r(.012,.022)
    angle=r(0,pi)
    size=r(.033,.056)
    p=foot
    path=[foot]
    if lod>=3:
        sprig(leaves,foot,direction*(run*pairs+.021),angle,.094,seed)
        return
    for i in range(pairs):
        age=i/(pairs-1)
        p=p+direction*(run*(1.52-.72*age))+axle*r(-.003,.003)
        path.append(p)
        direction=unit(direction+Z*.075+transverse*r(-.098,.098))
        angle+=pi*.5+r(-.23,.21)
        radial=axle*cos(angle)+transverse*sin(angle)
        for face in (-1,1):
            if rng.random() < .07*(1-age):
                continue
            growth=radial*face+direction*r(.16+.57*age,.72+.69*age)
            growth+=Z*r(-.12,.49)
            growth.z=max(-.41,growth.z)
            blade(leaves,lod,p,unit(growth),size*(1-.266*age**3),
                  7.+r(.001,.999),age**3,rng.getrandbits(32))
    widths=[.0017-.00117*i/pairs for i in range(pairs+1)]
    wood.strand(path,widths,(3,2,1)[lod],(.412,.364,.193),tip=True)

def spray(wood, leaves, lod, foot, direction, length, seed):
    rng=Random(seed)
    r=rng.uniform
    upright=unit(direction+Z*r(.18,.75))
    across=unit(direction.cross(Z),X)
    p=foot+unit(direction*1.17+upright*.61+across*r(-.23,.23))*length*.41
    q=p+unit(upright+across*r(-.43,.43))*length*.332
    s=q+unit(upright+Z*.27+across*r(-.14,.14))*length*.258
    if lod==4:
        sprig(leaves,foot,s-foot+upright*.074,seed*gold,.166,seed)
        return
    dye=V((.424,.352,.267))*r(.81,1.12)
    wood.strand([foot,p,q,s],[.0041,.0032,.0025,.0017],
                (4,3,2,1)[lod],dye,steps=2 if lod==0 else 1,tip=True,scar=.22)
    sign=rng.choice((1,-1))
    for j,(pos,side) in enumerate(((p,sign),(q,-sign),(s,0))):
        v=unit(upright*r(.44,1.04)+across*(side*r(.47,1.27))+Z*r(-.39,.45))
        shoot(wood,leaves,lod,pos,v,seed*77+j)
    if seed%4==0 or seed%5==2:
        shoot(wood,leaves,lod,p,unit(upright*.49-across*sign+.22*Z),seed*77+3)


# Uneven old scaffold, opening over the path. Three stools are exposed
# through the base. Higher regrowth on the sheltered NE shoulder.
CROWNS=[
    # azimuth, reach, height, tangential bend, number of retained laterals
    (.24,.314,.422,+.071,7), (.97,.297,.377,-.03,8),
    (1.48,.283,.568,+.054,8), (1.92,.347,.402,.103,7),
    (2.48,.288,.496,-.047,7), (2.89,.391,.313,.076,7),
    (3.38,.327,.473,-.084,8), (3.96,.246,.568,-.038,7),
    (4.56,.342,.358,+.067,8), (5.19,.294,.413,-.109,6),
    (5.91,.317,.419,.062,7), (.61,.147,.569,-.089,7),
    (1.81,.154,.483,.068,6), (3.29,.098,.606,-.045,7),
    (4.82,.125,.533,.029,6), (5.64,.117,.488,.092,7)
]


def stool(wood, leaves, lod, serial, spec):
    angle,reach,height,sweep,count=spec
    rng=Random(71713+serial)
    r=rng.uniform
    d=orient(angle)
    side=Z.cross(d)
    heel=orient(round(angle*3/(2*pi))*2*pi/3)*.062+side*r(-.023,.023)
    knee=heel+d*r(.032,.139)+Z*height*.203
    neck=knee.lerp(d*reach+Z*height,.439)+side*sweep*.67
    head=d*reach+Z*height
    foot=heel-Z*.126
    trunk=[foot,heel,knee,neck,head+side*sweep*.416]
    radii=[.021,.016,.011,.0081,.0051]
    # Use original nodes to support side branches on each level.
    poly=trunk[:3]
    thickness=radii[:3]
    for i in range(count):
        t=(i+1)/count
        p=ip(trunk[2:],t)
        poly.append(p)
        thickness.append(ip(radii[2:],t))
        out=orient(angle+i*gold+r(-.3,.3))
        outward=unit(d*(.216 if reach<.2 else .717)+out*r(.603,1.06)+Z*(.23+t*.533))
        length=r(.113,.201)
        spray(wood,leaves,lod,p,outward,length,54731+serial*100+i)
    # Keep a small clipped end just beyond the final living shoot.
    poly.append(head+unit(head-neck)*r(.017,.028)+side*sweep*.416)
    thickness.append(.0042)
    # The base of an older plant darkens under its own spread.
    wood.strand(poly,thickness,(7,5,3,2,1)[lod],(.378,.331,.247),
                grain=.35,steps=3 if lod==0 else 2 if lod==1 else 1,tip=True,scar=.73)


# Each plant gets an independent scaffold. Only the path-facing shrub
# carries the full count. Prune the other three at different shoulders.
SHRUBS=[
    ('privet','栏边 / 晚梢',(),1.,1.,0.,.0),
    ('privet-low','石边 / 横展',(0,3,6,9,12),1.14,.897,.18,.066),
    ('privet-side','里侧 / 丛生',(2,4,8,14),1.12,1.07,.76,-.11),
    ('privet-pier','桥东 / 较老',(1,10),1.207,.893,-.26,.113),
    ('privet-bank','树隙 / 偏冠',(3,9,12),1.057,1.21,.3,-.067)
]


def grow(lod,index):
    wood,leaves=Sheet(32),Sheet(43,39)
    tag,name,omit,width,height,rotation,shear=SHRUBS[index]
    for i,(a,w,h,b,n) in enumerate(CROWNS):
        if i in omit:
            continue
        a+=rotation
        spec=a,w*width,h*height+cos(a)*shear,b,n
        stool(wood,leaves,lod,i+index*137,spec)
    return wood,leaves


def build(dst):
    dst=dst.resolve()
    if dst.exists():
        raise FileExistsError(dst)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name='曲院 · 杉下绿篱'
    scene.unit_settings.system='METRIC'
    scene['axis']='E N U in metres. Planting scale 0.82812613.'
    scene['study']='小叶女贞形态参考，现场树种与修剪史未定。不同档共用同一芽点，每次显示一档。'
    mats=Materials(None)
    for index,(tag,label,*_) in enumerate(SHRUBS):
        family=collection(f'{index+1:02d} · {label}')
        for lod in range(5):
            c=collection(f'{label} L{lod}',family)
            if lod or index:
                c.hide_render=True
                root=bpy.context.view_layer.layer_collection
                root.children[family.name].children[c.name].hide_viewport=True
            wood,leaves=grow(lod,index)
            key=f'qy-{tag}-{lod}'
            for mesh,name in [(wood,'萌枝 / 剪桩'),(leaves,'交互对生 / 革质叶')]:
                mesh.finish(name,c,key,mats)
                print('FORM',key,name,len(mesh.p),len(mesh.faces),len(set(mesh.part)))
    rig=collection('06 · 检视')
    lens=bpy.data.cameras.new('溪侧')
    lens.type='ORTHO'
    lens.ortho_scale=1.41
    cam=bpy.data.objects.new('溪侧',lens)
    rig.objects.link(cam)
    cam.location=(-2.2,-1.2,1.72)
    cam.rotation_euler=(V((0.,0.,.38))-cam.location).to_track_quat('-Z','Y').to_euler()
    scene.camera=cam
    light=bpy.data.lights.new('疏影',type='SUN')
    sun=bpy.data.objects.new('疏影',light)
    rig.objects.link(sun)
    light.energy=2.9
    light.angle=.072
    sun.rotation_euler=(.393,-.63,-.2)
    scene.world=bpy.data.worlds.new('天光')
    scene.world.color=(.37,.46,.58)
    scene.render.resolution_x=1024
    scene.render.resolution_y=832
    scene.render.resolution_percentage=100
    scene.render.engine='CYCLES'
    scene.cycles.samples=12
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_location=(0.,0.,.39)
            view.region_3d.view_distance=1.14
            view.region_3d.view_rotation=cam.rotation_euler.to_quaternion()
            view.shading.color_type='MATERIAL'
            view.shading.show_cavity=True
            view.overlay.show_extras=False
            view.overlay.show_floor=False
    clear_browser_history()
    bpy.ops.wm.save_as_mainfile(filepath=str(dst),compress=True)


if __name__=='__main__':
    build(Path(sys.argv[sys.argv.index('--')+1]))
