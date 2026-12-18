"""Audit the two sculpted bodies and the compiled Fuxing gate in Blender.

Blender -b FuxingCourts.blend -t 1 --python-exit-code 1 -P check_guardians.py -- OUT.json
To check a staged rebuild, append the root containing cook/ and audit/.
"""
from pathlib import Path
import sys
import json
import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import check_buildings as read


def describe(ob):
    bm=bmesh.new()
    bm.from_mesh(ob.data)
    try:
        assert all(v.is_manifold for v in bm.verts),ob.name
        assert all(e.is_contiguous and e.is_manifold for e in bm.edges),ob.name
        remaining=set(bm.verts)
        queue=[remaining.pop()]
        for v in queue:
            for edge in v.link_edges:
                w=edge.other_vert(v)
                if w in remaining:
                    remaining.remove(w)
                    queue.append(w)
        assert not remaining,ob.name
        volume=bm.calc_volume(signed=True)
        assert .41<volume<.56,(ob.name,volume)
        return dict(vertices=len(bm.verts),faces=len(bm.faces),volume_m3=round(volume,6),
                    euler=len(bm.verts)-len(bm.edges)+len(bm.faces),components=1,
                    manifold=True,oriented=True)
    finally:
        bm.free()


def guardian(ob,tree):
    early=bpy.data.objects[ob['sculpt_source']]
    k=1 if ob.location.x>6.45 else -1
    x=6.45+k*3.044
    stand=.336
    z=26.258
    assert (ob.location-Vector((x,-z,stand))).length<1.e-5
    assert early.matrix_basis==ob.matrix_basis and early.parent==ob.parent and not early.get('wl_asset')
    assert ob.get('wl_asset')=='architecture/fuxing-m'
    high=describe(early)
    shell=describe(ob)
    assert high['euler']==shell['euler']
    assert abs(shell['volume_m3']/high['volume_m3']-1)<.01
    assert shell['faces']<=ob['fit_target']
    top=stand+max(v[2] for v in ob.bound_box)
    assert 1.51<top<1.59
    # Feet are part of the rounded core. Their lowest points must fall
    # into the bed of the stepped pedestal, within the top carving.
    embed=[]
    for a,b in ((-.194*k,.318),(.228,-.185),(-.228,-.185),(.223*k,.306)):
        ok,loc,*_=ob.ray_cast((a,-b,-.2),(0,0,1),distance=.3)
        assert ok
        overlap=.344-(loc.z+stand)
        assert .001<overlap<.023,(ob.name,loc.z)
        embed.append(round(overlap,5))
    def face_depth(h):
        p=tree.ray_cast((x,stand+h,z+.80),(0,0,-1),1.6)[0]
        assert p is not None
        return p[2]-z
    muzzle=face_depth(.944)
    lip=face_depth(.831)
    throat=face_depth(.747)
    chin=face_depth(.702)
    assert muzzle>.513 and .136<min(lip,chin)-throat<.229
    # The tail must be open in silhouette and bounded by the plume and
    # back. Check two solid controls, not simply a ray into empty space.
    def clear(f,h):
        return tree.ray_cast((x-.56,stand+h,z-f),(1.,0,0),1.12)[0] is None
    passes=sum(clear(.344+.005*j,.532+.005*i) for i in range(13) for j in range(8))
    assert passes>42 and not clear(.474,.563) and not clear(.247,.563),passes
    return dict(label=ob.name,core=high,game=shell,origin_eus_m=[x,stand,z],top_m=round(top,5),
                sole_bed_overlap_m=embed,muzzle_front_m=round(muzzle,5),
                mouth_setback_m=round(min(lip,chin)-throat,5),open_tail_hits=passes,tail_rays=104)


def main(dst,stage=None):
    master=Path(bpy.data.filepath)
    read.HERE=master.parent
    if stage:
        read.AUDIT=stage/'audit/architecture'
        read.COOKED=stage/'cook/architecture'
    tree,meta=read.model('fuxing')
    assert master.name==meta['source']
    meta['checks']=read.test('fuxing',tree)
    probe=read.Tests(tree)
    probe.aperture('outer landing',6.45,1.15,26.258,4.04,2.11,2,1.46,(1.,1.))
    meta['checks'].update(probe.results)
    bodies=[guardian(obj,tree) for obj in bpy.data.objects if obj.get('sculpt_source')]
    assert len(bodies)==2
    meta['guardians']=bodies
    dst.write_text(json.dumps(meta,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(meta['triangles'],len(meta['checks']),'checks',bodies)


if __name__=='__main__':
    main(*[Path(v) for v in sys.argv[sys.argv.index('--')+1:]])
