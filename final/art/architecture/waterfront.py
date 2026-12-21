"""Qūyuàn waterfront. Dimensions are local stage registrations, in metres."""
from __future__ import annotations
from random import Random

from woodshop import (V, X, Y, Z, Bay, Stock, repeat,
                      OAK, FIR, ELM, RAIL, SILL, CHALK, PIER,
                      PIER_LOWER, SPLASH, DAMP, PAVERS, LIMEWASH, WARMWHITE, RIDGE, PLATES)
from lattice import lean_rail,corner

WHITE_SIZE=(6.936,7.063)
WEST=(-5.224,2.288,3.511,7.983)
EAST=(10.223,.752,14.994,11.59)


def fluted_foot(stock,c,high,width,white):
    """Chamfered, slightly worn stone in a continuous waterline skin.

    The high-tide edge varies along the perimeter. Short flutes and chips
    vary independently of the long tide line. A bevel sample shared by the
    next face keeps each corner watertight, including the less visible rear.
    """
    from math import sin,cos,tau,exp
    seed=round(c.x*43+c.y*191+391)
    rng=Random(seed)
    phase=rng.random()*tau
    half=width*.5
    recess=rng.uniform(.008,.017)
    front=rng.uniform(.082,.152)
    coast=[]
    n=9 if white else 6
    for axis in (X,Y,-X,-Y):
        norm=axis.cross(Z)
        for j in range(n+1):
            coast.append((axis*((j/n-.5)*(width-2*recess))+norm*half,norm))
        coast.append(((axis+norm)*(half-recess*.251),(axis+norm).normalized()))
    raw=[-.456,-.098,-.031,.006,.036,.066,.097,.134,.171,.213,.263,.357,.521,high-.082]
    path=[0.]
    for a,b in zip(coast,coast[1:]):path.append(path[-1]+(a[0]-b[0]).length)
    circumference=path[-1]+(coast[-1][0]-coast[0][0]).length
    marks=[]
    for _ in range(7):
        marks.append((rng.random(),rng.uniform(-.01,.31),rng.uniform(.007,.035),rng.uniform(.002,.008)))
    # The existing engine receives the physical albedo in sRGB multipliers.
    # The first row is submerged and has a separate caustic material tag.
    rows=[]; uv=[]; colours=[]
    for i,z in enumerate(raw):
        row=[]; texture=[]; tones=[]
        for j,(base,normal) in enumerate(coast):
            s=path[j]/circumference
            p=tau*s
            w=.021*sin(4*p+phase)+.015*cos(9*p+phase*2.13)+.014*sin(21*p-phase)
            strand=rng.uniform(-.014,.014)
            h=z+(.68*w+strand*.53 if 2<=i<len(raw)-2 else 0.)
            tide=front+.134*sin(phase)*.28+w+strand
            d=max(0.,min(1.,(tide-h+.055)/.094))
            wet=d*d*(3.-2*d)
            level=exp(-((h-tide-.018)/.046)**2)
            damp=max(0.,min(1.,(.414-h)*2.94))
            stain=.39+.26*cos(p*7+phase)+.19*sin(p*13+phase)+rng.uniform(-.17,.19)
            pit=0.
            for a,b,rad,amp in marks:
                ds=min(abs(s-a),1.-abs(s-a))*circumference
                pit+=amp*exp(-(ds*ds+(h-b)**2)/(rad*rad))
            dev=rng.uniform(-.002,.002)*damp-pit
            offset=base+normal*dev
            row.append(c+offset+Z*h)
            texture.append((path[j]+phase,h))
            moss=wet*stain*.18+level*stain*.19
            v=1.-damp*.048-wet*.261-level*.14-rng.uniform(0.,.039)-pit*10
            tones.append((v-moss*.58,v+moss*.13,v-moss*.73))
        rows.append(row+[row[0]])
        uv.append(texture+[(circumference+phase,texture[0][1])])
        colours.append(tones+[tones[0]])
    for start,end,finish in ((0,2,PIER_LOWER),(2,len(raw)-1,SPLASH if white else DAMP)):
        first=len(stock.vertices)
        stock.patch(rows[start:end+1],finish,soft=True,uv=uv[start:end+1])
        for i,shade in enumerate(q for r in colours[start:end+1] for q in r):
            stock.tints[first+i]=shade


def pile(part,foot,high,*,width=.395,white=True):
    """The inner post reads at distance. The weathered jacket is independent."""
    c=foot
    finish=LIMEWASH if white else PIER
    part.s.block(c+Z*((high-.448)*.5),(width-.036,width-.036,high+.448),finish,axis=2)
    fluted_foot(part.m,c,high,width,white)
    part.m.block(c+Z*(high-.06),(width+.048,width+.048,.16),finish,edge=.012)
    part.d.block(c+Z*(high-.148),(width+.031,width+.031,.034),CHALK if white else PAVERS[0],edge=.006)
    part.d.block(c+Z*(high-.011),(width+.075,width+.075,.041),PIER,edge=.005)


