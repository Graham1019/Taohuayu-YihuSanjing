"""Crown registration for a single inlet tree. Catalogue geometry, in metres."""
from math import sin,cos
import numpy as np
from stock import Stock

Z=np.array([0.,0.,1.])
# Fixed lakeward direction of this planting, in the local bind frame.
LAKE=np.array([-.689,-.724,-.041])
BARK=(.306,.269,.222)
# Local sequence numbers in the unmodified 900-spray elder. First the
# exposed western shoulder and its next lower limb, then the exposed end
# of the high right fork and the three sheets across its centre.
OPEN=(166,186,196,199,356,364,366,372,486,488,496,621,664,667,668,676,679,692,844)


def norm(x):
    return x/max(np.linalg.norm(x),1.e-12)


def rotate(x,axis,a):
    return x*cos(a)+np.cross(axis,x)*sin(a)+axis*np.dot(axis,x)*(1-cos(a))


def pencil(group,path,radii,flat=False):
    """Light, tapered woody axes going through the actual fork centres."""
    previous=None
    uv=0.
    direction=norm(path[-1]-path[0])
    side=norm(np.cross(direction,LAKE if flat else (Z if abs(direction[2])<.9 else np.array([0.,1.,0.]))))
    if np.linalg.norm(side)<.91:side=norm(np.cross(direction,[1,0,0]))
    verts=[];faces=[]
    for j,(p,r) in enumerate(zip(path,radii)):
        if j:uv+=np.linalg.norm(p-path[j-1])
        tangent=norm(path[min(j+1,len(path)-1)]-path[max(j-1,0)])
        side=norm(side-tangent*np.dot(tangent,side))
        n=norm(np.cross(side,tangent))
        if np.dot(n,LAKE)<0:n=-n
        if j+1==len(path) and r==0:
            verts.append([*p,*n,uv,radii[0],*BARK,32,radii[0]])
            faces.append([previous,previous+1,len(verts)-1])
        else:
            k=len(verts)
            for sign in [-1,1]:
                verts.append([*(p+sign*r*side),*norm(n+.58*sign*side),
                              uv,(sign+1)*radii[0],*BARK,32,radii[0]])
            if j:faces.extend([[previous,previous+1,k+1],[k+1,k,previous]])
            previous=k
    group.add(verts,faces)


def folded(data,level,target,show):
    """Keep the source UVs and corners. Reduce internal edges only."""
    if level==0 or (level==1 and show):
        f=[]
        for j in (0,1,3,4):f.extend([[j,j+1,j+4],[j+4,j+3,j]])
    elif level==1 or (level==2 and show):
        # Three cross sections, same edge silhouettes as the full profile.
        f=[[0,2,5],[5,3,0],[3,5,8],[8,6,3]]
        data=data.copy()
        # Retain a little of the raised rib in the lower-resolution arc.
        data[[3,5],:3]+=.42*(data[4,:3]-.5*(data[3,:3]+data[5,:3]))
    else:
        f=[[0,2,8],[8,6,0]]
    target.add(data,f)


def open_fork(index,source,level,wood,sprays):
    """Turn three smaller tips off a rising, curved twig.

    The points are attached physically and inherit all original phases.
    The new shoulder shares the original leaf axis in the bind frame.
    """
    origin=source[1,:3].astype(float)
    axis=source[7,:3]-origin
    length=np.linalg.norm(axis);d=norm(axis)
    across=source[8,:3]-source[6,:3];size=np.linalg.norm(across)
    w=norm(across)
    up=norm(np.cross(w,d))
    if np.dot(up,source[4,3:6])<0:up=-up
    handed=1 if index%3==1 else -1
    offset=.048*sin(1.473*index)
    stem=[origin,origin+.19*axis+.052*length*Z+offset*across,
          origin+.387*axis+.104*length*Z+.037*handed*across]
    pencil(wood,stem,[.0105,.006,.0028],True)
    for j,(sx,reach,width,roll) in enumerate([
        (-.276,.512,.498,-.63),(.274,.581,.556,.46),(-.053,.585,.54,-.217)]):
        turn=handed*(roll+offset*2.)
        p=stem[j]
        end=origin+(.12*j+reach)*axis+(sx*handed+offset)*across+(.089-.037*j)*length*Z
        if j==2:end+=.119*axis
        slender=norm(end-p)
        side=norm(w-slender*np.dot(slender,w))
        side=rotate(side,slender,turn)
        normal=norm(np.cross(side,slender))
        if np.dot(normal,up)<0:normal=-normal
        span=size*width
        data=source.copy()
        for row in range(3):
            t=row*.5
            mid=4*t*(1-t)
            centre=p+t*(end-p)+(.103*length*Z+.037*normal*span)*mid
            for col in range(3):
                u=col-1
                k=3*row+col
                data[k,:3]=centre+u*side*span*(.253 if row==0 else .5)-normal*(.072*span*mid*abs(u))
                data[k,3:6]=norm(.74*source[k,3:6]+.26*normal+.19*u*side)
        folded(data,level,sprays,False)


