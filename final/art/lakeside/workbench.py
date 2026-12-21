"""Rotational sculpture, sheet metal and hand-built skins. Coordinates are east, north, up."""
from pathlib import Path
import sys, random
from math import sin, cos, pi, tau, hypot, exp, sqrt, atan2
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'architecture'))
from woodshop import V,X,Y,Z,Stock,Finish,new_file,save_file,group,daylight,camera,repeat
import bpy

def ease(t):
    return t*t*(3-2*t)

def profile_length(profile):
    yield 0.
    a=0.
    for (r,h,*_),(s,z,*_) in zip(profile,profile[1:]):
        a+=hypot(r-s,h-z)
        yield a

def lozenge(angle,power=2):
    c,s=cos(angle),sin(angle)
    radius=(abs(c)**power+abs(s)**power)**(-1/power)
    return V((radius*c,radius*s,0))

class Clay(Stock):
    def make(self,name,asset,collection,*,parent=None,base=V(),angle=46,edge=0):
        if not self.tints and any(x.painted for x in self.slots):self.tints[0]=(1.,1.,1.)
        ob=self.build(name,None,collection,base=base,angle=angle,bevel=edge)
        # set_sharp_from_angle may turn flat faces into smooth ones. Preserve
        # the explicit face choice, particularly where a stone slab shares a
        # mesh datablock with a rolled metal drain.
        if self.smooth and not all(self.smooth):
            ob.data.polygons.foreach_set('use_smooth',self.smooth)
            ob.data.update()
        if asset:ob['wl_asset']=asset
        if parent:ob.parent=parent
        return ob
    def spin(self,profile,paint,sides=48,*,origin=V(),power=2,adjust=None,tint=None,
             axis=Z,u=X,angle=0,cap=3,soft=True,uvscale=None,cyclic=False):
        """Radius, height and optional material to the following ring.

        The meridian direction may turn back into the cavity. Keep a shared
        seam in position space and one UV break. End caps are radial fans.
        """
        axis=V(axis).normalized()
        v=axis.cross(u).normalized()
        u=v.cross(axis).normalized()
        assert u.length>.99 and min(r[0] for r in profile)>0.
        heights=list(profile_length(profile))
        sides_u=[angle+tau*j/sides for j in range(sides)]
        circles=[lozenge(a,power) for a in sides_u]
        radius=uvscale or max(q[0] for q in profile)
        arc=[0.]
        for c,d in zip(circles,circles[1:]+circles[:1]):arc.append(arc[-1]+radius*(c-d).length)
        rings=[]
        for i,(r,h,*_) in enumerate(profile):
            row=[]
            for j,(a,d) in enumerate(zip(sides_u,circles)):
                p=d*r+Z*h
                if adjust:p=adjust(p,i,a)
                row.append(origin+p.x*u+p.y*v+p.z*axis)
            ids=self.ring(row)
            if tint:
                for idx,a in zip(ids,sides_u):self.tints[idx]=tint(i,a)
            rings.append(ids)
        for i in range(len(profile)-1+int(cyclic)):
            nxt=(i+1)%len(profile)
            a=heights[i]
            b=heights[nxt] if nxt else a+(self.vertices[rings[i][0]]-self.vertices[rings[0][0]]).length
            mat=profile[i][2] if len(profile[i])>2 else paint
            for j in range(sides):
                k=(j+1)%sides
                self.face((rings[i][j],rings[i][k],rings[nxt][k],rings[nxt][j]),
                    ((arc[j],a),(arc[j+1],a),(arc[j+1],b),(arc[j],b)),mat,soft)
        if cyclic:return
        for i,bit in [(0,1),(-1,2)]:
            if not cap&bit:continue
            loop=rings[i] if i==-1 else rings[i][::-1]
            m=profile[i][2] if len(profile[i])>2 else paint
            centre=origin+axis*profile[i][1]
            pivot=self.ring([centre])[0]
            for j,k in zip(loop,loop[1:]+loop[:1]):
                coords=[(0,0)]+[((self.vertices[q]-centre).dot(u),(self.vertices[q]-centre).dot(v)) for q in [j,k]]
                self.face((pivot,j,k),coords,m,False)
        return rings

    def bead(self,p,r,paint,n=10,z=6,*,axis=Z,u=X):
        if isinstance(r,(int,float)):r=(r,r,r)
        a,b,c=r
        if min(r)<=0:raise ValueError(r)
        axis=V(axis).normalized()
        if abs(axis.dot(u))>.997:u=Y
        v=axis.cross(u).normalized();u=v.cross(axis).normalized()
        rings=[]
        for i in range(z):
            theta=pi*((i+.38)/(z-.24)-.5)
            rings.append([p+axis*(c*sin(theta))+(u*(a*cos(tau*k/n))+v*(b*sin(tau*k/n)))*cos(theta) for k in range(n)])
        self.sweep(rings,paint,soft=True,caps=3,lengths=[pi*c*i/(z-1) for i in range(z)])

    def twig(self,path,radii,paint,count=7,up=Z,caps=3):
        rows=[];n=V(up);points=list(map(V,path))
        for i,p in enumerate(points):
            axis=(points[min(len(points)-1,i+1)]-points[max(0,i-1)]).normalized()
            if abs(axis.dot(n))>.985:n=Y if abs(axis.y)<.9 else X
            t=axis.cross(n).normalized()
            n=t.cross(axis).normalized()
            radius=radii[i] if hasattr(radii,'__getitem__') else radii
            rows.append([p+radius*(n*cos(tau*j/count)+t*sin(tau*j/count)) for j in range(count)])
        self.sweep(rows,paint,soft=True,caps=caps)

def datum(name,col,at=(0,0,0),display=.1):
    ob=bpy.data.objects.new(name,None)
    ob.empty_display_type='ARROWS'
    ob.empty_display_size=display
    ob.location=at
    col.objects.link(ob)
    return ob

def coat(name,rgb,kind,part,rough=.48):
    return Finish(name,rgb,kind,rough,part,True)

def hide_proxies(ob,low):
    if low:
        ob.hide_set(True)
        ob.hide_render=True
    return ob

def workspace():
    folder=Path(sys.argv[sys.argv.index('--')+1]).resolve()
    folder.mkdir(exist_ok=True,parents=True)
    return folder