def planks(asset,c,width,depth,label):
    # The timber facing is kept off the dark bed by 58 mm. Butt joints are
    # genuine reveals. No second top at the same height as the walking plane.
    part=asset.part(label)
    part.s.block(c-Z*.051,(width,depth,.034),SILL)
    n=round(depth/.218)
    pitch=depth/n
    rng=Random(70735)
    for i in range(n):
        off=(i+.5-.5*n)*pitch
        cut=rng.uniform(.42,.69)
        pieces=(-width*.5,width*(cut-.5),width*.5)
        for a,b in zip(pieces,pieces[1:]):
            top=rng.uniform(-.001,.001)
            part.m.block(c+Y*off+X*((a+b)*.5)+Z*(top-.022),
                         (b-a-.005,pitch-.004,.044),rng.choice((FIR,FIR,RAIL,ELM)),
                         edge=.003,tex=(rng.random()*9,rng.random()*3))


def plinth(asset,stage,landing):
    w,d=WHITE_SIZE
    part=asset.part('白台 · 悬挑粉壁')
    part.s.block((0,0,-.495),(w,d,.848),LIMEWASH,edge=.011)
    part.m.block((0,0,-.076),(w+.047,d+.049,.083),FIR,edge=.009)
    part.m.block((0,0,-.122),(w+.029,d+.031,.033),CHALK,edge=.006)
    part.m.block((0,0,-.923),(w+.022,d+.024,.059),CHALK,edge=.008)
    part.d.block((0,0,-.959),(w-.074,d-.071,.031),WARMWHITE,edge=.004)
    planks(asset,V(),w,d,'白台 · 杉木地坪')
    base=asset.part('白台 · 临水支承')
    for x in (-3.036,-1.987,1.987,3.036):
        for k in (-1.,1.):
            pile(base,V((x,k*3.27,-stage)),stage-.977,width=.402)
        base.m.block((x,0,-1.017),(.241,6.18,.126),WARMWHITE,edge=.012)
    for k in (-1.,1.):
        base.m.block((0,k*2.07,-1.027),(6.34,.163,.135),PIER,edge=.01)
    for i in range(-9,10):
        base.d.block((0,i*.31,-.984),(6.747,.057,.035),PIER,edge=.008)
    # Side stairs descend by the same total rise and run as the walk proxy.
    for k,side in ((-1,'西'),(1,'东')):
        n=6
        rise=(stage-landing)/n
        run=(5.16-3.468)/n
        part=asset.part('白台 · '+side+'登级')
        start=V((k*5.16,0,landing-stage))
        end=V((k*3.468,0,0))
        for i in range(n):
            c=start-X*(k*(i+.5)*run)+Z*((i+1)*rise)
            part.m.block(c-Z*(.5*(rise+.138)),(run+.002,2.208,rise+.138),PAVERS[(i+1)%6],edge=.005)
            part.d.block(c+X*(k*(.5*run-.028))-Z*.033,(.087,2.231,.062),PAVERS[1],edge=.007)
        part.s.beam(start-Z*.129,end-Z*.129,2.177,.237,PIER,edge=.009)
        for s in (-1.,1.):
            edge=Y*(1.203*s)
            a,b=start+edge,end+edge
            part.m.beam(a,b,.214,.298,PAVERS[2],edge=.012)
            part.d.beam(a+Z*.158,b+Z*.158,.23,.048,CHALK,edge=.006)
            part.m.block(a+Z*.083,(.208,.23,.177),PAVERS[3],edge=.011)
        rail=Bay(V((k*3.281,0,0)),Y*k)
        for s,label in ((-1,'左'),(1,'右')):
            ends=(1.083,None) if s<0 else (None,1.083)
            lean_rail(asset,side+' · 折栏'+label,rail.move(s*2.338),2.137,bays=2,mitres=ends)
            corner(asset,side+' · 转角'+label,(k*3.281,s*k*3.421,0),k,s*k)


