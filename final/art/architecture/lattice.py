"""Timber bays with removable leaves, mortised rails and open transoms."""
from __future__ import annotations

from math import sin, cos, pi
from woodshop import (V, X, Y, Z, Stock, Bay, bowed, profile, repeat,
                      FIR, OAK, RAIL, ELM, CINNABAR, WALNUT, SILL,
                      PIER, IRON, BRASS, PAVERS)


def grid(part,row,width,z0,z1,*,nx=0,ny=0,colour=RAIL,elaborate=True):
    """Rectangular halved bars. Alternating interrupted staves form the small
    offset keys of the surviving reference. There is no backing polygon."""
    nx=nx or max(3,round(width/.149))
    ny=ny or max(2,round((z1-z0)/.161))
    step=width/nx
    dy=(z1-z0)/ny
    for i in range(1,nx):
        x=-width*.5+i*step
        row.bar(part.m if i%2==0 else part.d,x,0,(z0+z1)*.5,
                .022 if i%2==0 else .017,.038,z1-z0,colour,direction=2,caps=0)
    for j in range(1,ny):
        z=z0+j*dy
        row.bar(part.m if j%2==0 else part.d,0,.001,z,width,.028,.018,colour,caps=0)
    if not elaborate:return
    # The short pins change phase every second tier.
    for j in range(ny):
        for i in range(j%2,nx,2):
            x=-width*.5+(i+.5)*step
            z=z0+(j+.5)*dy
            row.bar(part.d,x,0,z,.014,.031,dy-.012,ELM,direction=2,caps=0)
    for edge in (-1.,1.):
        row.bar(part.f,edge*(width*.5-.008),.004,(z0+z1)*.5,
                .014,.056,z1-z0,ELM,direction=2,caps=0,edge=.003)


def panel(part,row,width,z0,z1,colour=RAIL):
    """A recessed solid board under the open sash, framed on both sides."""
    height=z1-z0
    row.bar(part.s,0,0,(z0+z1)*.5,width,.039,height,WALNUT,caps=0)
    for k in (-1.,1.):
        row.bar(part.m,0,.022*k,(z0+z1)*.5,width-.071,.026,height-.061,
                colour,edge=.008)
        for s in (-1.,1.):
            row.bar(part.d,s*(width*.5-.024),.024*k,(z0+z1)*.5,
                    .034,.036,height-.007,colour,direction=2,edge=.006,caps=0)
            row.bar(part.d,0,.023*k,(z0+z1)*.5+s*(height*.5-.017),
                    width-.073,.034,.033,colour,edge=.005,caps=0)


def leaf(part,row,width,height,*,upper=False,folded=0.,tea=False):
    stile=.045 if upper else .052
    rail=.051 if upper else .073
    bottom=.334 if upper else (.619 if tea else .667)
    head=height-(.241 if not upper else .105)
    clear=width-2*stile
    for s in (-1.,1.):
        row.bar(part.s,s*(width-stile)*.5,0,height*.5,stile,.092,height,
                FIR,edge=.005,direction=2)
    for z,h in ((rail*.5,rail),(bottom,rail),(head,.062),(height-.033,.066)):
        if z>height-.15 and h==.062 and upper:continue
        row.bar(part.m,0,0,z,clear,.087,h,FIR,edge=.006,caps=0)
    panel(part,row,clear,rail*.89,bottom-.5*rail+.004)
    grid(part,row,clear,bottom+.5*rail-.003,head-(.027 if not upper else -.04),
         nx=3 if folded else 0,colour=ELM if upper else RAIL)
    if not upper:
        panel(part,row,clear,head+.028,height-.061,CINNABAR if not tea else OAK)
    if folded:
        # One dark pivot and a copper pull, kept below the viewer's eye.
        x=folded*(width*.5-stile*.53)
        z=.948
        row.bar(part.f,x,.049,z,.037,.021,.163,BRASS,edge=.004,direction=2)
        for s in (-1.,1.):
            part.f.pipe(row(x,.054,z+s*.048),row(x,.103,z+s*.048),.009,BRASS,count=8)
        part.f.pipe(row(x,.104,z-.056),row(x,.104,z+.056),.012,BRASS,count=8)
        for z in (.118,height-.119):
            part.f.spindle(row(-x,.03,z),[(-.062,.017),(.051,.017),(.061,.018)],IRON,count=8)


