"""Adjustable half-hipped roof with exposed rafters, pan ends and cut verge."""
from __future__ import annotations
from math import cos,sin,pi,ceil
from random import Random
from atelier import *
from tiling import Plane,span,lift

ASH=Finish('Grout | 瓦脊灰泥',0x8E8F88,TILE,.78)
SLATE=Finish('Dark battens | 青灰望板',0x404449,TILE,.67)


def courses(asset,plane,side,rng,pitch,*,finish=OAK,highlight=CHERRY,lit=False,wide=False):
    e=asset.part(side+' · 开口与封头')
    c=asset.part(side+' · 蚰蜒瓦沟')
    r=asset.part(side+' · 椽与飞子')
    width,axis,n=plane.width,plane.row.u,plane.row.n
    half=max(4,round(width/pitch))
    step=width/half
    radius=min(step*.291,.077)
    near=int(.335*half)
    if near:
        point=plane.at(-near*step,0)+n*.074
        stop=Stock()
        stop.spindle(point,[(-.059,radius*.936),(.009,radius*1.053),(.025,radius*.928)],TILE_FACE,
                     axis=n+.094*Z,count=11,caps=2)
        obj=asset.put(stop,side+' · 模数瓦当','m',point)
        repeat(obj,axis*step,2*near+1)
    for i in range(1-half,half):
        x=step*i
        # A gable is a discontinuity in run. Trim rolls straddling its
        # verge to the lower side as a whole, hiding the cut under the hip.
        touches=plane.hip_end<.999 and abs(abs(x)-plane.crown)<=radius
        def stop_at(centre):
            reach=plane.clip(centre)
            return min(.997,plane.hip_end if touches else 1.,reach)
        cut=stop_at(x)
        if cut<.011:continue
        front=-.068/plane.run
        control=min(12,max(4,ceil(plane.run*cut/.58)))
        # Independent longitudinal courses. The cut is evaluated for every
        # rib, including both shoulders of a single roll at the arris.
        tint=rng.choice(PLATES)
        profile=[(-radius*cos(a*pi),radius*sin(a*pi)+.003) for a in span(5)]
        samples=[]
        tints=[]
        for j,q in enumerate(span(control)):
            ring=[]
            for dx,h in profile:
                clip=stop_at(x+dx)
                point=plane.at(x+dx,front+(clip-front)*q)+Z*h
                ring.append(point)
            samples.append(ring)
            if j:tints.append(rng.choice(PLATES) if rng.random()<.23 else tint)
        c.d.patch(samples,tint,soft=True,faces=tints)
        # Put actual laps only around the reachable eave and clear corner.
        for h in (.16,.46,.762,1.07):
            t=(h+rng.uniform(-.014,.014))/plane.run
            if t>cut-.09/plane.run:break
            upper=[(v,w) for v,w in profile[1:-1]]
            seam=[[plane.at(x+dx,t+d/plane.run)+Z*(z+.008*weight) for dx,z in upper]
                  for d,weight in ((-.011,-.18),(.005,1.),(.036,-.35))]
            c.f.patch(seam,tint,soft=True)
        if abs(i)>near:
            e.m.spindle(plane.at(x,0)+n*.074,[(-.059,radius*.936),(.009,radius*1.053),(.025,radius*.928)],
                        TILE_FACE,axis=n+.094*Z,count=11,caps=2)
        # Recess an annular lip and a small boss behind it.
        if abs(i)%2==0:
            e.f.spindle(plane.at(x,0)+n*.092,[(.004,.84*radius),(.014,.821*radius),
                        (.017,.642*radius),(.004,.60*radius)],tint,axis=n+.094*Z,count=10,caps=0)
        if i<half-1:
            middle=plane.at(x+.5*step,0)+n*.051-Z*.016
            profile=[(-.39,.068),(-.34,-.092),(-.173,-.145),(0,-.351),(.173,-.145),(.34,-.092),(.39,.068)]
            e.d.carved([middle+axis*(a*step)+Z*(b*step) for a,b in profile],n,.063,rng.choice(PLATES))
        # Join the rafter tails to the underside rather than stopping at the fascia.
        shoulder=min(.962,cut,1.965/plane.run)
        path=[plane.at(x,shoulder*q)-Z*.176-n*.104*(1-q) for q in span(3)]
        bowed(r.m,path,.091,.116,finish,-axis)
        v=(path[0]-path[1]).normalized()
        r.d.beam(path[0]-v*.007,path[0]+v*.038,.10,.119,highlight,across=axis,edge=.005,caps=2)
        if wide and i%2==0 and cut*plane.run>1:
            r.m.beam(path[0]-.093*Z,path[-1]-.151*Z,.108,.161,finish,across=axis,caps=1)
        if lit and i%2==0:
            # PH roof wash. West's existing k12 p213 small emitters,
            # protected behind the drip edge in a bronze shield.
            a=plane.at(x,0)+n*.065-Z*.095
            e.d.spindle(a,[(-.069,.047),(.013,.048),(.023,.041)],BRASS,axis=n,count=8,caps=1)
            light=Finish('Low lamp | 檐下点灯',0xFFDFAD,LANTERN,.58,213)
            e.d.spindle(a,[(.018,.037),(.028,.034)],light,axis=n,count=8,caps=2)


