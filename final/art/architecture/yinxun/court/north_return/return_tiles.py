"""Fit the lower north return, using the existing 39 bearings. Run in Blender."""
import sys,hashlib
from pathlib import Path
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART/'yinxun'/'court'),str(ART/'yinxun'),str(ART)]
from math import cos,sin,pi
from random import Random
from dataclasses import replace
from collections import defaultdict
from contextlib import contextmanager
import bpy
from mathutils import Matrix
from woodshop import X,Y,Z,V,Stock,TILE,Bay,dist
from fitting import pieces,cut,tint_range
from registration import LOWER,STAGE
from tiling import Plane
from stamp import reset_browser_directory
import east_tiles,press,panel_samples

SOURCE='a4af79e56ef673e487d73ffaec26face3a460a3c1ea75e0be6ab0a969b9af98e'
OLD='下檐 · 北瓦 · '
PITCH=LOWER['width']/20.
# Work in the east mould frame, then turn the actual meshes as a unit.
# X points out of the eave, Y increases to the viewer's right (-local east).
TURN=Matrix(((0.,-1.,0.),(1.,0.,0.),(0.,0.,1.)))
FRAME=TURN.transposed()
AX=press.AXIS
ROOF=Plane(Bay((LOWER['eave']-STAGE)*Z,Y),LOWER['width'],LOWER['depth'],
           *LOWER['top'],LOWER['summit']-LOWER['eave'],LOWER['sweep'],
           pitch_a=.487,heel=2.39)

def check(ok,note):
    if not ok:raise ValueError(note)

def original(path):
    """Also accept the same verified east master rebuilt from the first round."""
    sha=hashlib.sha256(path.read_bytes()).hexdigest()
    if sha==SOURCE:return True
    import numpy as np
    import json
    from verify_court import read
    root=path.parent
    expected={
        'qy-d':'f1ea1bc46d7f126c30c50df02ec87369f0e99355a9f7264005833011c934681c',
        'qy-f':'4504793ef5762a231d2ff1c1a8c49e22867d5318f8e393cdfa898f19d50aa2f9',
        'qy-m':'82413018b8f22d460b9e461e02614799316ac7e02295ca323bc1789c4432bcfb',
        'qy-s':'b06f38b198debb1d56b1fb17f2846efbad363c9b0545a2284c55a863c270ae4d'}
    for name in expected:
        f=root/'wlx/architecture'/(name+'.wlx')
        if not f.is_file():return False
        with np.load(f,allow_pickle=False) as src:
            if json.loads(str(src['meta']))['sha256']!=sha:return False
    _,_,checks=read(root,'qy')
    return all(checks[n]['sha256']==v for n,v in expected.items())

def recover():
    """Read the old 14-point rings and the centre GN pitch, not a new beam line."""
    def datum(ob,p):
        points=[FRAME@(ob.matrix_world@v.co) for v in p.points[14:28]]
        axis=sum(points,V())/14
        return axis-AX*.014,(points[0]-axis).length
    src=bpy.data.objects[OLD+'M']
    seats={}
    for p in pieces(src):
        if len(p.points)==42:
            i=round(-p.c.x/PITCH)
            seats[i]=datum(src,p)
    for layer in 'MF':
        bank=bpy.data.objects[OLD+'筒瓦当 · '+layer]
        line=next(n for n in bank.modifiers[0].node_group.nodes if n.bl_idname=='GeometryNodeMeshLine')
        check(line.inputs['Count'].default_value==13 and
              (line.inputs['Offset'].default_value+X*PITCH).length<.000001 and
              line.inputs['Start Location'].default_value.length<.000001,'GN spacing')
        if layer=='M':
            c,r=datum(bank,next(pieces(bank)))
            for i in range(-6,7):seats[i]=(c+(i+6)*Y*PITCH,r)
    check(sorted(seats)==list(range(-19,20)),'Bearing count')
    for i,(c,r) in seats.items():
        delta=c-ROOF.at(i*PITCH,0.)
        check(abs(delta.y)<.000002 and abs(delta.z-.002)<.000002 and
              abs(delta.x-.067)<.00301 and .074<r<.080,'Different roof curve')
    return seats

def unpin():
    for layer in 'MF':bpy.data.objects.remove(bpy.data.objects[OLD+'筒瓦当 · '+layer],do_unlink=True)
    for layer,count in (('M',26),('D',39+38),('F',421+38+26)):
        ob=bpy.data.objects[OLD+layer]
        cut(ob,lambda p: ob.data.materials[p.faces[0].material_index]['wl_kind']==TILE,count)

@contextmanager
def north_mould():
    """Temporarily register the reusable east plate and bead to this pitch."""
    template,step=east_tiles.ROOF,press.PITCH
    try:
        east_tiles.ROOF=ROOF
        press.PITCH=PITCH
        yield
    finally:
        east_tiles.ROOF=template
        press.PITCH=step

