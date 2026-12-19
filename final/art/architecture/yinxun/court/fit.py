"""Local fittings for the south eave, garden coping and SE hip courses.

Run in Blender on a saved QuyuanTerrace or QuyuanPavilion with -- FRESH_DIRECTORY.
The source anchors and both root transforms are read, never replaced.
"""
from pathlib import Path
import sys,hashlib
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ART=HERE.parents[1]
sys.path[:0]=[str(HERE),str(ART),str(ART/'yinxun')]
from collections import defaultdict
from random import Random
from math import pi,sin,cos,tau
import bpy
from fitting import V,X,Y,Z,Stock,Finish,TILE,LACQUER,WOOD,profile,dist,cut,pieces,arris_uv
from woodshop import Bay
from tiling import Plane
from slope import roofwork

TEA='9cdb41af797fdd5e7fd1ae57587e3c39e098418b7fdcdf0a00710df63338f216'
PAVILION='2a2a0729484ddb48e6e3fd0ee98493fa518c1c65c19602647eee0846d38d637c'
MOUTH='茶舍 · 歇山 · 南瓦 · '
HALL=Plane(Bay(V((12.159,3.176,3.047)),X),4.806,3.3415,4.806-3.3415*.548,0.,1.767,.417,hip_end=.398,pitch_a=.595)
PITCH=4.806/20.
def mat(part,name,rgb,kind=TILE,rough=.68):
    return Finish(f'院 · {part} {name}',rgb,kind,rough,float(part),True)

GLAZE=[mat(508,f'黑陶 {i}',v) for i,v in enumerate((0x5E6263,0x646968,0x6A6D6C,0x626362))]
CLAY=[mat(507,f'青灰 {i}',v) for i,v in enumerate((0x646868,0x6B6C6B,0x727471,0x686967))]
RETURN=mat(508,'灰胎收边',0x676A68)
BED=mat(508,'背灰',0x494C4B)
RED=mat(506,'朱红封头',0xAA4D32,LACQUER,.55)
DARK=mat(506,'朱红侧边',0x873B29,LACQUER,.59)
TIMBER=mat(502,'椽身',0x906241,WOOD,.55)
def wash(stock,index,v):
    stock.tints[index]=(v,v*.996,.994*v)

class Local:
    def __init__(self,host):
        self.root=host.parent
        self.key=host['wl_asset'].rsplit('-',1)[0].split('/')[-1]
        self.layers={ob['wl_asset'][-1].upper():ob.users_collection[0] for ob in bpy.context.scene.objects if ob.get('wl_asset','').startswith('architecture/'+self.key+'-')}
        self.stocks=defaultdict(Stock)
    def part(self,label,k):return self.stocks[label,k]
    def finish(self):
        for (name,k),s in self.stocks.items():
            lo,hi=zip(*((min(row),max(row)) for row in zip(*s.vertices)))
            base=(V(lo)+V(hi))*.5
            if not s.tints: wash(s,0,1.)
            ob=s.build(name+' · '+k,self.key+'-'+k.lower(),self.layers[k],base=base)
            ob.parent=self.root
        bpy.context.view_layer.update()

def renew(ob,stock):
    """Swap only the source mesh of a retained Geometry Nodes repeat."""
    if len(ob.modifiers)!=1:raise ValueError('Check spacing modifier')
    tmp=stock.build(ob.name+' · 新断面',None,ob.users_collection[0],base=ob.location)
    old=ob.data
    ob.data=tmp.data
    bpy.data.objects.remove(tmp,do_unlink=True)
    if not old.users:bpy.data.meshes.remove(old)
    ob.data.name=ob.name
    ob.data.update()