def shutters(part,row,width,height,upper=False,tea=False,fold=False):
    n=max(2,round(width/(.657 if tea else .807)))
    pitch=width/n
    for k in range(n):
        bay=row.move((k+.5-n*.5)*pitch)
        if fold and k==n-1:
            # Opening the west return admits light through the east centre.
            # The hinge stays on the centre stile, clear of the north wall.
            angle=2.502 if upper else 1.941
            bay=row.move(.5*pitch*cos(angle),-.082-.5*pitch*sin(angle)).angle(-angle)
            # The folded return remains attached with a pair of strap hinges.
            for h in (.264,height-.231):
                row.bar(part.d,-.012,-.044,h,.049,.125,.077,IRON,direction=1,edge=.005)
                part.d.pipe(row(0,-.079,h-.057),row(0,-.079,h+.057),.018,BRASS,count=10)
                row.bar(part.f,-.061,-.052,h,.111,.018,.039,BRASS,edge=.003)
        leaf(part,bay,pitch-.005,height,upper=upper,tea=tea)


def opening(part,row,width,height,*,upper=False,water=False,tea=False):
    # The clerestory keeps the entire centre bay clear up to its lintel.
    head=height-(.087 if upper else (.503 if water else .399))
    row.bar(part.s,0,0,head,width,.12,.079,OAK,edge=.009,caps=0)
    for s in (-1.,1.):
        row.bar(part.m,s*(width*.5-.034),0,.5*height,.071,.141,height,FIR,
                direction=2,edge=.006)
    if upper:
        row.bar(part.s,0,0,.059,width,.156,.118,FIR,edge=.005)
        return
    clear=width-.118
    grid(part,row,clear,head+.036,height-.014,nx=max(8,round(clear/.156)),ny=3)
    row.bar(part.m,0,.022,head-.031,width-.13,.125,.025,ELM,edge=.004)
    # Recessed into each jamb, not into the line of sight across the hall.
    for k in (-1.,1.):
        w=.5 if tea else .446
        a=1.183 if tea else 1.448
        folded=row.move(k*(width*.5-.074-w*.5*cos(a)),-w*.5*sin(a)-.03)
        leaf(part,folded.angle(k*a),w,head-.053,folded=-k,tea=tea)


def post(part,row,top,r=.126,*,upper=False,finish=FIR):
    h=.102 if upper else .172
    c=row()
    if not upper:
        row.bar(part.m,0,0,.042,r*2.66,r*2.66,.084,PIER,edge=.012)
        part.m.spindle(c,[(.062,1.292*r),(.091,r*1.29),(.108,1.226*r),
                           (.127,1.21*r),(.147,r*1.13),(.151,1.06*r),(h,1.045*r)],
                       PAVERS[2],count=20)
    else:
        part.m.spindle(c,[(0,1.213*r),(.053,1.208*r),(.083,1.08*r),(h,1.04*r)],OAK,count=18)
    part.s.spindle(c,[(h-.009,r),(.315,r*1.018),(top*.68,r),(top,r*.969)],
                   finish,count=20)
    part.d.spindle(c,[(h-.002,r*1.032),(h+.008,r*1.039),(h+.015,r*1.011)],SILL,count=20,caps=0)
    part.d.spindle(c,[(top-.282,r),(top-.263,r*1.121),(top-.216,r*1.134),
                       (top-.198,r*1.032)],OAK,count=16,caps=0)


