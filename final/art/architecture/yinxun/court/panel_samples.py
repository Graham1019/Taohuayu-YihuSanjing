"""Support real baked-light samples on the 44 flat drip plates. No colour changes."""
from math import hypot
import bpy
from mathutils import Vector as V
from mathutils.geometry import delaunay_2d_cdt

def mixture(seq,weights):
    return tuple(sum(v*q[k] for q,v in zip(seq,weights)) for k in range(len(seq[0])))

def front(ob):
    old=ob.data
    old.calc_loop_triangles()
    verts=[tuple(v.co) for v in old.vertices]
    colors=[tuple(v.color) for v in old.color_attributes['wl_color'].data]
    texture=old.uv_layers.active
    triangles={}
    for f in old.loop_triangles:
        triangles.setdefault(f.polygon_index,[]).append(tuple(f.vertices))
    faces=[];chart=[];mats=[]
    def emit(ids,uv,material):
        faces.append(tuple(ids))
        chart.extend(uv[k] for k in ids)
        mats.append(material)
    def insert(pig,ids,w):
        index=len(verts)
        verts.append(mixture([verts[i] for i in ids],w))
        colors.append(mixture([colors[i] for i in ids],w))
        pig[index]=mixture([pig[i] for i in ids],w)
        return index
    def edges(ids):
        return zip(ids,ids[1:]+ids[:1])
    def area(a,b,c):
        return (b[1]-a[1])*(c[2]-a[2])-(b[2]-a[2])*(c[1]-a[1])
    def UV(f):
        return {k:tuple(texture.data[j].uv) for k,j in zip(f.vertices,f.loop_indices)}
    count=len(old.vertices)//26
    if len(old.polygons)!=count*15 or len(old.vertices)!=count*26:raise ValueError('Unexpected panel stock')
    for item in range(count):
        rear,*sides,top,panel=list(old.polygons)[15*item:15*item+15]
        if panel.normal.x<.99999 or top.normal.z<.99999:raise ValueError('Unexpected facing')
        for f in [rear,*sides]:emit(list(f.vertices),UV(f),f.material_index)
        boundary=list(panel.vertices)
        a,b=boundary[0],boundary[-1]
        if list(top.vertices)[-2:]!=[a,b]:raise ValueError('Coping edge')
        uv=UV(panel)
        upper=UV(top)
        # Every old diagonal stays in the planar triangulation so that
        # the piecewise-linear source pigment, not just its range, survives.
        side_edges={tuple(sorted(edge)) for edge in edges(boundary)}
        nodes={}
        for ids in triangles[panel.index]:
            for edge in edges(ids):
                key=tuple(sorted(edge))
                if key in nodes:continue
                l,r=key
                x,y=verts[l],verts[r]
                n=max(1,round(hypot(x[1]-y[1],x[2]-y[2])/.0165))
                if key in side_edges and key!=(a,b):n=1
                mid=[]
                for k in range(1,n):
                    w=((n-k)/n,k/n)
                    m=insert(uv,key,w);mid.append(m)
                    if key==(a,b):upper[m]=mixture([upper[a],upper[b]],w)
                nodes[key]=mid
        # The new vertices on the long upper edge are shared with the
        # horizontal top surface. No T-junctions or extra sheets.
        ll,rr=top.vertices[:2]
        emit((ll,rr,a),upper,top.material_index)
        run=[a]+nodes[(a,b)]+[b]
        for l,r in zip(run,run[1:]):emit((ll,l,r),upper,top.material_index)
        center=verts[boundary[6]]
        for ids in triangles[panel.index]:
            perimeter=[]
            for l,r in edges(ids):
                inner=nodes[tuple(sorted((l,r)))]
                perimeter.append(l)
                perimeter.extend(inner if l<r else reversed(inner))
            pts=list(perimeter)
            p,q,r=(verts[k] for k in ids)
            total=area(p,q,r)
            if total<1.e-9:raise ValueError('Changed panel orientation')
            for iy in range(-4,5):
                for iz in range(1,8):
                    t=(center[0],center[1]+iy*.016,center[2]+.108-iz*.014)
                    w=(area(q,r,t)/total,area(r,p,t)/total,area(p,q,t)/total)
                    if min(w)<=.00001:continue
                    if min(hypot(t[1]-verts[v][1],t[2]-verts[v][2]) for v in pts)<.006:continue
                    if min(area(verts[l],verts[h],t)/hypot(verts[l][1]-verts[h][1],
                        verts[l][2]-verts[h][2]) for l,h in edges(ids))<.0035:continue
                    pts.append(insert(uv,ids,w))
            if len(pts)==3:
                emit(pts,uv,panel.material_index)
                continue
            points=[V(verts[l][1:]) for l in pts]
            line=list(edges(list(range(len(perimeter)))))
            _,_,tris,vmap,_,_=delaunay_2d_cdt(points,line,[],1,1.e-8,True)
            if len(vmap)!=len(pts) or any(len(v)!=1 for v in vmap):
                raise ValueError('Changed constrained points')
            for tri in tris:
                t=tuple(pts[vmap[v][0]] for v in tri)
                if len(t)!=3 or area(*(verts[v] for v in t))<1.e-10:
                    raise ValueError('Degenerate drip face')
                emit(t,uv,panel.material_index)
    mesh=bpy.data.meshes.new('Sampling surface')
    mesh.from_pydata(verts,[],faces)
    for m in old.materials:mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',mats)
    tint=mesh.color_attributes.new(name='wl_color',domain='POINT',type='FLOAT_COLOR')
    tint.data.foreach_set('color',[q for row in colors for q in row])
    tex=mesh.uv_layers.new(name=texture.name)
    tex.data.foreach_set('uv',[q for row in chart for q in row])
    mesh.update()
    import bmesh
    tmp=bmesh.new();tmp.from_mesh(mesh)
    if not all(e.is_manifold and e.is_contiguous for e in tmp.edges):raise ValueError('Open panel')
    tmp.free()
    label=old.name
    ob.data=mesh
    if not old.users:bpy.data.meshes.remove(old)
    ob.data.name=label
    print('Fitted',label,count,'panels,',len(verts)-count*26,'new points')
