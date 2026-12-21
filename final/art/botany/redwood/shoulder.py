"""One exposed fork below the crown. Four cuffs share a single skin.

Measurements are in millimetres in a local frame attached to the wood.
The cuffs repeat their seam vertices only for cylindrical bark coordinates.
"""
from math import cos,sin,tau
from collections import defaultdict
from atelier import V,unit

def mean(points):
    return sum(points,V())/len(points)

def shoulder(sheet,cuffs):
    """Build a common shoulder around the three shoots of the old spur."""
    def centre(ids):
        return mean([V(sheet.p[i]) for i in ids[:-1]])
    foot,tip,right,left=map(centre,cuffs)
    z=unit(tip-foot)
    across=right-left
    x=unit(across-z*across.dot(z))
    y=z.cross(x)
    origin=foot.lerp(tip,.537)
    def local(a,b,c):
        return origin+.001*(a*x+b*y+c*z)
    # The junction is a closed outer loop divided by two raised seams.
    # Each seam joins two shoots. The outline joins them to the parent.
    rim=[(1.76,1.54,.44),(.97,1.959,.10),(.09,2.12,.03),(-.91,2.021,.63),
         (-1.62,1.604,1.51),(-2.53,1.56,1.21),(-3.27,1.29,.98),
         (-3.833,.816,1.11),(-4.013,.026,1.28),(-3.817,-.693,1.25),
         (-3.336,-1.204,1.14),(-2.613,-1.49,1.36),(-1.69,-1.567,1.73),
         (-.818,-1.971,.854),(.058,-2.075,.02),(.947,-1.963,.12),
         (1.69,-1.508,.52),(2.591,-1.49,.23),(3.44,-1.334,.21),
         (4.107,-.771,.07),(4.309,.005,.26),(4.092,.684,.24),
         (3.512,1.251,.268),(2.662,1.54,.451)]
    paths=[local(*p) for p in rim]+[local(*p) for p in (
        (-1.76,.816,2.718),(-1.823,.017,3.147),(-1.77,-.793,2.771),
        (1.828,-.832,1.66),(1.907,-.013,2.036),(1.822,.819,1.664))]
    sections=[list(range(24)),[0,1,2,3,4,24,25,26,12,13,14,15,16,27,28,29],
              [16,17,18,19,20,21,22,23,0,29,28,27],
              [4,5,6,7,8,9,10,11,12,26,25,24]]
    sizes=[len(cuff)-1 for cuff in cuffs]
    if sizes!=[9,9,6,6]:
        raise ValueError('Recheck the four sweeps on the landing fork')
    warm=mean([V(sheet.colors[i][:3]) for i in cuffs[0][:-1]])
    first=len(sheet.p)
    start=len(sheet.faces)
    for arm,(cuff,seq) in enumerate(zip(cuffs,sections)):
        # Align the seams to the original rings by cyclic correspondence.
        base=centre(cuff)
        n=len(seq)
        count=len(cuff)-1
        end=mean([paths[i] for i in seq])
        radial=unit(V(sheet.p[cuff[0]])-base)
        axis=unit(unit(V(sheet.p[cuff[1]])-base).cross(unit(base-V(sheet.p[cuff[-2]]))))
        if axis.dot(z)<0:axis.negate()
        side=axis.cross(radial)
        r=sum((V(sheet.p[i])-base).length for i in cuff[:-1])/count
        rays=[radial*cos(tau*i/n)+side*sin(tau*i/n) for i in range(n)]
        def fit(shift):
            return sum(ray.dot(paths[seq[(i+shift)%n]]-end) for i,ray in enumerate(rays))
        k=max(range(n),key=fit)
        seq=seq[k:]+seq[:k]
        prior=cuff
        direction=-1. if arm else 1.
        tint=[V(sheet.colors[i][:3]) for i in cuff[:-1]]
        extent=sheet.uv[cuff[-1]][1]
        part=sheet.part[cuff[0]]
        arc=sheet.uv[cuff[0]][0]
        for t in (.196,.413,.606,.793,.915,1.):
            row=[]
            for j in range(n+1):
                i=seq[j%n]
                ray=rays[j%n]
                source=base+r*ray
                u=(j%n)*count/n
                pigment=tint[int(u)].lerp(tint[(int(u)+1)%count],u%1.)
                phase=V((1.066,.987,.927)) if i<24 else V((.77,.681,.614))
                pigment=pigment.lerp(warm*phase,t*t*(3.-2.*t))
                # Keep a continuous tangent as each shoot leaves its cuff.
                p=source.lerp(paths[i],t)
                if t<1.:
                    move=paths[i]-source
                    p-=(move-axis*move.dot(axis))*(.6*t*(1.-t)**2)
                    p+=ray*(.000133*sin(t*3.141593))
                else:p=paths[i]
                uv=(arc+direction*t*(base-end).length,j*extent/n)
                row.append(sheet.v(p,pigment,uv,part))
            m=len(prior)-1
            j=k=0
            while j<m or k<n:
                a,b=(j+1)*n,(k+1)*m
                if a==b:quad=prior[j],prior[j+1],row[k+1],row[k]
                elif a<b:quad=prior[j],prior[j+1],row[k]
                else:quad=prior[j],row[k+1],row[k]
                sheet.face(*(quad[::-1] if arm else quad))
                j+=a<=b
                k+=b<=a
            prior=row
    # Area-independent shared normals include each side of the UV seam
    # and the two concave ridges at the base of the companion shoots.
    normals=defaultdict(lambda:V())
    for face in sheet.faces[start:]:
        for j,i in enumerate(face):
            p=V(sheet.p[i])
            a=unit(V(sheet.p[face[(j+1)%len(face)]])-p)
            b=unit(V(sheet.p[face[j-1]])-p)
            normals[sheet.p[i]]+=unit(a.cross(b))*a.angle(b,0.)
    for i in range(first,len(sheet.p)):
        sheet.normals[i]=tuple(unit(normals[sheet.p[i]]))