def seal(stock,c,r,axis,count,profile_mm,rng,coat):
    """Roll the lip onto a slightly crowned, undecorated face. Use the true turn of the lip for U."""
    axis=axis.normalized()
    tangent=axis.cross(X).normalized()
    start=rng.uniform(-1.8,1.8)
    origin=rng.uniform(-.67,.67)
    angle=rng.uniform(-.125,.125)
    # Turn the face about its own axis. Retain the separate translation
    # and true arc along the rim. Do not advance the shared random stream.
    spin=tau*angle*4.
    def chart_point(v,radius,sign=1.):
        x,y=v.x*radius,v.dot(tangent)*radius*sign
        return (origin+x*cos(spin)-y*sin(spin),start+x*sin(spin)+y*cos(spin))
    profile=[(.001*t,q*r) for t,q in profile_mm]
    radial=[X*cos(angle+tau*i/count)+tangent*sin(angle+tau*i/count) for i in range(count)]
    arc=list(dist([V((a,b)) for a,b in profile]))
    prev=None
    for j,(along,size) in enumerate(profile):
        ring=stock.ring([c+axis*along+v*size for v in radial])
        for m,v in zip(ring,radial):
            wash(stock,m,.941+.032*v.z+(.038 if j in (1,2) else 0.))
        if j==0 and r<.065:
            stock.face(ring[::-1],[chart_point(v,size,-1.) for v in radial[::-1]],coat)
        if prev is not None:
            band=RETURN if j==3 else coat
            for s in range(count):
                t=(s+1)%count
                u1,u2=arc[j-1]+origin,arc[j]+origin
                v1,v2=(start+tau*r*.913*i/count for i in (s,s+1))
                stock.face((prev[s],prev[t],ring[t],ring[s]),((u1,v1),(u1,v2),(u2,v2),(u2,v1)),band,True)
        prev=ring
    anchor=stock.ring([c+axis*(along+r*.029)])[0]
    wash(stock,anchor,.991)
    for k in range(count):
        t=(k+1)%count
        chart=[chart_point(v,size) for v in (radial[k],radial[t])]
        stock.face((prev[k],prev[t],anchor),chart+[(origin,start)],coat,True)

def shield(stock,p,rng,coat):
    """Roll the drip over a narrow bed. The lower edge returns to the board."""
    # The projection along X is common to all sections. Keep the more
    # exposed face on an XZ chart and the underside on a chart along its fall.
    lower=[(-.087,-.031),(-.075,-.052),(-.059,-.067),(-.038,-.077),
           (-.019,-.085),(-.008,-.098),(0.,-.105),(.008,-.098),(.019,-.085),
           (.038,-.077),(.059,-.067),(.075,-.052),(.087,-.031)]
    ph,sh=rng.random(),rng.random()
    local=[]
    for u,h in lower:
        h+=.0016*sin(u*41+ph*11)
        # Beneath the eave stop the drip plate turns back. Its face
        # clears the neighbouring discs even on the most angled seats.
        turn=.95-.108*(u/.087)**2
        local.append([V((u,-t*turn,z)) for t,z in ((.003,.011),(.074,.009),(.081,.005),
            (.083,h+.011),(.081,h+.004),(.075,h),(.063,h+.002),(.050,h*.76),
            (.004,h*.47))])
    rows=[stock.ring([p+x for x in row]) for row in local]
    for a,pts in zip(rows,local):
        for k,(i,q) in enumerate(zip(a,pts)):
            wash(stock,i,.965+.026*sin(ph*13+q.x*38)-.021*(k>=6))
    for k in range(len(local[0])):
        t=(k+1)%len(local[0])
        across=(local[6][t]-local[6][k]).normalized()
        if k==2:across=-Z
        mat=RETURN if k in (3,4) else coat if k!=8 else BED
        for j in range(len(rows)-1):
            ids=[(j,k),(j,t),(j+1,t),(j+1,k)]
            poly=[rows[a][b] for a,b in ids]
            uv=[(ph+local[a][b].x,sh+local[a][b].dot(across)) for a,b in ids]
            if k not in (0,2,8):
                # On the rolled edge the tip's falling tangent is steep.
                # Unfold this narrow return about its own sloping edge.
                a,b,c,d=[local[a][b] for a,b in ids]
                normal=(c-a).cross(d-b).normalized()
                side=((d-a)+(c-b)).normalized()
                tangent=side.cross(normal).normalized()
                uv=[(ph+a.x+(q-a).dot(side),sh+a.dot(across)+(q-a).dot(tangent)) for q in (a,b,c,d)]
            stock.face(poly,uv,mat,True)
    for j in (0,-1):
        ids=rows[j] if j else rows[j][::-1]
        stock.face(ids,[(stock.vertices[i].y,stock.vertices[i].z) for i in ids],coat)

