"""Metasequoia branchlets at field scale. Run with Blender's Python.

A twig bears opposite short shoots. Each short shoot, in turn, bears pairs
of nearly coplanar linear leaves. The same construction feeds the projected
collection and the individually modelled foreground growth.
"""
from math import sin, cos, pi, sqrt
from random import Random
from atelier import V, X, Y, Z, unit, ip, smooth

# Length of the green bearing twig (m), bow and twist, indexes of older forks.
# Each fork is (node, signed relative reach, yaw from parent axis).
# A missing lateral records the loss of a shoot, not a mirrored second copy.
RECIPES=(
    (.386,.034, .26, ((.24,-.42, .49),(.48, .37,.47))),
    (.407,-.012,-.77, ((.17,-.55, .38),(.17, .35,.81),(.49, .29,.67))),
    (.351,.018,-.34, ((.37,-.41, .83),(.29, .39,.46))),
    (.413,-.028,.23, ((.16, .51, .59),(.34,-.47,.51),(.52, .26,.44))),
    (.382,.013, .78, ((.13, .53, .65),(.13,-.44,.53),(.43,-.35,.69),(.43,.27,.52))),
    (.394,.014,-.31, ((.16,-.42, .73),(.22, .47,.45),(.43,-.31,.49),(.56,.25,.58))),
    (.346,-.032,.45, ((.12, .35, .86),(.24,-.52,.34),(.34, .51,.61),(.56,-.19,.58))),
    (.404,-.016,.67, ((.13, .47, .54),(.13,-.38,.81),(.41,-.39,.67),(.51,.36,.36))),
    (.394,.024,-.64, ((.11,-.53, .56),(.21, .41,.72),(.41,-.37,.43),(.59,.27,.66))),
    (.371,.021, .34, ((.17, .33, .72),(.22,-.54,.43),(.37, .42,.35),(.53,-.28,.75))),
    (.443,-.036,.46, ((.12,-.54, .37),(.15, .48,.53),(.50, .31,.40))),
    (.448,.017,-.39, ((.16, .66, .31),(.24,-.52,.35),(.37, .27,.83),(.57,-.31,.52))),
    (.456,.031,-.61, ((.12,-.54,.61),(.12,.54,.57),(.31,-.63,.31),(.47,.34,.51),(.57,-.29,.55))),
    (.451,-.024,.29, ((.16,-.51,.45),(.19,.51,.63),(.34,.46,.42),(.47,-.52,.61),(.62,.24,.88))),
    (.423,.019,-.23, ((.14,-.47,.83),(.12,.69,.38),(.31,-.41,.51),(.43,.31,.72),(.54,-.31,.41))),
    (.461,-.029,.74, ((.11,-.59,.43),(.17,.51,.47),(.32,-.49,.54),(.41,.42,.32),(.59,-.23,.49)))
)

def axis(path,u):
    return unit(ip(path,min(1.,u+.018))-ip(path,max(0.,u-.018)),Y)

def linear_leaf(pos,front,across,up,sign,apex,length,width,arc):
    """Short petiole, widening belly, soft recurvature and a blunt taper."""
    outward=unit(sign*across+front*apex+.073*up)
    margin=unit(front-outward*front.dot(outward),Y)
    n=unit(outward.cross(margin)*sign,up)
    arch=.56*length*outward+n*(.093*length)
    end=length*(outward*(1.-.16*arc)+n*(.092-arc)+front*.089)
    return (pos-margin*(.273*width), pos+margin*(.273*width),
            pos+arch-margin*(.562*width),pos+arch+margin*(.562*width),
            pos+end*.925-margin*(.331*width),pos+end*.925+margin*(.331*width),
            pos+end), n

