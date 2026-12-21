"""Read an edited Blender master and write lossless intermediate loop triangles.

The geometry is evaluated in Blender coordinates. World-axis conversion, indexing
and quantization are *only* done by cook.py. No save, apply or edit to the master.
"""
import sys,json,hashlib,re,math
from collections import defaultdict
from pathlib import Path
import bpy,numpy as np

def array(items,prop,size=1,dtype='f'):
    a=np.empty((len(items),size),dtype=dtype)
    items.foreach_get(prop,a.reshape(-1))
    return a
def color(m):
    if 'wl_srgb' in m:return list(map(float,m['wl_srgb']))[:3]
    return [c*12.92 if c<=.0031308 else 1.055*c**(1./2.4)-.055 for c in m.diffuse_color[:3]]
def channels(mesh,name,field,size,vert,poly,corner):
    attrib=mesh.attributes.get(name)
    if attrib is None:return None
    return array(attrib.data,field,size)[{'POINT':vert,'FACE':poly,'CORNER':corner}[attrib.domain]]
def thaw_pose(ob,graph):
    """Evaluate the actual wet/slumped shape through the same modifiers."""
    name=ob.get('wl_thaw')
    if not name:return None
    block=ob.data.shape_keys.key_blocks[name]
    # Work on the opened export copy. Preserve the saved preview slider.
    try:
        block.value=1.
        graph.update()
        obj=ob.evaluated_get(graph)
        temp=obj.to_mesh(preserve_all_data_layers=True,depsgraph=graph)
        try:return (array(temp.vertices,'co',3),array(temp.loops,'vertex_index',1,'i'))
        finally:obj.to_mesh_clear()
    finally:
        block.value=0.
        graph.update()
def describe(ob,graph):
    name=ob.get('wl_thaw')
    if name:
        key=ob.data.shape_keys.key_blocks[name]
        preview=key.value
        try:return capture(ob,graph,thaw_pose(ob,graph))
        finally:
            key.value=preview
            graph.update()
    return capture(ob,graph,None)
