"""Late summer to autumn reed plume, inferred at the west foot of Su Causeway."""
from math import sin,cos,pi
from random import Random
from atelier import Sheet,V,Z,orient,unit,gold
KEYS=['goldrush']
LABELS={'goldrush':'芦苇 · 荻穗'}
EVIDENCE='YH-02. _K1A1603, centre opening. Low golden riparian band. Individual stem sizes, species and spacings inferred.'

def create(name,lod,root,materials):
    sh=Sheet(47)
    shafts=(9,8,7,6,5)[lod]
    for j in range(shafts):
        rng=Random(1817297+1531*j)
        u=orient(gold*j)
        v=Z.cross(u)
        foot=u*rng.uniform(.049,.152)-Z*.076
        h=rng.uniform(.703,1.324)
        reach=rng.uniform(.069,.157)
        drift=rng.uniform(.041,.101)
        def stem(t):
            return foot+Z*t*h+u*reach*(.671*t+.419*t*t)+v*drift*t*t
        tone=V((.422,.517,.177)).lerp(V((.592,.466,.231)),rng.random())
        n=(6,5,4,2,1)[lod]
        r=(.0063,.0077,.0092,.0121,.0165)[lod]
        sh.strand([stem(i/n) for i in range(n+1)],[r*(1-.496*i/n) for i in range(n+1)],
                  (5,3,2,1,1)[lod],lambda t,p:tone*(.602+.57*t),part=.762)
        for i in range((8,7,5,3,2)[lod]):
            seat=(.172,.623,.389,.293,.754,.507,.094,.714)[i]
            b=stem(seat)
            leaf=Random(806139+381*j+71*i)
            d=orient(gold*j+3.157*i+leaf.uniform(-.568,.532))
            across=Z.cross(d)
            roll=leaf.uniform(-.847,.853)
            long=leaf.uniform(.207,.461)*(1.19-.39*seat)
            drop=leaf.uniform(.68,1.873)
            wide=(.0113,.013,.015,.019,.027)[lod]*leaf.uniform(.717,1.313)
            step=(8,4,3,2,1)[lod]
            last=None
            pigment=tone*leaf.uniform(.774,1.219)
            for k in range(step+1):
                t=k/step
                q=b+long*(d*(.287*t+.713*t*t)+Z*(1.338*t-drop*t**2.39))
                w=wide*(.306+.72*sin(pi*(.73*t+.12))-.497*t)
                count=2 if lod<2 else 1
                row=[]
                for side in range(count+1):
                    x=side*2/count-1.
                    tip=q+w*(across*x+Z*(roll*x*t+.36*abs(x)))
                    row.append(sh.v(tip,pigment*(.751+.361*t+.137*(1.-abs(x))),(t,.5*x+.5),.762))
                if last:
                    for a in range(count):sh.face(last[a],row[a],row[a+1],last[a+1])
                last=row
        if (j+1)%4==0:continue
        h1=rng.uniform(.143,.251)
        r1=rng.uniform(.019,.073)
        def head(t):
            return stem(1)+Z*h1*(1.19*t-.191*t*t)+u*r1*(.239*t+.817*t*t)
        pale=V((.931,.794,.538)).lerp(V((.691,.514,.293)),rng.random())
        w=(.006,.011,.015,.025,.039)[lod]
        keep=(5,4,3,2,2)[lod]
        sh.strand([head(i/keep) for i in range(keep+1)],
                  [w*(.23+.733*sin(pi*i/keep)) for i in range(keep+1)],
                  (4,3,2,2,1)[lod],pale,part=.821)
        quills=(37,16,6,2,0)[lod]
        for k in range(quills):
            t=(k+.381)/quills*.923
            a=orient(gold*k+.82*t)
            feather=unit(a*(.37+.43*t)+Z)
            apex=head(t)+feather*rng.uniform(.037,.087)*(1.-.46*t)
            sh.strand([head(t),head(t).lerp(apex,.563)+Z*.004,apex],
                      [.00146,.0048,.00062],(2,1,1,1,1)[lod],
                      pale*rng.uniform(.828,1.174),part=.821)
    ob=sh.finish(LABELS[name]+f' · {lod}',root,f'{name}-{lod}',materials)
    ob['部位']='0.762 茎叶、0.821 穗'
    return ob