def feather(receiver,source,direct,side,span,roll,rng,value,hue):
    """A deciduous rachis and two ranks of paired linear leaves."""
    lateral=unit(direct.cross(Z),side)
    face=unit(lateral.cross(direct),Z)
    bend=rng.uniform(-.16,.147)
    plunge=rng.uniform(-.24,.237)
    spine=[]
    for j in range(7):
        t=j/6
        spine.append(source+span*(t*direct+t*t*(bend*lateral+plunge*face)))
    receiver.bearing(spine,.00079,.00021,value*.963,hue,True)
    # The distal pairs splay less and become shorter.
    count=max(11,round(span/rng.uniform(.00287,.00358)))
    reach=rng.uniform(.011,.01502)
    width=rng.uniform(.00146,.00201)
    twist=rng.uniform(-.59,.62)
    for i in range(count):
        t=.046+.921*(i+rng.uniform(.04,.89))/count
        origin=ip(spine,t)
        forward=axis(spine,t)
        across=unit(forward.cross(face),lateral)
        normal=unit(across.cross(forward),face)
        theta=roll+twist*t+.055*sin(7.32*t)
        a=across*cos(theta)+normal*sin(theta)
        n=unit(a.cross(forward),normal)
        size=(.61+.39*smooth(.0,.22,t))*(1.-.517*smooth(.616,1.,t))
        alpha=.157+.589*t**3+rng.uniform(-.051,.096)
        brightness=value*(.843+.126*t+.081*abs(n.z))
        for sign in (-1,1):
            length=reach*size*rng.uniform(.913,1.07)
            slab,shade=linear_leaf(origin,forward,a,n,sign,alpha+rng.uniform(-.066,.047),
                                   length,width*rng.uniform(.923,1.056),rng.uniform(.057,.227))
            receiver.leaf(slab,shade,sign,brightness*rng.uniform(.87,1.098),hue)

def branchlet(receiver,path,count,roll,density,rng,mother):
    """Short shoots leave the same node in pairs, on changing planes."""
    for i in range(count+1):
        t=.119+.875*(i+rng.uniform(-.147,.213))/count
        root=ip(path,t)
        direction=axis(path,t)
        right=unit(direction.cross(Z),X)
        front=right.cross(direction)
        twist=roll*(t-.29)+rng.uniform(-.23,.21)
        side=right*cos(twist)+front*sin(twist)
        reach=(.077+.044*rng.random())*(1.-.38*smooth(.487,.99,t))
        if not mother:reach*=.878
        flex=.13+.82*t**2
        brightness=rng.uniform(.603,.835)*(.841+.163*t)
        hue=rng.uniform(.177,.84)
        for sign in (-1,1):
            if rng.random()>density or (i==count and sign<0):continue
            along=flex+rng.uniform(-.193,.341)
            away=sign*rng.uniform(.73,1.16)
            if i==count:
                along=2.67
                away*=.317
            dart=unit(along*direction+away*side+front*rng.uniform(-.628,.477))
            feather(receiver,root,dart,side,reach*rng.uniform(.854,1.14),
                    rng.uniform(-.728,.726),rng,brightness,hue)

def draft(receiver,slot):
    """Make the physical mesh, root at local (0,0,0), bearing towards +Y."""
    if slot==0:
        terminal(receiver)
        return
    if slot in (9,11):
        loose=slot==9
        feather(receiver,V((0.,0.,0.)),Y,X,.082 if loose else .069,
                .17 if loose else -.33,Random(7663+slot*29),.783,.57)
        return
    length,bow,roll,boughs=RECIPES[slot]
    rng=Random(43721+slot*7039)
    line=[]
    for j in range(13):
        t=j/12.
        x=t*t*bow+.00423*sin(t*8.51)*sin(t*pi)
        z=.0152*sin(6.27*t+.29)*t-.0163*t*t
        line.append(V((x,length*t,z)))
    receiver.bearing(line,.00374,.00072,.431,.38,False)
    density=(.84 if slot<4 else .932 if slot<12 else .992)
    gap=(.0258 if slot<4 else .0231 if slot<12 else .0219)
    branchlet(receiver,line,round(length/gap),roll,density,rng,True)
    for t,gain,angle in boughs:
        src=ip(line,t)
        tangent=axis(line,t)
        side=unit(tangent.cross(Z),X)
        dart=unit(tangent*cos(angle)+side*(1. if gain>0 else -1.)*sin(angle)
                  +Z*rng.uniform(-.512,.487))
        extent=length*abs(gain)
        bow=rng.uniform(-.21,.227)
        swerve=rng.uniform(-.285,.172)
        nodes=[src+extent*(s*dart+s*s*(side*bow+Z*swerve)) for s in (0,.211,.423,.657,.819,1.)]
        receiver.bearing(nodes,.0022,.00057,.486,.34,False)
        branchlet(receiver,nodes,round(extent/gap),rng.uniform(-.81,.71),density,rng,False)

def terminal(receiver):
    """The least branched downward tip. Ten opposite bearing nodes."""
    rng=Random(3661103)
    path=[V((.024*t*t,.271*t,-.047*t*t+.011*sin(t*5.03)))
          for t in (0.,.174,.337,.527,.689,.826,1.)]
    receiver.bearing(path,.0028,.00053,.427,.38,False)
    branchlet(receiver,path,9,.39,.945,rng,True)
