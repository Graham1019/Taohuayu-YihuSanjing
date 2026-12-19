"""Fit the two folded doors, clerestory and first shutter toward the pond."""
from math import cos,sin,exp
from random import Random
import bpy
from stamp import assign,SOUTH,Piece
from fitting import X,Y,Z,V,Bay,cut,pieces,bead,profile,band_uv,tint_range
from east_wood import (CENTER,STILE,HAND,RING,LOCK,PLATE,RUBBED,bar,lower_panel,
                       grip_profile,offset_uv,restock)


class Leaf:
    """Measure the old stock in its own axes, then reuse the east profiles."""
    def __init__(self,work,row,label):
        self.work=work
        self.row=row
        self.label=label
        self.changed={}
        self.rng=Random("return "+label)

    def add(self,name,layer):
        stock=self.work.add(name,layer)
        self.changed.setdefault(stock,(len(stock.vertices),len(stock.uv)))
        return stock

    def measure(self,ob,p):
        local=[]
        for vertex in p.points:
            q=ob.matrix_world@vertex.co-self.row.c
            local.append((self.row.n.dot(q),self.row.u.dot(q),q.z))
        return Piece(p.points,p.faces,V(tuple(map(min,zip(*local)))),V(tuple(map(max,zip(*local)))))

    def place(self):
        for stock,(first,uv) in self.changed.items():
            for p in stock.vertices[first:]:
                p[:]=self.row(p.y,p.x,p.z)
            offset_uv(stock,uv,self.rng)

    def surround(self,y,clear,bottom,top):
        outer=self.add("格扇 · "+self.label+"压边","D")
        bead(outer,(.036,y,.5*(bottom+top)),clear+.006,top-bottom+.014,
             .017,.021,STILE,edge=.003)

    def replace(self,ob,p):
        local=self.measure(ob,p)
        if len(p.points)==8 and abs(local.c.x)<.003 and local.c.z>.69:
            bar(self,local,ob.name[-1],self.label)
            return True
        if abs(local.c.x-.022)<.0001 and abs(local.c.z-.35)<.001 and local.size.z>.49:
            lower_panel(self,local,self.label)
            return True
        return False


def straight_pull(leaf,sign):
    """The original folded doors take short upright handles. Keep the
    mounting holes 96 mm apart and grip axis 104 mm from each door plane."""
    p=V((0.,-.19544*sign,.948))
    stock=leaf.add("通间 · 折门直执手","F")
    start=len(stock.vertices)
    stock.sweep([[p+V((x,u,v)) for u,v in profile(w,h,r)] for x,w,h,r in
                 ((.045,.035,.161,.006),(.047,.037,.163,.006),
                  (.051,.037,.163,.006),(.0525,.0354,.1614,.006))],PLATE)
    band_uv(stock,start,8,.82)
    for q in (-1.,1.):
        pin=p+Z*(.048*q)
        first=len(stock.vertices)
        # Stop the spigots below the chamfer at both ends of the grip.
        # All 16 rim points of either socket are buried in the handle.
        stock.spindle(pin,((.051,.012),(.053,.0125),(.055,.0125),(.057,.009),
                           (.061,.0077),(.086,.0074),(.091,.0071),(.099,.006)),
                      LOCK,axis=X,count=16,caps=0)
        band_uv(stock,first,16,.57*q)
        stock.spindle(p+Z*(.069*q),((.051,.0039),(.0535,.0042),(.0544,.0036),
                       (.055,.0021)),LOCK,axis=X,count=12,caps=2)
    first=len(stock.vertices)
    stock.spindle(p+X*.104,((-.056,.008),(-.055,.0105),(-.053,.012),(-.044,.012),
                  (-.037,.0115),(-.02,.0106),(0.,.0104),(.02,.0106),(.037,.0115),
                  (.044,.012),(.053,.012),(.055,.0105),(.056,.008)),RUBBED,
                  count=20,angle=1.571)
    band_uv(stock,first,20,.64)


def doors(work):
    width=2.*CENTER-1.09*.129
    base=Bay(V((2.859,0,0)),Y)
    head=Leaf(work,base,'横披')
    folded={}
    for sign in (-1.,1.):
        angle=1.448
        pivot=base.move(sign*(.5*width-.074-.223*cos(angle)),-.223*sin(angle)-.03)
        folded[sign]=Leaf(work,pivot.angle(sign*angle),'折门左' if sign<0 else '折门右')

    for layer,count in (('M',22),('D',77)):
        ob=bpy.data.objects['下层 · 东通间 · '+layer]
        def replace(p):
            leaf=head if p.c.z>2.88 or p.c.x>2.83 else folded[1. if p.c.y>0 else -1.]
            return leaf.replace(ob,p)
        cut(ob,replace,count)
    ob=bpy.data.objects['下层 · 东通间 · F']
    cut(ob,lambda p:ob.data.materials[p.faces[0].material_index]['wl_part']==515,8)
    head.surround(0.,width-.118,2.891,3.24)
    head.place()
    for k,leaf in folded.items():
        leaf.surround(0.,.342,.7005,2.534)
        straight_pull(leaf,k)
        leaf.place()


def south(work):
    # Only the eastern pair of leaves facing the pond. Keep the continuous
    # handrail in one piece and leave the old editable fret array in place.
    assign(SOUTH)
    leaf=Leaf(work,Bay(V((0.,-3.172,0.)),X),'临池东')
    for layer,count in (('M',16),('D',74)):
        ob=bpy.data.objects['下层 · 南右扇 · '+layer]
        cut(ob,lambda p:leaf.replace(ob,p),count)
    width=2.994
    central=width*.436
    pitch=.5*(width-central-1.09*.129)
    for sign in (-1.,1.):
        leaf.surround(.5*(central+width+sign*pitch),pitch-.109,.7005,2.986)
    leaf.place()
    ob=bpy.data.objects['下层 · 南 · 倚栏 · M']
    def match(p):return abs(p.c.z-.583)<.0001 and p.size.x>6.
    source=next(p for p in pieces(ob) if match(p))
    grip=work.add("临池 · 倚栏搭手","M")
    extent=.5*source.size.x
    profile=grip_profile(.5*source.size.y)
    rows=[[source.c+X*x-Y*d+Z*h for d,h in profile]
          for x in (-extent,-3.22,-2.54,-1.78,-1.24,-1.,-.7,0.,.7,1.,1.24,1.78,2.54,3.22,extent)]
    grip.sweep(rows,HAND,soft=True,cap_paint=RING,tex=(-.274,.362))
    # The centre is accessible from the bench. The flanking bays are closed.
    def wear(p):
        reach=exp(-((abs(p.x)-.71)/.52)**2)*max(.0,(p.z-.567)/.051)
        return 1.+.017*reach,1.-.026*reach,1.-.05*reach
    tint_range(grip,0,wear)
    cut(ob,match,1)
    for ob in list(bpy.context.scene.objects):
        if 'wl_asset' in ob and ob.name.startswith(SOUTH):
            restock(ob)


def apply(work):
    doors(work)
    south(work)