def corbel(part,row,top,size=1.,outer=True):
    """One short, shouldered timber console. No palace-style stacked brackets."""
    a=row.move(0,0,top)
    # Profile of the exposed cantilever end. The scallop and mortise are
    # control points, not a stamped decoration applied to the whole façade.
    shoulder=[(-.246,.145),(.57,.145),(.57,.012),(.534,.006),
              (.521,-.057),(.481,-.131),(.453,-.15),(.369,-.15),
              (.366,-.189),(.316,-.212),(.239,-.218),(.17,-.232),
              (.127,-.273),(.104,-.305),(-.146,-.305),(-.172,-.235),(-.242,-.17)]
    part.m.carved([a(0,y*size,z*size) for y,z in shoulder],a.u,.164*size,RAIL)
    for k in (-1.,1.):
        if k<0 and not outer:continue
        q=a.move(0,.196*size)
        points=[(.063,-.062),(.394,-.062),(.394,-.128),(.372,-.165),
                (.302,-.197),(.179,-.202),(.144,-.249),(.063,-.249)]
        part.d.carved([q(x*k*size,0,z*size) for x,z in points],a.n,.137*size,OAK)
    a.bar(part.m,0,.476*size,.118*size,.302*size,.22*size,.103*size,FIR,edge=.009)
    a.bar(part.d,0,.538*size,.155*size,.344*size,.148*size,.062*size,ELM,edge=.008)
    for x in (-.046,.046):
        part.f.pipe(a(x*size,.558*size,.064*size),a(x*size,.58*size,.064*size),
                    .013*size,WALNUT,count=8)


def lintel(part,row,width,top,upper=False,tea=False):
    s=.825 if upper else 1.
    row.bar(part.s,0,0,top-.123*s,width+.169,.228*s,.241*s,OAK,edge=.016)
    row.bar(part.m,0,.007,top-.242*s,width+.083,.257*s,.074*s,FIR,edge=.009)
    row.bar(part.d,0,.023,top-.27*s,width,.247*s,.025,ELM,edge=.005)
    row.bar(part.m,0,.076,top+.06*s,width+.24*s,.192*s,.126*s,CINNABAR,edge=.009)
    if tea:return
    # The outer purlin rests on the short console heads.
    span=width+.36*s
    y=top+.209*s
    row.bar(part.m,0,.47*s,y,span,.196*s,.168*s,RAIL,edge=.016)
    row.bar(part.d,0,.538*s,y-.064*s,span+.059,.066*s,.059*s,ELM,edge=.007)


def rake(z):
    return .034+.165*(z/.613)**1.4


def corner(asset,name,origin,xsign,ysign):
    """Shared corner post follows both rakes. The cap seats over both rails."""
    base=V(origin)
    outward=X*xsign+Y*ysign
    def at(z):return base+outward*rake(z)+Z*z
    part=asset.part(name)
    rings=[[at(z)+X*x+Y*y for x,y in profile(.119,.119,.011)]
           for z in (.014,.082,.179,.257,.354,.447,.545,.609)]
    part.m.sweep(rings,OAK,soft=True)
    part.m.block(at(.042),(.146,.146,.084),RAIL,edge=.01)
    part.m.block(at(.581),(.178,.178,.084),FIR,edge=.01)
    part.d.block(at(.452),(.141,.141,.061),FIR,edge=.007)
    part.d.block(at(.608)-outward*.009,(.162,.162,.046),ELM,edge=.009)
    for direction in (X*xsign,Y*ysign):
        mid=at(.588)+direction*.082
        part.f.pipe(mid,mid+direction*.013,.011,WALNUT,count=8)


def lean_rail(asset,label,row,length,*,bays=3,mitres=(None,None)):
    """Sloping open fret. The repeating insert remains an editable GN array."""
    part=asset.part(label)
    def p(x,z):return row(x,rake(z),z)
    def ends(z):
        lo,hi=mitres
        return ((-lo-rake(z)+.044 if lo else -.5*length),
                (hi+rake(z)-.044 if hi else .5*length))
    for z,depth,h,finish in ((.078,.111,.073,OAK),(.447,.106,.051,FIR),
                             (.583,.154,.067,FIR),(.543,.141,.025,ELM)):
        lo,hi=ends(z)
        row.bar(part.d if z==.543 else part.m,.5*(lo+hi),rake(z),z,hi-lo,depth,h,
                finish,edge=.004 if z==.543 else .008)
    lo,hi=ends(.172)
    for i in range(bays+1):
        if (i==0 and mitres[0]) or (i==bays and mitres[1]):continue
        x=.5*(lo+hi)+(i/bays-.5)*(hi-lo-.073)
        path=[p(x,t) for t in (.027,.201,.412,.595)]
        bowed(part.m,path,.074,.087,OAK,row.u,.006,soft=False)
        row.bar(part.d,x,rake(.04),.035,.097,.134,.07,FIR,edge=.007)
    n=bays*max(2,round(length/bays/.245))
    step=(hi-lo)/n
    x=lo+step*.5
    t=Stock()
    # One continuous six-section return, mitred at the four elbows. The UV
    # follows the developed centreline and each joint sits over a stub tenon.
    sections=[(-.5,.172,0),(-.241,.172,-1),(-.241,.342,-1),
              (.241,.342,1),(.241,.172,1),(.5,.172,0)]
    rings=[[p(x+dx*step+mx*height,z+height)-row.n*depth
            for depth,height in profile(.042,.034,.0023)] for dx,z,mx in sections]
    t.sweep(rings,RAIL,caps=0)
    t.beam(p(lo,.102),p(lo,.17),.036,.045,FIR,across=row.u,caps=0)
    t.beam(p(x,.33),p(x,.467),.035,.039,RAIL,across=row.u,caps=0)
    t.beam(p(x,.435),p(x,.554),.037,.054,OAK,across=row.u,caps=0)
    skew=asset.put(t,label+' · 回折','d',p(x,.078))
    repeat(skew,row.u*step,n)


