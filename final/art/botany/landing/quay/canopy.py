"""Crown registration for the original camphor shared by two quay trees. Catalogue geometry, in metres."""
from math import sin,cos
import numpy as np
from stock import Stock

Z=np.array([0.,0.,1.])
# The trees were planted facing almost opposite directions. Both views
# are measured in local space. They stay fixed if the viewer moves.
BANK=np.array([[-.62875612,-.77528122,-.06003977],
               [ .76008071, .64736781,-.05649993]])
LAKE=np.array([-.6973,-.7168,-.010])
BARK=(.306,.269,.222)
# Catalogue L0 spray indices, counted in growth order. These are the long
# blades and the few isolated fans above the two stone-bank shoulders.
# Start by walking along the lower boughs, then the outside of the upper fork.
OPEN=(0,6,84,86,90,102,131,132,169,175,176,178,179,182,186,195,
      216,230,274,356,364,365,380,384,397,438,477,565,578,592,594,
      619,626,636,661,663,664,670,671,672,675,678,679)
# Residual edge-on tips isolated in the side and axial views. For each,
# give the three child twigs their own signed roll (radians), plus the
# offset of each tip as a fraction of the original spray width.
TWISTS={
    46: ((-1.04, 0.52, -0.84),(0.135, 0.0, 0.0)),
    84: ((1.04, -0.96, -1.12),(0.135, 0.0, 0.135)),
    182: ((0.72, -1.4, 1.2),(0.0, 0.135, 0.0)),
    566: ((0.76, -1.08, -0.52),(0.0, 0.0, 0.0)),
    568: ((-0.52, 0.60, -0.94),(0.0, 0.0, 0.135)),
    574: ((-0.04, 0.44, 0.0),(0.0, 0.0, 0.0)),
    576: ((1.0, -0.84, -0.4),(0.0, 0.135, 0.0)),
    578: ((0.88, -1.48, -0.8),(0.0, -0.135, 0.0)),
    579: ((0.0, -0.36, 0.0),(0.0, 0.0, 0.0)),
    664: ((-0.88, 0.8, 1.48),(-0.135, 0.0, -0.135)),
    666: ((0.88, -1.2, -0.64),(0.0, 0.072, 0.0)),
    668: ((0.96, 0.28, 0.76),(-0.135, 0.0, -0.135)),
    669: ((0.0, -0.4, 0.28),(0.0, 0.0, 0.0)),
    670: ((-0.72, 1.4, -1.2),(0.0, -0.072, 0.0)),
    671: ((0.76, -0.56, 1.04),(0.135, 0.0, 0.135)),
    675: ((0.6, 1.08, -0.63),(0.0, 0.0, 0.0)),
    676: ((0.36, -0.6, 0.0),(0.0, 0.0, 0.0)),
    679: ((-0.88, 1.2, 0.44),(0.0, -0.135, 0.0)),
    692: ((0.64, -0.56, 1.16),(0.135, 0.0, 0.135)),
    695: ((-0.48, -0.44, -0.84),(0.0, 0.0, -0.135)),
    836: ((0.64, -0.88, 1.24),(0.072, 0.0, 0.135)),
}
OPEN=tuple(sorted(set(OPEN).union(TWISTS)))
TOP=12.473769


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
        if index in TWISTS:
            rolls,spread=TWISTS[index]
            turn=rolls[j]
            end+=spread[j]*across
            # One high, ascending shoot was masking the gap between crowns.
            if index==675:end-=length*Z*(.03,.10,.09)[j]
            if index==695:end-=length*Z*(.00,.03,.01)[j]
            # The ends of two short upper shoots turn toward opposite
            # openings between adjacent limbs. Offsets are local metres.
            if j==2 and index==568:end+=(-.112,.059,-.050)
            if j==2 and index==675:
                end+=(-.210,.120,-.150)
                width*=.93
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
        # Let the old highest tuft set the skyline. Soften a few rising
        # tips by reducing the rise along the entire twig above its socket.
        if data[:,2].max()>TOP:
            data[:,2]=p[2]+(data[:,2]-p[2])*((TOP-.035-p[2])/(data[:,2].max()-p[2]))
        # This terminal is exposed above the skyline in the whole zoom.
        # Preserve its two middle vertices in the far meshes as well.
        preserve_arc=(index==675 and j==2)
        folded(data,min(level,1) if preserve_arc else level,sprays,False)