def capture(ob,graph,thaw):
    obj=ob.evaluated_get(graph)
    mesh=obj.to_mesh(preserve_all_data_layers=True,depsgraph=graph)
    if mesh is None:raise ValueError(f'No evaluated mesh for {ob.name}')
    try:
        mesh.calc_loop_triangles()
        if not mesh.loop_triangles:raise ValueError(f'Empty evaluated mesh: {ob.name}. Realize instances for export.')
        mat=np.array(obj.matrix_world,dtype=np.float64)
        det=np.linalg.det(mat[:3,:3])
        if abs(det)<1e-11:raise ValueError('Singular object '+ob.name)
        corners=array(mesh.loop_triangles,'loops',3,'i')
        if det<0:corners=corners[:,[0,2,1]]
        ix=corners.reshape(-1)
        tri=array(mesh.loop_triangles,'polygon_index',1,'i').ravel()
        face=np.repeat(tri,3)
        vert=array(mesh.loops,'vertex_index',1,'i').ravel()[ix]
        p=(array(mesh.vertices,'co',3)@mat[:3,:3].T+mat[:3,3])[vert]
        n=array(mesh.corner_normals,'vector',3)[ix]@np.linalg.inv(mat[:3,:3])
        n/=np.maximum(np.linalg.norm(n,axis=1)[:,None],1.e-20)
        # Preserve per-loop seams and the native OpenGL V convention. Derive
        # a metre-scaled plane for procedural curves without a texture layer.
        uv=mesh.uv_layers.active
        if uv:
            coord=array(uv.data,'uv',2)[ix]
        else:
            axis=np.argmax(abs(n.reshape(-1,3,3).mean(1)),axis=1).repeat(3)
            coord=np.column_stack((np.where(axis==0,p[:,1],p[:,0]),np.where(axis==2,p[:,1],p[:,2])))
        slot=array(mesh.polygons,'material_index',1,'i').ravel()[face]
        materials=[]
        for m in mesh.materials:
            if not m or 'wl_kind' not in m:
                raise ValueError('Unmapped material on '+ob.name+': '+str(m))
            materials.append(dict(name=m.name,kind=int(m['wl_kind']),part=float(m.get('wl_part',-1)),
                                  srgb=color(m),rough_preview=float(m.roughness)))
        if not materials:raise ValueError('No material on '+ob.name)
        base=np.array([r['srgb']+[r['kind'],r['part']] for r in materials],dtype='f')[slot]
        paint=channels(mesh,'wl_color','color',4,vert,face,ix)
        part=channels(mesh,'wl_part','value',1,vert,face,ix)
        if paint is not None:base[:,:3]*=paint[:,:3]
        if part is not None:base[:,4:5]=part
        if thaw is not None:
            dry,order=thaw
            if not np.all((base[:,3]==26)&(base[:,4]==337)):
                raise ValueError('Thaw requires Snowdrift/337')
            if len(dry)!=len(mesh.vertices) or not np.array_equal(order,array(mesh.loops,'vertex_index',1,'i')):
                raise ValueError('Shape-dependent topology in '+ob.name)
            delta=p-(dry[vert]@mat[:3,:3].T+mat[:3,3])
            if np.abs(delta).max()>.125:raise ValueError('Snow movement outside +/-125 mm in '+ob.name)
            base[:,:3]=.5+delta*4.
        # Tangent generation uses Blender MikkTSpace for fully triangulated
        # objects. The cooker has a per-triangle metric fallback for n-gons.
        tan=np.zeros((len(ix),4),dtype='f')
        if uv and all(f.loop_total<=4 for f in mesh.polygons):
            try:
                mesh.calc_tangents(uvmap=uv.name)
                tan[:,:3]=array(mesh.loops,'tangent',3)[ix]@mat[:3,:3].T
                tan[:,3]=array(mesh.loops,'bitangent_sign',1)[ix,0]*np.sign(det)
                mesh.free_tangents()
            except RuntimeError:
                pass
        info=dict(name=ob.name,source=ob.data.name,triangles=len(tri),materials=materials,explicit_uv=bool(uv),
                  modifiers=[m.type for m in ob.modifiers],mirrored=bool(det<0),transform=mat.tolist())
        return np.column_stack((p,n,coord,base,tan)).astype('<f4'),info
    finally:obj.to_mesh_clear()
def main(dst):
    scene=bpy.context.scene
    if abs(scene.unit_settings.scale_length-1.)>1e-6:raise ValueError('Expected 1 metre per unit')
    path=Path(bpy.data.filepath)
    graph=bpy.context.evaluated_depsgraph_get()
    groups=defaultdict(list)
    for o in sorted(scene.objects,key=lambda o:o.name):
        if 'wl_asset' in o:groups[str(o['wl_asset'])].append(o)
    if not groups:raise ValueError('No wl_asset objects in active scene '+scene.name)
    for name,objects in sorted(groups.items()):
        if not re.fullmatch(r'[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)+',name):raise ValueError(name)
        meta={'id':name,'version':1,'axis':'E,N,U','unit_m':1,
              'source':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
              'blender':bpy.app.version_string,'objects':[]}
        data=[]
        for ob in objects:
            a,d=describe(ob,graph)
            meta['objects'].append(d);data.append(a)
        target=dst/(name+'.wlx')
        target.parent.mkdir(exist_ok=True,parents=True)
        with target.with_suffix('.tmp').open('wb') as f:
            np.savez(f,loops=np.concatenate(data),meta=json.dumps(meta,ensure_ascii=False,sort_keys=True))
        target.with_suffix('.tmp').replace(target)
        print('WLX',name,len(data),'objects',sum(len(a)//3 for a in data),'triangles',flush=True)
if __name__=='__main__':main(Path(sys.argv[sys.argv.index('--')+1]).resolve())