def detail_set(stock):
    """Save fine tessellation where the full profile breaks the sky."""
    result=set()
    for i,a in enumerate(stock.sprays):
        p=a.data[:,:3]
        if p[:,2].max()>=12.63 or np.linalg.norm(p[:,:2],axis=1).max()>=7.48:result.add(i)
    return result


def rank(a):
    """Evaluate each fork in space, including its outward reach."""
    p=a.data[:,:3];s=p[1];e=p[7]
    side=p[8]-p[6]
    face=np.cross(e-s,side)
    area=np.linalg.norm(face)
    progress=np.dot(norm(e-s),norm(s-[.6,0,8.8]))
    return .46*area+.49*abs(np.dot(face,LAKE))+.53*progress+.29*(p[:,2].max()-s[2])


def retain(stock,lod):
    if lod<=2:return set(range(len(stock.sprays)))
    keep=set()
    choices=[]
    sheets=np.stack([a.data[:,:3] for a in stock.sprays]).astype(float)
    root=sheets[:,1]
    area=np.cross(sheets[:,7]-root,sheets[:,8]-sheets[:,6])
    for i in range(0,900,4):
        fours=range(i,i+4)
        best=sorted(fours,key=lambda j:-rank(stock.sprays[j]))
        count=2 if lod==3 else 1
        kept=best[:count]
        keep.update(kept)
        # Where the retained surfaces would read edge-on together, keep a
        # second bearing at the same socket. Give the outer branches priority.
        def useful(j):
            distance=np.linalg.norm(root[j,:2])
            divergence=min(np.linalg.norm(np.cross(area[j],norm(area[k]))) for k in kept)
            return (.33+distance*.11)*(.5+divergence)*(.7+.3*abs(norm(area[j])@LAKE))
        extra=max(best[count:],key=useful)
        choices.append((useful(extra),extra))
        for j in fours:
            p=stock.sprays[j].data[:,:3]
            if p[:,2].max()>13.4:keep.add(j)
            if lod==3 and np.linalg.norm(p[:,:2],axis=1).max()>7.82:keep.add(j)
    keep.update(j for _,j in sorted(choices,reverse=True)[:120 if lod==3 else 100])
    return keep


def build(stock,base,lod,parts):
    wood=parts[32];small=parts['shoot'];leaves=parts[33]
    if lod<2:
        skeleton=stock if lod==0 else Stock(base,1)
        for branch in skeleton.bones:wood.patch(branch)
    else:
        skeleton=Stock(base,min(3,lod))
        wood.patch(skeleton.bones[0])
        # All nine major limbs pass through the original six knots.
        # In particular keep knots 2, 3, 4 and 5 where the arms emerge.
        core=Stock(base,2)
        for limb in core.bones:
            if limb.label.startswith('limb.'):wood.patch(limb)
        for arm in stock.bones:
            if not arm.label.startswith('arm.'):continue
            rows=arm.data.reshape(7,6,13)[:,:5]
            path=rows[:,:,:3].mean(axis=1)
            radii=rows[:,0,12]
            joints=[0,2,4,6] if lod==2 else [0,4,6]
            pencil(wood,path[joints],radii[joints],True)
    if lod==0:
        for tiny in stock.end:parts[int(tiny.data[0,11])].patch(tiny)
        for twig in stock.shoots:small.patch(twig)
    else:
        for twig in stock.shoots:
            rows=twig.data.reshape(3,4,13)[:,:3]
            path=rows[:,:,:3].mean(axis=1)
            r=rows[:,0,12].copy()
            if lod==1:pencil(small,path,r,True)
            elif lod==2:pencil(small,path[[0,2]],r[[0,2]],True)
            else:pencil(small,path[[0,2]],[r[0],0.],True)
    active=retain(stock,lod)
    focus=detail_set(stock)
    for j,spray in enumerate(stock.sprays):
        if j not in active:continue
        if j in OPEN and lod<=2:
            open_fork(j,spray.data,lod,small,parts['new'])
        else:
            data=spray.data
            if lod>=3:
                data=data.copy()
                # A little extra coverage offsets smaller sprays removed at this level.
                # Leave the top unchanged and expand from the original socket.
                ratio=.03 if lod==3 else .085
                growth=ratio*np.clip((13.8-data[:,2].max())/1.7,0.,1.)
                data[:,:3]+=growth*(data[:,:3]-data[1,:3])
                boost=.10 if lod==3 else .215
                for row in range(3):
                    c=3*row+1
                    data[[c-1,c+1],:3]+=boost*(data[[c-1,c+1],:3]-data[c,:3])
                    data[c-1:c+2,2]=np.minimum(data[c-1:c+2,2],14.204783)
            folded(data,lod,leaves,j in focus)
