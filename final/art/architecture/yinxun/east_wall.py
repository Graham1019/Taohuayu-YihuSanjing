"""Return the inclined east rail neatly against either side of the gate wall."""
from math import cos,sin

from fitting import V,profile,arris_uv
from registration import FRAME_ANGLE,TERRACE_ANGLE
from lattice import rake
from east_wood import BEAM,STILE,HAND,RING


def apply(work):
    # The lime wall is in QuyuanTerrace. Its axis has a different yaw from
    # the pavilion. Measure the *two* junctions in the terrace frame. Each
    # cut end follows the arc of the original leaning rail, right to the foot.
    angle=FRAME_ANGLE-TERRACE_ANGLE
    s,c=sin(angle),cos(angle)
    front=V((c,s,0.))
    along=V((-s,c,0.))
    for side,name in ((-1.,'阶侧'),(1.,'园侧')):
        stock=work.add("折栏 · 墙边收柱 · "+name,"M")
        def point(z,depth):
            x=3.281+rake(max(0.,z))
            y=(1.717+side*(.134+depth)+s*x)/c
            return V((x,y,z))
        def shape(levels,mat,u,v):
            start=len(stock.vertices)
            rows=[]
            for z,w,h,r in levels:
                # The hidden end eases 2 mm into the wall. The exposed end
                # faces into the nearest full cell of the mortised fret.
                origin=point(z,.5*h-.002)
                rows.append([origin+front*x+along*y for x,y in profile(w,h,r)])
            stock.sweep(rows,mat,tex=(u,v),cap_paint=RING)
            arris_uv(stock,start,len(rows[0]),(u,v))
        shape(((-.003,.137,.123,.007),(.006,.157,.129,.008),(.091,.157,.129,.008),
               (.101,.149,.124,.006),(.105,.14,.117,.006)),STILE,.312*side,2.81)
        shape(tuple((z,.128,.115,.007) for z in (.083,.156,.275,.371,.455,.532,.584)),
              BEAM,1.27*side,2.32)
        shape(((.517,.142,.12,.006),(.523,.16,.131,.008),(.536,.168,.133,.009),
               (.55,.18,.141,.012),(.608,.18,.141,.012),(.623,.17,.136,.011),
               (.627,.159,.128,.008)),HAND,.43,1.7*side)
        # Exposed plugs at the middle rail mortise.
        peg=work.add("折栏 · 墙边榫头","F")
        p=point(.447,.054)
        peg.spindle(p+front*.061,((0.,.009),(.004,.009),(.005,.008),(.0058,.007)),
                    BEAM,axis=front,count=12,caps=2,endgrain=RING)