def gable(asset,title,center,half,rise,curl,gable_ratio,*,pitch=.242,pitch_a=.485,wall=LIMEWASH,
          finish=OAK,accent=CINNABAR,edge=RIDGE,spine=True,lit=False,sweep=.341,seal=True,wide=False):
    w,d=half
    g=w-d*gable_ratio
    cut=max(.24,min(.72,gable_ratio-.15))
    c=vector(center)
    for i,(face,u) in enumerate(FACADES):
        end=i%2==1
        row=Bay(c,u)
        q=(Plane(row,d,w,d*(1-cut),g,rise,curl,pitch_end=cut,pitch_a=pitch_a,heel=2.) if end
           else Plane(row,w,d,g,0.,rise,curl,hip_end=cut,pitch_a=pitch_a,heel=2.))
        body=asset.part(title+' · '+face+'坡')
        q.body(body,n=20)
        courses(asset,q,title+face,Random(377+i),pitch,finish=finish,highlight=accent,lit=lit,wide=wide)
        # Smooth stepped hip aligned to the common fall and lifted at the extremity.
        hip=asset.part(title+' · '+face+'翼')
        path=[q.edge(q.hip_end*a) for a in span(16)]
        delta=-(path[1]-path[0]);delta.z=0
        delta.normalize()
        normal=Z.cross(delta)
        lip=path[0]+delta*.131
        h=[lip+Z*(.091+sweep)]+[p+Z*(.097+sweep*(1-k/16)**8) for k,p in enumerate(path)]
        bowed(hip.s,h,.158,.201,edge,normal,.017)
        bowed(hip.m,[p+Z*.111 for p in h],.189,.061,ASH if not lit else TILE_LIP,normal,.011)
        bowed(hip.m,[p-Z*.177 for p in path],.19,.227,finish,normal,.012)
        edgepath=[p+Z*.146 for p in h]
        for j in range(0,16,2):
            a=edgepath[j];b=edgepath[j+1]
            hip.d.beam(a.lerp(b,.279),a.lerp(b,.349),.206,.034,TILE_FACE,across=normal)
        heel=[path[2]-Z*.322,path[1]-Z*.348,path[0]-Z*.24,
              lip-Z*.117,lip+delta*.092+Z*.068,lip+Z*.042,path[1]-Z*.076,path[2]-Z*.134]
        hip.d.carved(heel,normal,.165,accent)
        if not end:continue
        # Set gable behind the ridge; map UV to the actual wall plane.
        base=q.at(0,1.)-.117*row.n-.103*Z
        outline=[base-u*(d*(1-cut)),base+u*(d*(1-cut))]
        for s in reversed(span(16)):
            x=(2*s-1)*d*(1-cut)
            t=1.-abs(x)/d
            z=c.z+rise*t*(pitch_a+(1.-pitch_a)*t)
            outline.append(base+u*x+Z*(z-base.z))
        body.s.carved(outline,row.n,.143,wall)
        body.m.beam(base-u*d*(1-cut),base+u*d*(1-cut),.234,.152,finish,edge=.009)
        for k in (-1.,1.):
            path=[c+row.n*g+u*(d*(1-t)*k)+Z*(rise*t*(pitch_a+(1.-pitch_a)*t)) for s in span(12)
                  for t in (cut+s*(1-cut),)]
            bowed(body.m,[p-.061*Z for p in path],.232,.19,finish,row.n*k,.012)
            bowed(body.m,[p+.081*Z for p in path],.148,.168,edge,row.n*k,.015)
            bowed(body.d,[p+.158*Z for p in path],.181,.044,TILE_LIP,row.n*k,.009)
            if lit:
                bowed(body.d,[p+row.n*.126-.048*Z for p in path],.032,.042,
                      Finish('Gable | 山墙斜灯',0xF3C57D,LANTERN,.52,218),row.n*k)
    if spine:
        spinepart=asset.part(title+' · 正脊')
        crest=[c+X*(s*g)+Z*(rise+.13*curl*lift(s)) for t in span(24) for s in (2*t-1,)]
        bowed(spinepart.s,[p+Z*.09 for p in crest],.236,.239,edge,Y,.014)
        bowed(spinepart.m,[p+Z*.214 for p in crest],.289,.071,TILE_LIP,Y,.013)
        if seal:
            for i,k in ((0,-1),(-1,1)):
                tip=crest[i]
                spinepart.m.block(tip+Z*.153,(.187,.319,.401),edge,edge=.018)
                for j in (-1,1):
                    spinepart.d.beam(tip+Z*.266,tip-X*(k*.192)+Y*(j*.077)+Z*.404,.092,.119,edge,edge=.014)
    asset.cover.roof(c,w*2,d*2,c.z+.355*rise)