def tag(mat,part):
    return replace(mat,name=f'北 · {part} '+mat.name.split(' ',3)[-1],part=float(part))

class North:
    def __init__(self):
        ob=bpy.data.objects[OLD+'M']
        self.root=ob.parent
        self.layers={k:bpy.data.objects['下檐 · 北转角 · '+k].users_collection[0] for k in 'MDF'}
        self.stocks=defaultdict(Stock)
    def add(self,key,level):
        return self.stocks[key,level]
    def build(self,key,level,part):
        b=self.stocks[key,level]
        b.slots={tag(m,part):i for m,i in b.slots.items()}
        lo,hi=zip(*((min(v),max(v)) for v in zip(*b.vertices)))
        ob=b.build('北返 · '+key+' · '+level,'qy-'+level.lower(),self.layers[level],
                   base=.5*(V(lo)+V(hi)),angle=88. if level=='F' else 42.)
        ob.parent=self.root
        return ob
    def finish(self):
        plate=self.build('下檐 · 滴水','D',539)
        bpy.context.view_layer.update()
        # Discard the guide bead from the old template.
        # The east bead is attached to the original 26-point plate. Refine
        # its lighting support only after all the bead roots have been read.
        del self.stocks['下檐 · 滴水下沿','F']
        edge=self.add('下檐 · 滴水下沿','F')
        for p in pieces(plate):
            check(len(p.points)==26,'Plate template')
            press.bead(edge,p,plate)
        panel_samples.front(plate)
        seals=self.build('下檐 · 瓦当','M',539)
        objects=[plate,seals,self.build('下檐 · 滴水下沿','F',539),
                 self.build('下檐 · 勾头收口','F',539),
                 self.build('下檐 · 筒瓦','D',537),self.build('下檐 · 板瓦','D',538)]
        for ob in objects:
            ob.data.transform(TURN.to_4x4())
            ob.location=TURN@ob.location
            ob.data.update()
        bpy.context.view_layer.update()
        # Retain the original mixed mesh with a polygonal cap so Blender's
        # tangent generation on the untouched timber is byte-identical.
        base=bpy.data.objects[OLD+'M']
        attr=base.data.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
        attr.data.foreach_set('color',[1.]*(4*len(base.data.vertices)))
        selected=bpy.context.selected_objects[:]
        active=bpy.context.view_layer.objects.active
        bpy.ops.object.select_all(action='DESELECT')
        base.select_set(True);seals.select_set(True)
        bpy.context.view_layer.objects.active=base
        bpy.ops.object.join()
        base.select_set(False)
        for ob in selected:ob.select_set(True)
        bpy.context.view_layer.objects.active=active
        bpy.context.view_layer.update()

class Impression:
    def chart(self,p):
        q=p-self.p0
        return (self.st[0]+self.u.dot(q),self.st[1]+self.v.dot(q))

def cast(work,i,c,r):
    """Match the east 24 mm bearing and slope; use this wing's measured radius."""
    rng=Random(597327+7741*i)
    s=Impression()
    s.i=i;s.c=c;s.front=c+AX*.024;s.r=r
    s.mat=rng.choice(east_tiles.CLAY)
    s.st=(rng.uniform(-1.,1.),rng.uniform(-.31,.31))
    s.angle=rng.uniform(-.12,.12)
    disc=work.add('下檐 · 瓦当','M')
    start=len(disc.vertices)
    count=36 if i<=-12 else 28 if i<=-3 else 24
    disc.spindle(c,((-.069,.978*r),(.014,r),(.021,r*.956),(.024,r*.89)),
                 s.mat,axis=AX,count=count,tex=s.st,angle=s.angle,caps=2)
    tint_range(disc,start,lambda p:.978+min(.022,(p.z-c.z)*.64))
    s.p0=disc.vertices[-count]
    s.u=(disc.vertices[1-count]-s.p0).normalized()
    s.v=AX.cross(s.u)
    for j in range(len(disc.uv)-2*count,len(disc.uv),2):
        disc.uv[j]+=s.st[0]
        disc.uv[j+1]+=s.st[1]
    edge=work.add('下檐 · 勾头收口','F')
    # Reuse the east stamp. The outside of the near return is the closest
    # in the corner view; set only the angular sample budget accordingly.
    s.i=1 if i<=-12 else 10 if i<0 else 19
    press.bevel(edge,s,rng)
    s.i=i
    press.flower(edge,s,rng)

def position(y,u,h):
    t=u/ROOF.run
    p=ROOF.at(y,t)
    slope=(ROOF.at(y,t+.0001)-ROOF.at(y,t-.0001)).normalized()
    return p+V((slope.z,0.,-slope.x))*h

