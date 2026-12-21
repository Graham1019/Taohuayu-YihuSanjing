"""Local implicit carving in metres. Editable clay retained beside the fitted shell."""
import bpy
import bmesh
import numpy as np
from mathutils import Vector, Euler


class Clay:
    """Brushes operate on a cropped distance grid in right, front, up coordinates."""
    def __init__(self, step=.008):
        self.step = float(step)
        self.lo = np.asarray([-.5381,-.6347,-.0873])
        hi = np.asarray([.5381,.6937,1.3213])
        size = np.ceil((hi-self.lo)/step).astype(int)
        self.shape = size
        self.field = np.full(size, np.inf, dtype=np.float32)
        self.axes = np.ogrid[tuple(slice(0,int(n)) for n in size)]
        self.axes = [(x*s+o).astype(np.float32) for x,o,s in zip(self.axes,self.lo,[step]*3)]

    def region(self, lo, hi):
        start = np.maximum(0,np.floor((lo-self.lo)/self.step).astype(int))
        end = np.minimum(self.shape,np.ceil((hi-self.lo)/self.step).astype(int)+1)
        slices=tuple(slice(int(a),int(b)) for a,b in zip(start,end))
        return self.field[slices], [v[tuple(slices[k] if j==k else slice(None) for k in range(3))]
                                    for j,v in enumerate(self.axes)]

    def merge(self, old, value, k, cut):
        if cut:
            old[:] = np.maximum(old,-value)
            return
        if k>0:
            amount=np.maximum(k-np.abs(old-value),0)
            old[:] = np.minimum(old,value)-amount*amount*(.25/k)
        else:
            np.minimum(old,value,out=old)

    def mass(self, centre, radii, blend=.02, rotation=(0,0,0), *,cut=False):
        c=np.asarray(centre)
        r=np.asarray(radii)
        rot=np.array(Euler(rotation).to_matrix(),dtype=np.float32)
        size=np.abs(rot)@r
        size*=1+(blend+2.5*self.step)/min(radii)
        a,p=self.region(c-size,c+size)
        v=[x-float(z) for x,z in zip(p,c)]
        u=[sum(v[j]*float(rot[j,i]) for j in range(3))/radii[i] for i in range(3)]
        t=np.sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2])
        self.merge(a,(t-1)*min(radii),blend,cut)

    def stroke(self, nodes, blend=.016, *, cut=False):
        for a,b in zip(nodes,nodes[1:]):
            c=np.array(a[:3])
            d=np.array(b[:3])
            v=d-c
            norm=float(v@v)
            if norm<1.e-12:continue
            pad=max(a[3],b[3])+2.5*self.step+blend
            old,axes=self.region(np.minimum(c,d)-pad,np.maximum(c,d)+pad)
            p=[x-float(y) for x,y in zip(axes,c)]
            t=np.clip(sum(x*float(y) for x,y in zip(p,v))/norm,0.,1.)
            f=np.sqrt(sum((q-float(k)*t)**2 for q,k in zip(p,v)))-(a[3]+t*(b[3]-a[3]))
            self.merge(old,f,blend,cut)

    def cut(self,nodes):
        self.stroke(nodes,0.,cut=True)

    def skim(self,nodes):
        """Lay a shallow gouge along the surface without drilling a tunnel.

        Sample the existing implicit model and step along the field gradient
        before each cutting pass. Keep the cutting edge above the zero set.
        """
        p=[]
        for q,r in zip(nodes,nodes[1:]):
            steps=max(1,int(np.linalg.norm(np.subtract(r[:3],q[:3]))/.0095))
            p.extend(np.linspace(q,r,steps,endpoint=False))
        raw=np.array(p+[nodes[-1]])
        p=raw[:,:3].copy()

        def sample(points):
            values=(points-self.lo)/self.step
            loc=values.astype(int)
            d=values-loc
            m=0.
            for i in range(8):
                corner=np.asarray((i&1,(i>>1)&1,(i>>2)&1))
                w=np.prod(np.where(corner,d,1.-d),axis=1)
                m+=w*np.minimum(.06,self.field[tuple((loc+corner).T)])
            return m
        for i in range(9):
            gaps=sample(p)
            offsets=.56*self.step*np.eye(3)
            grad=np.stack([sample(p+h)-sample(p-h) for h in offsets],axis=1)
            r=np.linalg.norm(grad,axis=1)
            n=grad/np.maximum(r[:,None],.001)
            p+=n*np.clip(.0016-gaps[:,None],-.012,.012)
        # Reject slight stalls on the crest instead of leaving a puncture.
        mask=(np.abs(sample(p)-.0016)<.004)&(np.linalg.norm(p-raw[:,:3],axis=1)<.038)
        for i in range(len(p)-1):
            if not (mask[i] and mask[i+1]) or np.linalg.norm(p[i+1]-p[i])>.026:continue
            self.cut([(*p[j],raw[j,3]) for j in (i,i+1)])

    def mesh(self,label):
        """One shared vertex per crossed cell. Each crossing contributes a quad."""
        # Repair ambiguous checkerboard faces before joining neighbouring
        # cells. Swallow only sub-voxel diagonal grooves. A single cell
        # must not send four sheets through the same edge.
        # Close hairline separations left where two strokes just graze.
        # A 1-voxel radius preserves the open tail, jaws and collar return.
        block=self.field.copy()
        for op in (np.minimum,np.maximum):
            for axis in range(3):
                q=np.moveaxis(block,axis,0)
                q[1:-1]=op(q[1:-1],op(q[:-2],q[2:]))
        self.field=np.where((block<=.0005)&(self.field>-.0005),block,self.field)
        for attempt in range(48):
            count=0
            for axis in range(3):
                samples=np.moveaxis(self.field,axis,2)
                sign=samples<0.
                a,b,c,d=sign[:-1,:-1],sign[1:,:-1],sign[1:,1:],sign[:-1,1:]
                where=np.nonzero((a==c)&(b==d)&(a!=b))
                count+=len(where[0])
                if not len(where[0]):continue
                i,j,k=where
                for ii,jj in ((i,j),(i+1,j),(i+1,j+1),(i,j+1)):
                    samples[ii,jj,k]=np.minimum(samples[ii,jj,k],-.17*self.step)
            # Two diagonally opposing corners sharing a cell can also
            # leave a single non-manifold vertex even with 2-face edges.
            # Resolve both occupancies in favour of the solid stone.
            sign=self.field<0.
            code=np.zeros(self.shape-1,dtype='u1')
            corners=[(j&1,(j>>1)&1,(j>>2)&1) for j in range(8)]
            for j,v in enumerate(corners):
                code+=sign[tuple(slice(k,None if k else -1) for k in v)].astype('u1')<<j
            choose=np.zeros(256,dtype=bool)
            for v in (129,66,36,24):choose[v]=choose[255-v]=True
            i,j,k=np.nonzero(choose[code])
            count+=len(i)
            if len(i):
                for x,y,z in corners:
                    sub=i+x,j+y,k+z
                    self.field[sub]=np.minimum(self.field[sub],-.17*self.step)
            if not count:break
        if count:raise ValueError(('Unresolved cells',count))
        samples=self.field
        side=samples<0.
        quads,intersections=[],[]
        for axis in range(3):
            q=np.asarray(np.nonzero(np.diff(side,axis=axis))).T
            end=q.copy()
            end[:,axis]+=1
            a=samples[tuple(q.T)]
            b=samples[tuple(end.T)]
            out=a>0.
            crossing=q.astype(np.float32)
            crossing[:,axis]+=a/(a-b)
            u,v=np.eye(3,dtype=int)[[(axis+1)%3,(axis+2)%3]]
            corners=np.stack([q,q-u,q-u-v,q-v],axis=1)
            corners[out]=corners[out,::-1]
            if (corners<0).any() or (corners+1>=self.shape).any():
                raise RuntimeError('Enlarge clay bounds')
            quads.append(np.ravel_multi_index(corners.transpose(2,0,1),samples.shape))
            intersections.append(crossing)
        idx,inv=np.unique(np.vstack(quads),return_inverse=True)
        loops=inv.ravel()
        v=np.vstack(intersections)
        counts=np.bincount(loops)
        p=np.stack([np.bincount(loops,weights=np.repeat(t,4))/counts for t in v.T],axis=1)
        quads=loops.reshape(-1,4)
        # A short clay polish removes the sub-grid stair without inflating the volume.
        for strength in (.46,.29):
            adjacent=np.roll(quads,-1,axis=1).ravel()
            avg=np.stack([np.bincount(loops,weights=t[adjacent])/counts for t in p.T],axis=1)
            p+=strength*(avg-p)
        # Blender Y points away from the eye. Also reverse the loop order.
        p=(self.lo+p*self.step)*[1.,-1.,1.]
        data=bpy.data.meshes.new(label)
        data.from_pydata(p.tolist(),[],quads[:,::-1].tolist())
        data.polygons.foreach_set('use_smooth',np.ones(len(quads),dtype=np.bool_))
        data.update()
        bm=bmesh.new()
        bm.from_mesh(data)
        validate(bm,label)
        bm.to_mesh(data)
        bm.free()
        data.update()
        return data