def quay(asset,bounds,delta,water,title,*,east):
    x,y,w,d=bounds
    c=V((x,y,delta))
    part=asset.part(title+' · 架空底板')
    part.s.block(c-Z*.143,(w,d,.185),PAVERS[3],edge=.012)
    # Rows are offset, with strokes aligned to each stone, not across a joint.
    pad=asset.part(title+' · 水磨石面')
    rng=Random(127 if east else 191)
    rows=round(d/.562)
    depth=d/rows
    for i in range(rows):
        v=(i+.5)*depth-d*.5
        edge=-w*.5
        widths=[]
        while edge<w*.5-.01:
            a=rng.uniform(.837,1.351)
            if i%2 and not widths:a*=.56
            if w*.5-edge-a<.47:a=w*.5-edge
            finish=PAVERS[rng.randrange(len(PAVERS))]
            t=rng.uniform(-.001,.001)
            pad.m.block(c+V((edge+a*.5,v,t-.031)),(a-.007,depth-.006,.062),
                        finish,edge=.005,axis=0,tex=(rng.random()*7,rng.random()*11))
            edge+=a
            widths.append(a)
    walls=asset.part(title+' · 沿口与排架')
    nx,ny=max(1,round(w/2.3)),max(1,round(d/2.3))
    # The two return edges share their terminal posts, avoiding overlapping
    # boxes at the corners of the quay.
    for i in range(nx+1):
        for j in range(ny+1):
            if i not in (0,nx) and j not in (0,ny):continue
            off=V(((i/nx-.5)*(w-.55),(j/ny-.5)*(d-.55),-water))
            pile(walls,c+off,water-.384,width=.412,white=False)
    for k in (-1.,1.):
        walls.s.block(c+Y*((d*.5-.269)*k)-Z*.312,(w-.056,.407,.231),PIER,edge=.011)
        walls.m.block(c+X*((w*.5-.269)*k)-Z*.317,(.404,d-.92,.236),PAVERS[1],edge=.009)
        walls.m.block(c+Y*((d*.5-.041)*k)-Z*.212,(w-.021,.1,.061),CHALK,edge=.008)
        walls.m.block(c+X*((w*.5-.042)*k)-Z*.211,(.097,d-.21,.06),CHALK,edge=.008)
    for i in range(1,nx):
        off=(i/nx-.5)*(w-.55)
        walls.d.block(c+X*off-Z*.277,(.173,d-.901,.142),PAVERS[2],edge=.011)
    if east:
        for station in (6.36,14.83):
            walls.m.block((station,-3.247,delta-.348),(.308,3.247,.269),PIER,edge=.008)
        # Low curb made in jointed lengths. The side returns stop clear of
        # the east entrance so visitors can still cross the original line.
        curb=asset.part(title+' · 临水压边')
        for a,b in ((V((2.958,-4.923,delta)),V((17.489,-4.923,delta))),
                    (V((17.607,-4.805,delta)),V((17.607,-.79,delta)))):
            n=max(2,round((b-a).length/1.44))
            for i in range(n):
                p=a.lerp(b,(i+.003)/n)
                q=a.lerp(b,(i+.997)/n)
                curb.m.beam(p+Z*.083,q+Z*.083,.19,.176,PAVERS[(i+3)%6],edge=.008)
                curb.d.beam(p+Z*.186,q+Z*.186,.215,.046,CHALK,edge=.005)
        for x in (2.843,17.607):
            curb.m.block((x,-4.923,delta+.087),(.22,.22,.177),PAVERS[2],edge=.011)
            curb.d.block((x,-4.923,delta+.192),(.231,.231,.049),CHALK,edge=.008)
        # Dressed returns close the short vertical mitres of the drip course.
        for k in (-1.,1.):
            walls.d.block(c+V((k*(w*.5-.072),-d*.5+.072,-.194)),
                          (.158,.158,.101),PIER,edge=.008)
    else:
        lean_rail(asset,title+' · 南回栏',Bay(V((-5.217,-1.546,delta)),X),3.462,bays=3,
                  mitres=(1.587,None))
        lean_rail(asset,title+' · 西回栏',Bay(V((-6.804,-.084,delta)),-Y),3.117,bays=3,
                  mitres=(None,1.462))
        corner(asset,title+' · 转角',(-6.804,-1.546,delta),-1.,-1.)


def court_wall(asset,origin):
    part=asset.part('粉墙 · 通园门')
    row=Bay(V(origin),X)
    h=2.781
    for centre,length in ((-1.951,1.928),(1.681,1.389)):
        row.bar(part.s,centre,0,h*.5,length,.268,h,LIMEWASH,edge=.009)
        row.bar(part.m,centre,0,.132,length+.003,.325,.268,PAVERS[3],edge=.009)
        row.bar(part.d,centre,0,.264,length+.011,.341,.052,PIER,edge=.006)
    row.bar(part.s,0,0,2.566,2.012,.273,.421,LIMEWASH,edge=.004)
    row.bar(part.m,0,0,2.354,2.027,.328,.161,OAK,edge=.007)
    row.bar(part.d,0,0,2.298,1.873,.358,.059,FIR,edge=.007)
    for k in (-1.,1.):
        row.bar(part.m,k*.943,0,1.168,.134,.321,2.339,OAK,direction=2,edge=.009)
        row.bar(part.d,k*.943,0,.133,.178,.366,.272,PAVERS[2],edge=.009)
    mid=(-2.915+2.375)*.5
    row.bar(part.m,mid,0,h-.039,5.41,.378,.127,PIER,edge=.009)
    row.bar(part.s,mid,0,h+.037,5.504,.493,.114,PLATES[5],edge=.009)
    # A separate source tile, instanced over the span including the lintel.
    a=Stock()
    x=mid-2.65
    a.spindle(row(x,-.262,h+.112),[(0,.049),(.527,.049)],RIDGE,axis=row.n,count=10)
    for k in (-1.,1.):
        a.spindle(row(x,k*.247,h+.109),[(0,.056),(.036,.061)],PLATES[1],axis=row.n*k,count=10)
    unit=asset.put(a,'粉墙 · 筒瓦','d',row(x,0,h+.117))
    repeat(unit,X*(5.3/24),25)