def course(work,i,r=None,c=None):
    """Lap the continuous roll and tuck its last angled cut beneath the hip."""
    roll=r is not None
    rng=Random((826383 if roll else 143591)+2053*i)
    y=(i if roll else i+.5)*PITCH
    width=r if roll else .063
    low=rng.uniform(-.062,-.056) if roll else -.056
    end=lambda q:ROOF.run*min(.85,ROOF.clip(abs(q)))
    high=end(y)
    pitch=.132 if roll else .210
    count=max(1,round((high-low)/pitch))
    stock=work.add('下檐 · '+('筒瓦' if roll else '板瓦'),'D')
    palette=east_tiles.CROWN if roll else east_tiles.BOTTOM
    primary=rng.choice(palette)
    stations=[(low,0.)]
    mats=[]
    if roll:
        stations.extend(((low+.004,0.),(low+.009,0.)))
        mats.extend((palette[0],primary))
    elif abs(i+.5)>13:
        # Curl the outer troughs clear of each rising shoulder
        # before they reach the original faceted north bedding.
        stations.append((-.012,0.))
        mats.append(primary)
    for j in range(1,count):
        u=low+(high-low)*j/count+rng.uniform(-.014,.014)
        if j==count-1:
            u=min(u,end(abs(y)+width+.013)-.028)
        h=rng.uniform(.009,.013) if roll else rng.uniform(.006,.009)
        pigment=primary if rng.random()<.54 else rng.choice(palette)
        stations.append((u-.003,rng.uniform(-.0009,.0011)))
        mats.append(pigment)
        if i<0 and (roll or i<=-9):
            stations.append((u+.001,.78*h))
            mats.append(palette[0])
        stations.append((u+.006,h))
        mats.append(pigment)
    stations.append((high,0.))
    mats.append(primary)
    n=(20 if i<=-12 else 16 if i<=-5 else 12) if roll else 4
    v0=rng.uniform(-1.63,1.27)
    rows=[]
    for j,(u,bump) in enumerate(stations):
        row=[]
        for k in range(n+1):
            if roll:
                a=pi*k/n
                off=-(width+bump)*cos(a)
                lift=.995*(width+bump)*sin(a)-.0035
            else:
                t=k/2.-1.
                off=t*width
                lift=.014+.017*t*t+bump
            run=u if u!=high else end(y+off)+.006
            q=position(y+off,run,lift)
            if j<3 and roll:
                # Follow the matched barrel through the first shingled
                # shoulder. Its root is below the gauge, well inside the
                # M casting, then rises over the first 8 mm of this roll.
                seat=(.019,.0225,.027)[j]
                ratio=(.954,1.026,1.047)[j]
                q=c-seat*AX+(Y*(-cos(a))+press.UP*sin(a))*(width*ratio)
            if j==0 and not roll:
                # Curl into the solid top of the drip. No exposed paper edge.
                q=ROOF.at(y,0.)+X*(-u)+Y*off-Z*.001
            row.append(q)
        rows.append(row)
    uv=[]
    lengths=[list(dist(line)) for line in zip(*rows)]
    # A common transverse datum prevents the accumulated length of
    # opposing sides from skewing the glaze bands. Only the hip cut
    # has its own varying run through the final section.
    arc=[sum(g)/len(g) for g in zip(*lengths)]
    for j,row in enumerate(rows):
        across=[(k-n*.5)*pi*(width+.005)/n for k in range(n+1)] if roll else list(dist(rows[min(j,len(rows)-2)]))
        def u_for(k):
            return arc[j] if j+1<len(rows) else arc[j-1]+lengths[k][j]-lengths[k][j-1]
        uv.append([(u_for(k),v+v0) for k,v in enumerate(across)])
    first=len(stock.vertices)
    stock.patch(rows,primary,soft=True,uv=uv,faces=mats)
    for j,row in enumerate(rows):
        for k,p in enumerate(row):
            q=(p.y-y)/width
            flow=(1.-abs(q))**2*(.02 if roll else .125)
            road=max(.0,1.-(stations[j][0]+.057)/.119)
            tone=.996+.022*q-.042*road-flow
            stock.tints[first+j*(n+1)+k]=(tone,tone+.011*flow,tone+.03*flow)

def main(dest):
    src=Path(bpy.data.filepath)
    out=Path(dest)/src.name
    if out.exists():raise FileExistsError(out)
    check(src.name=='QuyuanPavilion.blend' and original(src),
          'Open the original lower eave from d79d72e')
    seats=recover()
    unpin()
    work=North()
    with north_mould():
        for i,(c,r) in sorted(seats.items()):
            cast(work,i,c,r)
            course(work,i,r,c)
            if i==19:continue
            course(work,i)
            east_tiles.shield(work,(i+.5)*PITCH,Random(116731+4517*i))
        work.finish()
    reset_browser_directory()
    for sc in bpy.data.scenes:
        if not sc.render.filepath.startswith('//'):sc.render.filepath='//preview/'
    check(not any(p.startswith('/') and not p.startswith('//') for p in bpy.utils.blend_paths(absolute=False)),
          'Nonportable asset')
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type="NONE"
    out.parent.mkdir(exist_ok=True,parents=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True,relative_remap=False)
if __name__=='__main__':main(sys.argv[sys.argv.index('--')+1])