def validate(bm,label):
    # Tiny sealed voids can remain inside a carved nose. Remove all isolated chips.
    pending=set(bm.verts)
    loose=[]
    bodies=0
    while pending:
        q=[pending.pop()]
        for v in q:
            for edge in v.link_edges:
                other=edge.other_vert(v)
                if other in pending:
                    pending.remove(other)
                    q.append(other)
        if len(q)<220:loose.extend(q)
        else:bodies+=1
    if loose:bmesh.ops.delete(bm,geom=loose,context='VERTS')
    non_manifold=sum(not e.is_manifold for e in bm.edges)+sum(not v.is_manifold for v in bm.verts)
    if non_manifold or bodies!=1:raise ValueError(('Invalid carved surface',label,non_manifold,bodies))


def fit(source, dest, budget, finish, seed):
    """Collapse a copy in Blender, then put metre UVs and pigment on that result."""
    high=source.data
    low=bpy.data.objects.new('Working copy',high)
    bpy.context.scene.collection.objects.link(low)
    modifier=low.modifiers.new('减面 · 保持轮廓','DECIMATE')
    count=sum(len(f.vertices)-2 for f in high.polygons)
    modifier.ratio=min(1.,budget/max(1,count))
    modifier.use_collapse_triangulate=True
    bpy.context.view_layer.update()
    ev=low.evaluated_get(bpy.context.evaluated_depsgraph_get())
    data=bpy.data.meshes.new_from_object(ev)
    bpy.data.objects.remove(low,do_unlink=True)
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=.00035)
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.normal_update()
    validate(bm,dest.name)
    for e in bm.edges:
        e.smooth=e.is_manifold and e.calc_face_angle(3.14)<.96
    bm.to_mesh(data)
    bm.free()
    data.update()
    data.name=dest.name
    data.materials.clear()
    data.materials.append(finish.material())
    count=len(data.vertices)
    points=np.empty((count,3),'f')
    data.vertices.foreach_get('co',points.ravel())
    loops=np.empty(len(data.loops),'i')
    data.loops.foreach_get('vertex_index',loops)
    faces=loops.reshape(-1,3)
    p=points[faces]
    normal=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
    axis=np.abs(normal).argmax(axis=1)
    uv=np.stack([p[np.arange(len(p)),:,(axis+k)%3] for k in (1,2)],axis=2)
    for old in list(data.uv_layers):data.uv_layers.remove(old)
    layer=data.uv_layers.new(name='石纹 · 米')
    layer.data.foreach_set('uv',uv.astype('f').ravel())
    # Lightly worn ridges and mineral blooms. The runtime supplies all actual shading.
    x,y,z=points.T
    mottled=np.sin(19*x-15*y+5*z+seed)*np.sin(15*z+6*y+seed)
    runoff=np.sin(48*x+5*np.sin(19*y)+3*z)*np.sin(23*y-5*x)
    lime=.936+.034*mottled+.016*runoff
    moss=np.maximum(0,.34-z)*.27
    if 'wl_color' in data.color_attributes:data.color_attributes.remove(data.color_attributes['wl_color'])
    col=data.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
    values=np.stack([lime-moss,lime-.46*moss,lime-.95*moss,np.ones_like(x)],axis=1)
    col.data.foreach_set('color',values.astype('f').ravel())
    dest.data=data
    data.update()


def retain(asset, sculpt, label, position, budget, finish, seed, layer='m'):
    hi=bpy.data.collections.get('70 · 门狮高模 | Editable clay')
    if not hi:
        hi=bpy.data.collections.new('70 · 门狮高模 | Editable clay')
        bpy.context.scene.collection.children.link(hi)
        hi.hide_viewport=True
        hi.hide_render=True
    src=bpy.data.objects.new(label+' · 高模',sculpt.mesh(label+' · 高模'))
    src.location=position
    src.data.materials.append(finish.material())
    hi.objects.link(src)
    asset.mount(src)
    dest=bpy.data.objects.new(label,src.data)
    dest.location=position
    asset.layers[layer].objects.link(dest)
    asset.mount(dest)
    dest['wl_asset']='architecture/'+asset.key+'-'+layer
    dest['sculpt_source']=src.name
    dest['fit_target']=budget
    dest['stone_seed']=seed
    fit(src,dest,budget,finish,seed)
    return dest