def tip(stock,ob,member,rng):
    """Follow the existing cut and end plane, including the upturned corner."""
    points=[ob.matrix_world@v.co for v in member.points]
    a=sum(points[:8],V())/8
    b=sum(points[8:],V())/8
    along=(b-a).normalized()
    if abs((b-a).length-.046)>.00001 or abs(along.x)>.00002:raise ValueError('Rafter shoulder')
    up=along.cross(X).normalized()
    rings=[]
    for d,w,h,ch in ((0,.081,.096,.006),(.005,.087,.102,.008),(.035,.087,.102,.008),
                     (.041,.085,.100,.008),(.046,.077,.092,.008)):
        rings.append([a+along*d+X*x+up*y for x,y in profile(w,h,ch)])
    before=len(stock.vertices)
    first=len(stock.polygons)
    stock.sweep(rings,RED,soft=True,caps=2,tex=(rng.random(),rng.random()),
                lengths=(0.,.00583,.03583,.04191,.04832))
    arris_uv(stock,before,8,(rng.random(),rng.random()))
    shade=stock.slots.setdefault(DARK,len(stock.slots))
    for j in range(first,first+16):stock.indices[j]=shade
    for j,v in enumerate(stock.vertices[before:]):
        wash(stock,before+j,.97+.041*sin(v.x*13.1)+.027*(j>=24))

def south(work):
    ob=bpy.data.objects[MOUTH+'M']
    bank=bpy.data.objects[MOUTH+'筒瓦当 · M']
    heads=bpy.data.objects[MOUTH+'D']
    axis=(-Y+.032*Z).normalized()
    def datum(src,p):
        q=[src.matrix_world@v.co for v in p.points[14:28]]
        centre=sum(q,V())/14
        return centre-.014*axis,(q[0]-centre).length
    centres={}
    for p in pieces(ob):
        if len(p.points)==42 and p.c.x<12.159:centres[round((p.c.x-12.159)/PITCH)]=datum(ob,p)
    c0,r0=datum(bank,next(pieces(bank)))
    for i in range(-6,1):centres[i]=(c0+X*(PITCH*(i+6)),r0)
    if sorted(centres)!=list(range(-19,1)):raise ValueError('Unexpected hall axes')
    line=next(n for n in bank.modifiers[0].node_group.nodes if n.bl_idname=='GeometryNodeMeshLine')
    if line.inputs['Count'].default_value!=13:raise ValueError('Unexpected central repeat')
    line.inputs['Start Location'].default_value=X*(7*PITCH)
    line.inputs['Count'].default_value=6
    cut(ob,lambda p:len(p.points)==42 and p.c.x<12.159,13)
    timber=TIMBER.material()
    ob.data.materials.append(timber)
    for p in pieces(ob):
        if len(p.points)==24 and p.c.x<12.16:
            for f in p.faces:f.material_index=len(ob.data.materials)-1
    ob.data.update()
    end=work.part('南檐 · 筒瓦当','M')
    drips=work.part('南檐 · 滴水','D')
    tips=work.part('南檐 · 椽头','D')
    for i,(centre,radius) in sorted(centres.items()):
        rng=Random(24767+173*i)
        # Maximum projected arc flattening is below half a pixel in
        # the measured court sequence. The distant turn has fewer spans.
        n=24 if i<-13 else 34 if i<-6 else 38 if i<-3 else 42
        seal(end,centre,radius,axis,n,((-61,.951),(8,1.),(17,.984),(21,.935),(21,.867),(17,.836)),rng,rng.choice(GLAZE))
        if i<0:shield(drips,HALL.at(PITCH*(i+.5),0.),rng,rng.choice(GLAZE))
    roofwork(work,HALL,PITCH,MOUTH,centres,CLAY)
    for p in pieces(heads):
        if len(p.points)==16 and p.c.x<12.16:
            tip(tips,heads,p,Random(round(p.c.x*500.)))
    cut(heads,lambda p:p.c.x<12.16 and (len(p.points)==16 or len(p.faces)==11),39)

