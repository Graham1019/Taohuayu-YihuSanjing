"""Re-seat the exposed hall courses on the original southern half-hip."""
from math import sin,cos,pi
from random import Random
from collections import defaultdict
from dataclasses import replace
import bpy
from fitting import V,X,Y,Z,dist,pieces,cut
from east_arcs import bridge

def sheet(stock,path,pigments,values,stains):
    """Keep the fine gauge by the eave. Join 18 spans to 12 past it."""
    prev=None
    for j,row in enumerate(path):
        ids=stock.ring(row)
        for k,index in enumerate(ids):stock.tints[index]=stains[j][k]
        if prev is not None:
            a=len(prev)-1
            b=len(ids)-1
            if a==b:sections=[(prev,ids)]
            elif (a,b)==(18,12):
                sections=[(prev[i*3:i*3+4],ids[i*2:i*2+3]) for i in range(6)]
            else:raise ValueError('Unexpected arc split')
            coord=dict(zip(prev,values[j-1]));coord.update(zip(ids,values[j]))
            for lower,upper in sections:
                for face in bridge(lower,upper):
                    stock.face(face,[coord[i] for i in face],pigments[j-1],True)
        prev=ids

def lay(stock,roof,clays,x,stops,radius,rng):
    roll=radius is not None
    run=roof.run
    inbound=abs(x)<=roof.crown
    def end(q):
        # Stop short at the main ridge or follow the diagonal blade. The
        # drain beside the gable terminates entirely in its lower return.
        if inbound:return .986*run
        return run*roof.hip_end*(roof.width-abs(q))/(roof.width-roof.crown)
    top=end(x)
    if not roll:
        n=max(1,round((top+.052)/.231))
        stops=[-.052+(top+.052)*j/n+rng.uniform(-.022,.022) for j in range(1,n)]
    start=-.053 if roll else -.051
    palette=rng.choice(clays)
    points=[(start,0.)]
    choices=[]
    for u in stops:
        h=rng.uniform(.009,.0115) if roll else rng.uniform(.006,.009)
        colour=rng.choice(clays) if rng.random()<.62 else palette
        if not .024<u<top-.03:raise ValueError((x,u,top))
        points.extend(((u-.004,rng.uniform(-.001,.001)),(u+.001,h*.88)))
        choices.extend((colour,colour))
        if roll and u<.815:
            points.append((u+.006,h))
            choices.append(colour)
    points.append((top,0.))
    choices.append(palette)
    rows=[]
    tint=[]
    widths=[]
    phase=rng.uniform(-1.8,1.8)
    for j,(s,bump) in enumerate(points):
        # Change density on a long face, never on an overlap.
        n=(18 if s<=.821 else 12) if roll else 4
        row=[]
        pigment=[]
        for k in range(n+1):
            f=k/n
            if roll:
                dx=-(radius+bump)*cos(pi*f)
                lift=(radius+bump)*sin(pi*f)-.003
            else:
                dx=.065*(2.*f-1.)
                lift=.0145+.018*(2.*f-1.)**2+bump
            q=x+dx
            u=s
            if not inbound:
                # Bend the last few laps towards their diagonal bed, even
                # on the very short outer rolls. Avoid a kink in the rim.
                u+=max(0.,s/top)**2*(end(q)-top)
            t=u/run
            a=roof.at(q,t)
            pitch=(roof.at(q,t+.0002)-roof.at(q,t-.0002)).normalized()
            p=a+V((0.,-pitch.z,pitch.y))*lift
            if j==0:
                p=roof.at(q,0.)+Y*start+Z*(lift-.015)
            row.append(p)
            wash=.983+.018*(f-.5)-.029*(s<.03)-(.012 if roll else .092)*(1.-abs(2*f-1))**2
            pigment.append((wash,.998*wash,.994*wash))
        rows.append(row);tint.append(pigment)
        if roll:widths.append([phase+(k/n-.5)*pi*(radius+.004) for k in range(n+1)])
        else:widths.append([phase+v for v in dist(row)])
    ref=[r[len(r)//2] for r in rows]
    arc=list(dist(ref))
    values=[]
    for j,row in enumerate(rows):
        offset=0.
        coords=[]
        for k,v in enumerate(widths[j]):
            p=row[k]
            at=points[j][0]
            if not inbound:
                offset=max(0.,at/top)**2*(end(p.x-roof.row.c.x)-top)
            coords.append((arc[j]+offset,v))
        values.append(coords)
    sheet(stock,rows,choices,values,tint)

def roofwork(work,hall,pitch,mouth,centres,clays):
    old=bpy.data.objects[mouth+'F']
    overlap=defaultdict(list)
    first=hall.at(0.,0.).y
    for p in pieces(old):
        i=round((p.c.x-hall.row.c.x)/pitch)
        if i>0:continue
        if len(p.points)!=12:raise ValueError('Changed old rebates')
        overlap[i].append(p.lo.y-first+.006)
    # Only the measured hall slope receives these IDs. Wall coping
    # inherits the basic fired clay (507). Keep colour and kind intact.
    def numbered(part):
        return [replace(c,name=c.name.replace(' · 507 ',f' · {part} '),part=float(part)) for c in clays]
    crowns,troughs=numbered(535),numbered(536)
    rolls=work.part('南檐 · 筒瓦','D')
    pans=work.part('南檐 · 仰瓦','D')
    for i,(_,r) in sorted(centres.items()):
        rng=Random(6397+1741*i)
        lay(rolls,hall,crowns,i*pitch,sorted(overlap[i]),r,rng)
        if i<0:lay(pans,hall,troughs,(i+.5)*pitch,None,None,rng)
    cut(old,lambda p:p.c.x<hall.row.c.x+.001,284)
    cut(bpy.data.objects[mouth+'D'],lambda p:p.c.x<hall.row.c.x+.001 and
          len(p.points)%6==0 and len(p.faces)%5==0,20)
