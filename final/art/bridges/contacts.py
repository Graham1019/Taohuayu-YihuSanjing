"""Check that the evaluated shells in a master form a connected assembly.

Usage: blender -b -t 1 -P contacts.py -- OUT_DIR MASTER.blend [MASTER.blend...]
The six mirrored title plates and decoration instances use separate local
origins. Test each unique carved cap as an assembly. Use runtime cameras
for the fitted relation between independent assets.
"""
from pathlib import Path
import sys,bpy,collections,json
from mathutils import Vector
from mathutils.bvhtree import BVHTree

def examine(objs):
    xyz=[];polys=[];names=[]
    deps=bpy.context.evaluated_depsgraph_get()
    for source in objs:
        obj=source.evaluated_get(deps)
        off=len(xyz)
        names.extend([obj.name]*len(obj.data.vertices))
        xyz.extend(obj.matrix_world @ v.co for v in obj.data.vertices)
        polys.extend([off+j for j in p.vertices] for p in obj.data.polygons)
    parent=list(range(len(xyz)))
    def find(i):
        while i!=parent[i]:
            parent[i]=parent[parent[i]]
            i=parent[i]
        return i
    def close(a,b):
        i,j=find(a),find(b)
        if i!=j:parent[max(i,j)]=min(i,j)
    for p in polys:
        for i in p[1:]:close(p[0],i)
    links={}
    for p in polys:links.setdefault(find(p[0]),[]).append(p)
    def bounds(ids):
        mn=Vector([min(xyz[j][i] for j in ids) for i in range(3)])
        mx=Vector([max(xyz[j][i] for j in ids) for i in range(3)])
        return mn,mx
    nodes={}
    for i,faces in links.items():
        ids=list(set(j for p in faces for j in p))
        lo,hi=bounds(ids)
        rel={k:q for q,k in enumerate(ids)}
        tree=BVHTree.FromPolygons([xyz[j] for j in ids],[[rel[j] for j in p] for p in faces],epsilon=.00002)
        nodes[i]=(lo,hi,tree)
    # Sweep along the bridge, then test the actual polygons. Separate closed
    # solids may meet on a face, including coplanar stone seams. Tolerance
    # is 20 micrometres per AABB before intersection in Blender's BVH.
    active={}
    for i in sorted(nodes,key=lambda key:nodes[key][0].x):
        lo,hi,tree=nodes[i]
        active={j:q for j,q in active.items() if lo.x<=q[1].x+.00002}
        for j,(a,b,ob) in active.items():
            if find(i)==find(j) or lo.y>b.y+.00002 or lo.z>b.z+.00002 or a.y>hi.y+.00002 or a.z>hi.z+.00002:continue
            if tree.overlap(ob):close(i,j)
        active[i]=(lo,hi,tree)
    groups={}
    for key in nodes:groups.setdefault(find(key),[]).append(key)
    rows=[]
    for root,ids in sorted(groups.items(),key=lambda p:len(p[1]),reverse=True):
        lo=Vector([min(nodes[j][0][i] for j in ids) for i in range(3)])
        hi=Vector([max(nodes[j][1][i] for j in ids) for i in range(3)])
        def rt(v):return [round(x,4) for x in (v.x,v.z,-v.y)]
        def vec(v):return list(map(abs,rt(v)))
        rows.append(dict(n=len(ids),objects=dict(collections.Counter(names[j] for j in ids)),center=rt((lo+hi)*.5),size=vec(hi-lo)))
    return dict(shells=len(nodes),sets=len(rows),parts=rows)

if __name__=='__main__':
    out,*files=sys.argv[sys.argv.index('--')+1:]
    Path(out).mkdir(exist_ok=True,parents=True)
    for source in files:
        bpy.ops.wm.open_mainfile(filepath=str(Path(source).resolve()))
        for label,suffixes in [('body',('-s','-m','-d','-f')),('cap',('-cm','-cd','-cf'))]:
            objs=[o for o in bpy.context.scene.objects if o.get('wl_asset','').endswith(suffixes)]
            if not objs:continue
            ret=examine(objs)
            path=Path(out)/(Path(source).stem+'-'+label+'.json')
            path.write_text(json.dumps(ret,ensure_ascii=False,indent=2))
            print('CHECK',path,ret['shells'],ret['sets'])
            if ret['sets']!=1:
                raise ValueError('Review separated assemblies in '+str(path))