def detail_set(stock):
    """Keep folds at the two slender crown edges and in the long side limbs."""
    focus=set()
    for i,s in enumerate(stock.sprays):
        q=s.data[:,:3]
        large=np.linalg.norm(q[7]-q[1])>1.514
        if large or q[:,2].max()>11.58 or np.linalg.norm(q[:,:2]-[.44,.01],axis=1).max()>6.58:
            focus.add(i)
    return focus


def retain(stock,level):
    """Keep one or two supports per original tip, then cover visible gaps.

    Score projected coverage from the two real plantings as well as the
    ends of the other lateral limbs. Give opposing forks independent votes.
    """
    if level<=2:return set(range(len(stock.sprays)))
    keep=set()
    p=np.stack([s.data[:,:3] for s in stock.sprays]).astype(float)
    root=p[:,1]
    axis=p[:,7]-root
    area=np.cross(axis,p[:,8]-p[:,6])
    size=np.linalg.norm(area,axis=1)
    n=area/size[:,None]
    exposure=np.abs(n@BANK.T)
    dist=np.linalg.norm(p[:,:,:2]-[.51,.0],axis=2).max(1)
    height=p[:,:,2].max(1)
    outside=(np.maximum(dist-5.,0)+np.maximum(height-10.55,0)+np.maximum(6.01-p[:,:,2].min(1),0))
    outward=(axis*(root-[.5,.0,8.15])).sum(1)/(np.linalg.norm(root-[.5,.0,8.15],axis=1)+.1)
    score=size*(.41+.23*exposure.max(1)+.36*exposure.min(1))+.59*outside+.43*outward
    extra=[]
    for i in range(0,len(stock.sprays),4):
        options=list(range(i,i+4))
        best=max(options,key=lambda j:score[j])
        keep.add(best)
        options.remove(best)
        def value(j):
            other=np.array([k for k in range(i,i+4) if k in keep])
            alignment=np.abs(n[j]@n[other].T).max()
            spacing=np.linalg.norm(axis[other]-axis[j],axis=1).min()
            return float(score[j]+(.57-.57*alignment)+.56*spacing)
        if level==3:
            second=max(options,key=value)
            keep.add(second)
            options.remove(second)
        extra.extend((value(j),j) for j in options)
    keep.update(np.flatnonzero(height>12.01))
    for _,i in sorted(extra,reverse=True):
        if len(keep)>=(668 if level==3 else 379):break
        keep.add(i)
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
        if j in OPEN:
            open_fork(j,spray.data,lod,small,parts['new'])
        else:
            data=spray.data
            if lod>=3:
                data=data.copy()
                # A little extra coverage offsets smaller sprays removed at this level.
                # Leave the top unchanged and expand from the original socket.
                ratio=.022 if lod==3 else .083
                growth=ratio*np.clip((12.19-data[:,2].max())/1.42,0.,1.)
                data[:,:3]+=growth*(data[:,:3]-data[1,:3])
                boost=(.072 if lod==3 else .188)*np.clip((TOP-data[:,2].max())/.65,0.,1.)
                for row in range(3):
                    c=3*row+1
                    data[[c-1,c+1],:3]+=boost*(data[[c-1,c+1],:3]-data[c,:3])
                    data[c-1:c+2,2]=np.minimum(data[c-1:c+2,2],TOP)
            folded(data,lod,leaves,j in focus)
