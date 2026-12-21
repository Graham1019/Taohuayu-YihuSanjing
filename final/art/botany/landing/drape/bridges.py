"""Small groups viewed from the east side of the bridge, zero-based addresses.
Every row starts on its own existing twig. The three to six shorter sprays
share the parent seasonal key, and each bends about its attached end.
"""
from math import sin,cos,pi
from atelier import unit,ip,Z,X

# Continue a side shoot on the bearing tangent before letting it bend
# downwards. Each pair describes a real, neighboring droop on the same fork.
# Initial handle and fall in metres, horizontal and vertical end-handle fractions.
LEADS={
    (0,2,2):(.335,.084,.407,.444),
    (0,2,5):(.164,.126,.236,.444),
    (3,2,2):(.133,.014,.307,.512),
    (7,6,2):(.226,.062,.492,.501),
    (7,6,5):(.109,.116,.341,.422),
    (0,4,2):(.174,.045,.357,.462),
    (0,4,5):(.074,.025,.381,.354),
    (3,7,2):(.189,.034,.458,.442),
    (3,7,5):(.114,.088,.347,.517),
}

# Fractions along the measured shoot, lateral travel in its own width,
# twist about the supporting axis, and individual width.
FOLLOW={
    (1,1,4):(
        (.00,.67,-.238, .475,.683),(.17, .94,.212,-.318,.615),
        (.41,1.,-.041,-.482,.609)),
    (7,4,5):(
        (0.,.315,.18,-.171,.782),(.119,.453,-.22, .230,.875),
        (.298,.638,.071, .563,.887),(.506,.817,.212,-.516,.833),
        (.688,1.,-.045,.326,.808)),
    (8,2,2):(
        (0.,.248,.117,-.187,.673),(.184,.439,-.246,-.411,.631),
        (.336,.551,.218,-.284,.729),(.463,.732,-.077,-.073,.621),
        (.628,.866,-.174,-.096,.609),(.771,1.,.041,-.097,.637)),
    (12,2,4):(
        (0.,.268,-.217,.172,.937),(.135,.371,.224,-.194,.934),
        (.247,.541,.136, .618,.893),(.453,.746,-.218,.271,.973),
        (.611,.872,.215,-.489,.919),(.769,1.,-.023,-.117,.926)),
}

# Avoid mapping the round broadleaf template onto the two exposed shoots.
# Socket, end, lateral travel, droop and size all refer to their local fork.
CROWNS={
    (1,4):((0.,.697,.291,.187,.364),(.076,.806,-.324,.299,.328),
           (.191,.927,.048,.355,.38),(.499,1.,-.11,.393,.316)),
    (7,7):((0.,.666,.291,.261,.353),(.074,.922,-.241,.289,.358),
           (.285,.818,.07,.524,.34),(.409,1.,-.056,.136,.338)),
}

def fallen(fork,key,side,width,up,tone,part,mark,send):
    for j,(a,b,x,roll,spread) in enumerate(FOLLOW[key]):
        first=ip(fork,a)
        ray=unit(ip(fork,b)-first)
        across=unit(side-ray*ray.dot(side),ray.orthogonal())
        normal=unit(across.cross(ray))
        yaw=across*cos(roll)+normal*sin(roll)
        arc=[]
        for m in range(6):
            f=m/5
            s=sin(f*pi)
            reach=f*(1.49-.49*f)
            arc.append(ip(fork,a+(b-a)*f)+width*(yaw*(x*reach+.058*s)+normal*(roll*.139*s)))
        send(arc,yaw,width*spread,up,tone,part,4,mark+13*j)

def ceiling(fork,key,v,width,up,tone,part,mark,send):
    across=unit(Z.cross(v),X)
    for j,(a,b,x,drop,spread) in enumerate(CROWNS[key]):
        root=ip(fork,a)
        tip=root.lerp(fork[0]+v*b,.764)+width*(across*x-Z*drop)
        axis=unit(tip-root)
        sideways=unit(across-axis*axis.dot(across))
        turn=.391*sin(.775*mark+j*1.67)
        yaw=sideways*cos(turn)+axis.cross(sideways)*sin(turn)
        arc=[root.lerp(tip,u/5)+width*sin(pi*u/5)*(.091*Z+.196*x*across) for u in range(6)]
        send(arc,yaw,width*spread,up,tone,part,4,mark+11*j)
