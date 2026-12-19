"""Point the six 4 mm joints all the way around the dressed stair noses."""
from math import sin
import bpy
from fitting import Y, cut, pieces
from east_steps import BOND, SPLITS


def dressed_edges(ob,split,seed):
    """Use sound stone 10 mm either side as the reference for the easing.

    Preserve the split planes and the old loop UVs. Only the two closest
    rows on either side of a joint receive a new arris. Return the paired
    section and its metric V for the mortar bed.
    """
    mesh=ob.data
    left,right=pieces(ob)
    if (len(left.points)!=27*19 or len(right.points)!=27*19 or
            abs(left.hi.y-split+.002)>.00001 or abs(right.lo.y-split-.002)>.00001):
        raise ValueError('Unexpected joint in '+ob.name)
    color=mesh.color_attributes["wl_color"].data
    uv=mesh.uv_layers.active.data
    datum=uv[0].uv.y
    section=[]
    for j in range(27):
        lower=left.points[19*j+16:19*j+19]
        upper=right.points[19*j:19*j+3][::-1]
        along=datum if j==0 else uv[mesh.polygons[18*(j-1)].loop_start+2].uv.y
        section.append((lower,upper,along))
    centre=[(a[0].co+b[0].co)*.5 for a,b,_ in section]
    outward=[Y.cross(b-a).normalized() for a,b in zip(centre,centre[1:])]
    for j,(lower,upper,v) in enumerate(section):
        a,b=lower[0].co.copy(),upper[0].co.copy()
        # Bisector of the actual worn profile, including the undercut.
        n=(outward[max(0,j-1)]+outward[min(25,j)]).normalized()
        for sign,side in ((-1,lower),(1,upper)):
            ease=.00039+.00012*sin(seed+sign+v*52)+.000071*sin(sign*seed+v*98)
            for vertex,amount in zip(side[1:],(.17,1.)):
                t=(vertex.co.y-a.y)/(b.y-a.y)
                p=a.lerp(b,t)-n*(ease*amount)
                vertex.co.x,vertex.co.z=p.x,p.z
                tint=color[vertex.index].color
                lift=.102 if amount==1. else .058
                for k,scale in enumerate((1.,.92,.96)):
                    tint[k]+=lift*scale
        yield ob.matrix_world@a,ob.matrix_world@b,n,v
    mesh.update()


def bed(stock,sections,seed):
    """Press one continuous fillet into both cuts with 0.8 mm side bearing."""
    rows,coords=[],[]
    for j,(a,b,n,v) in enumerate(sections):
        # On the straight tread allow small changes in the depth of pointing
        # between stations. At the lip keep every original profile change.
        a0,b0,n0,v0=sections[max(0,j-1)]
        count=max(1,round((v-v0)/.034))
        for k in range(1,count+1):
            t=k/count
            h=v0+(v-v0)*t
            normal=n0.lerp(n,t).normalized()
            left,right=a0.lerp(a,t),b0.lerp(b,t)
            recess=.00111+.00014*sin(seed+h*38)+.00010*sin(2*seed+h*93)
            strip=[]
            for s in (-1.,-.5,0.,.5,1.):
                depth=recess-.00014*s*s+.00007*sin(57*h-seed)*s
                strip.append(left.lerp(right,.5+.14*s)-normal*depth)
            rows.append(strip)
            coords.append([(p.y,h) for p in strip])
    first=len(stock.vertices)
    width=len(rows[0])
    stock.patch(rows,BOND,soft=True,uv=coords)
    # Close the back and cheeks inside the bed so no ray can see the
    # opposing riser through the joint at grazing angles.
    last=first+(len(rows)-1)*width
    for i in range(width-1):
        ids=(last+i,last+i+1,first+i+1,first+i)
        stock.face(ids,[(stock.vertices[k].y,stock.vertices[k].x) for k in ids],BOND)
    for i in (0,width-1):
        ids=list(range(first+i,last+i+1,width))
        if i:ids.reverse()
        stock.face(ids,[(stock.vertices[k].x,stock.vertices[k].z) for k in ids],BOND)


def apply(work):
    # The six transverse beds and the entire collision incline stay in place.
    cut(bpy.data.objects["东次间 · 登级 · 细缝 · M"],lambda p:p.size.y<.02,12)
    stock=work.add("登级 · 细缝填灰","M")
    for i,split in enumerate(SPLITS):
        ob=bpy.data.objects[f"东次间 · 登级 · 第{i+1}步 · M"]
        seed=2.37*i+.52
        bed(stock,list(dressed_edges(ob,split,seed)),seed)