def seat(part,row,width):
    row.bar(part.m,0,0,.383,width,.415,.084,ELM,edge=.01)
    row.bar(part.d,0,-.161,.326,width-.05,.059,.069,OAK,edge=.008)
    for k in (-1.,1.):
        x=k*(width*.5-.171)
        row.bar(part.m,x,0,.174,.103,.372,.344,OAK,direction=2,edge=.008)
        for y in (-.115,.115):
            part.d.beam(row(x,0,.138),row(x-.188*k,y,.344),.064,.041,FIR,edge=.005)


def ceiling(part,c,w,d,cuts_x,cuts_y):
    # Recessed boards behind the beams. The beam spacing follows the posts.
    part.s.block(c+Z*.052,(2*w+.168,2*d+.168,.14),WALNUT)
    for i,axis in enumerate((X,Y)):
        span=((w,d)[i]+.041)
        v=Z.cross(axis)
        for off in (cuts_y if i==0 else cuts_x):
            ctr=c+v*off-Z*(.052+.031*i)
            part.m.beam(ctr-axis*span,ctr+axis*span,.154,.174,OAK,edge=.009)
            ctr-=Z*.083
            part.d.beam(ctr-axis*span,ctr+axis*span,.169,.034,FIR,edge=.004)
    for j in range(-7,8):
        ctr=c+Y*(j*d/8)-Z*.039
        part.d.beam(ctr-X*w,ctr+X*w,.052,.062,FIR,edge=.006,caps=0)
    for j in range(-2,3):
        ctr=c+X*(j*w/3)-Z*.061
        part.d.beam(ctr-Y*d,ctr+Y*d,.077,.087,RAIL,edge=.006,caps=0)


def downlight(part,row,width=.482):
    """A single emitting face recessed between two bronze returns.

    The light pass integrates triangle area, so unseen backs never emit.
    """
    from woodshop import SHADELIGHT
    row.bar(part.m,0,0,.019,width+.046,.09,.039,IRON,edge=.005)
    for k in (-1.,1.):
        row.bar(part.d,0,k*.035,.001,width+.036,.014,.016,OAK,edge=.002)
        row.bar(part.d,k*(width*.5+.008),0,-.004,.016,.059,.016,BRASS,edge=.002)
    grid=[[row(s*width*.5,q*.02,-.006) for s in (-1.,1.)] for q in (-1.,1.)]
    part.m.patch(grid,SHADELIGHT)


def beam_shade(part,c,axis=X):
    """Small frosted octagonal fitting set flush in the beam soffit."""
    from woodshop import SHADELIGHT
    row=Bay(c,axis)
    part.m.spindle(c,[(.105,.109),(.111,.123),(.127,.121),(.146,.089)],OAK,count=12)
    part.m.spindle(c,[(.012,.078),(.023,.098),(.101,.1),(.114,.091)],SHADELIGHT,count=8,caps=1)
    part.d.spindle(c,[(.005,.081),(.011,.089),(.02,.091),(.027,.082)],BRASS,count=8,caps=0)
    for k in range(4):
        a=k*pi*.5
        v=X*cos(a)+Y*sin(a)
        part.d.pipe(c+v*.086+.013*Z,c+v*.102+.117*Z,.007,IRON,count=6,caps=0)