def parapet(work):
    ob=bpy.data.objects['粉墙 · 筒瓦 · D']
    pitch=5.3/24.
    at=V((3.031,1.717,2.875))
    if (ob.location-at-.023*Z).length>.00001:raise ValueError('Wall moved')
    # Keep the original 25 stations. A cambered cover runs from each side
    # to a central ridge, and laps around the first piece at either end.
    body=Stock()
    rows=[]; st=[]
    path=[(-.252,.008,.049),(-.140,.014,.049),(-.135,.014,.0555),(-.010,.020,.05),
          (.010,.020,.05),(.135,.014,.0555),(.140,.014,.049),(.252,.008,.049)]
    for y,z,r in path:
        rows.append([at+V((-r*cos(pi*j/8.),y,z+r*sin(pi*j/8.))) for j in range(9)])
    arc=list(dist([r[4] for r in rows]))
    st=[[(u,(j-4)*pi*.051/8.) for j in range(9)] for u in arc]
    body.patch(rows,CLAY[0],uv=st,soft=True)
    for k,p in enumerate(body.vertices):wash(body,k,.926+.054*(p.z-2.89)/.055)
    renew(ob,body)
    disks=work.part('粉墙 · 勾头','D')
    channels=work.part('粉墙 · 仰瓦','D')
    for i in range(25):
        c=at+X*(i*pitch)
        rng=Random(9172+313*i)
        for sign in (-1,1):
            axis=sign*Y
            if sign<0:n=30 if i<4 else 34 if i<9 else 38 if i<11 else 26 if i<14 else 20
            else:n=28 if i<4 else 34 if i<7 else 32 if i<11 else 26 if i==11 else 20
            seal(disks,c+axis*.263+Z*.015,.059,axis,n,
                 ((-21,.779),(5,.986),(14,1.),(18,.921),(17,.86),(14,.805)),rng,rng.choice(GLAZE))
        if i==24:continue
        rows=[]
        for y,z in ((-.241,-.015),(-.270,-.010),(-.273,.001),(-.269,.005),(-.13,.012),(0.,.017),(.13,.012),
                    (.269,.005),(.273,.001),(.270,-.010),(.241,-.015)):
            rows.append([c+X*(pitch*.5+t*.074)+Y*y+Z*(z+.016*t*t) for t in (-1.,-.5,0.,.5,1.)])
        phase=rng.uniform(-2.,2.)
        arc=list(dist([r[2] for r in rows]))
        st=[[(u,v+phase) for v in dist(row)] for u,row in zip(arc,rows)]
        begin=len(channels.vertices)
        channels.patch(rows,rng.choice(CLAY),uv=st,soft=True)
        for k in range(begin,len(channels.vertices)):wash(channels,k,.87+.105*abs(k%5-2)*.5)

def fitted_pavilion():
    # Replaying the previous steps makes a fresh compressed Blender file.
    # Require its source marker, full stage list and untouched wing stocks.
    scene=bpy.context.scene
    return (scene.get('east_bay_reference')==
            'b136b6340ef6c8452431151b0bd993ccd6d506c4de60c02c2d328e41567bd325'
            and scene.get('east_bay_done','').split()==
            'steps wood tiles wall returns south wire pins arcs courses grout cove cuts'.split()
            and not any(ob.name.startswith('东南翼 · ') for ob in scene.objects))

def run(dest):
    src=Path(bpy.data.filepath)
    out=Path(dest)/src.name
    if out.exists():raise FileExistsError(out)
    code=hashlib.sha256(src.read_bytes()).hexdigest()
    if code==TEA:
        stock=Local(bpy.data.objects[MOUTH+'M'])
        south(stock)
        parapet(stock)
    elif code==PAVILION or fitted_pavilion():
        from wing import wing
        stock=Local(bpy.data.objects['下檐 · 东瓦 · M'])
        wing(stock)
    else:raise ValueError('Unexpected master')
    stock.finish()
    out.parent.mkdir(exist_ok=True,parents=True)
    from stamp import reset_browser_directory
    reset_browser_directory()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True)
if __name__=='__main__':
    run(sys.argv[sys.argv.index('--')+1])
