"""Verify the two saved masters against runtime contacts and sightlines.

Blender -b --factory-startup -t 1 --python-exit-code 1 -P check_quyuan.py -- MASTERS REPORT
The C++ signatures are read as text. No generated C++ or Python is executed.
"""
import json
import re
import sys
from pathlib import Path
from math import sin, cos, tau
import numpy as np
import bpy
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
sys.dont_write_bytecode=True
import registration as reg


def contact_points(source,base,level):
    """Independent reconstruction of the engine's local footprints and planes."""
    expected={'wall':[],'floor':[],'roof':[]}
    counts={key:0 for key in expected}
    z=V((0.,0.,1.))
    for line in source.splitlines():
        m=re.match(r'\s*h\.(floor|roof|wall)\((?:Frame\()?([pa])',line)
        if not m or m.group(2)!=base:continue
        key=m.group(1)
        values=[float(a) for a in re.findall(r'-?\d+(?:\.\d+)?',line)]
        counts[key]+=1
        if key=='wall':
            x,y,bx,by,r,low,high=values
            a,b=V((x,-y,.5*(high+low)-level)),V((bx,-by,.5*(high+low)-level))
            if a==b:
                for p in (a-z*((high-low)*.5),b+z*((high-low)*.5)):
                    for i in range(8):
                        expected[key].append(p+V((r*cos(tau*i/8),r*sin(tau*i/8),0)))
                continue
            dx,dz=r,(high-low)*.5
        else:
            x,y,w,d,h,*rest=values
            slope=rest[0] if rest else 0
            u=-1. if ('-'+base+'.u') in line else 1.
            a=V((x-u*w*.5,-y,h-level-slope*w*.5))
            b=V((x+u*w*.5,-y,h-level+slope*w*.5))
            dx,dz=d*.5,.008
        across=z.cross(b-a).normalized()
        up=(b-a).normalized().cross(across)
        for end in (a,b):
            for i,j in ((-1,-1),(1,-1),(1,1),(-1,1)):
                expected[key].append(end+across*(dx*i)+up*(dz*j))
    return expected,counts


def contacts(source,base,level):
    expected,counts=contact_points(source,base,level)
    summary={}
    for ob in bpy.data.objects:
        if 'wl_role' not in ob:continue
        key=ob['wl_role']
        assert not ob.modifiers and not 'wl_asset' in ob,ob.name
        dst=np.array(expected[key])
        points=np.array([ob.matrix_world@p.co for p in ob.data.vertices])
        assert points.shape==dst.shape,(key,points.shape,dst.shape)
        error=np.linalg.norm(points-dst,axis=1)
        assert error.max()<.00003,(ob.name,float(error.max()))
        summary[key]={'proxies':counts[key],'vertices':len(points),'max_difference_m':float(error.max())}
    assert set(summary)==set(expected)
    return summary


def evaluated():
    graph=bpy.context.evaluated_depsgraph_get()
    pts,tri,emit=[],[],[]
    count=0
    for ob in bpy.context.scene.objects:
        if 'wl_asset' not in ob:continue
        obj=ob.evaluated_get(graph)
        mesh=obj.to_mesh(preserve_all_data_layers=True,depsgraph=graph)
        try:
            assert mesh.uv_layers.active is not None,ob.name
            start=len(pts)
            pts.extend(obj.matrix_world@v.co for v in mesh.vertices)
            mesh.calc_loop_triangles()
            count+=1
            ids={i for i,m in enumerate(mesh.materials) if m['wl_kind']==12}
            for t in mesh.loop_triangles:
                indices=tuple(start+n for n in t.vertices)
                tri.append(indices)
                if t.material_index in ids:emit.append(indices)
        finally:obj.to_mesh_clear()
    tree=BVHTree.FromPolygons(pts,tri,all_triangles=True)
    # Check physical light faces for intersections immediately below their shade.
    emission=visible=0.
    for ia,ib,ic in emit:
        a,b,c=pts[ia],pts[ib],pts[ic]
        n=(b-a).cross(c-a)
        d=n.normalized()
        emission+=n.length*.5
        start=(a+b+c)/3.+d*.0005
        if tree.ray_cast(start,d,.021)[0] is None:visible+=n.length*.5
    return tree,dict(objects=count,triangles=len(tri),emitting_area_m2=emission,
                     unobstructed_at_21mm_m2=visible)


def through(tree,key,x,y,w,h0,h1,axis,level):
    m=reg.CAMERAS[key]['matrix_world']
    eye=V(reg.local([row[3] for row in m],height=level))
    n=39*27
    unoccluded=0
    for i in range(39):
        for j in range(27):
            h=h0+(j+.5)*(h1-h0)/27.
            aim=V((x,y,h-level))
            aim[axis]+=w*((i+.5)/39.-.5)
            ray=aim-eye
            if tree.ray_cast(eye,ray.normalized(),ray.length+9.)[0] is None:
                unoccluded+=1
    return dict(rays=n,through=unoccluded,fraction=round(unoccluded/n,5))


def physical(tree,stage):
    stats={}
    if stage:
        probes={}
        for key in ('K1A1575','K1A1566','K1A1558'):
            probes[key+'.upper']=through(tree,key,2.353,0.,1.62,6.939,8.261,1,reg.STAGE)
            probes[key+'.lower']=through(tree,key,2.859,0.,1.91,2.853,4.524,1,reg.STAGE)
        probes['O02.upper']=through(tree,'O02',0.,-2.461,1.69,6.934,8.211,0,reg.STAGE)
        probes['O02.lower']=through(tree,'O02',0.,-3.172,1.86,2.834,4.423,0,reg.STAGE)
        assert min(d['fraction'] for d in probes.values())>.18,probes
        stats['sightlines']=probes
        distances=[]
        for spec in (reg.UPPER,reg.LOWER):
            w,d,h=reg.tip(spec)
            for i in (1.,-1.):
                for j in (1.,-1.):
                    hit=tree.find_nearest(V((w*i,d*j,h-reg.STAGE)))
                    distances.append(hit[3])
        assert max(distances)<.0001,distances
        stats['max_blade_control_m']=max(distances)
        clear=0
        for x in np.linspace(-1.61,1.61,27):
            for h in np.linspace(.19,.81,15):
                if tree.ray_cast(V((x,-6.,h-reg.STAGE)),V((0,1,0)),10.)[0] is None:clear+=1
        stats['under_apron_clear_of_405']=clear
        assert clear==405,clear
        for x in (-3.036,-1.987,1.987,3.036):
            assert tree.ray_cast(V((x,-6.,.413-reg.STAGE)),V((0,1,0)),3.)[0] is not None
        tests=[(x,.117,0.) for x in (-2.17,-1.03,0.,1.607,2.181)]
        stairs=[(k*(5.16-.282*(j+.5)),.142,(reg.TERRACE-reg.STAGE)*(1-(j+.5)/6))
                for j in range(6) for k in (1.,-1.)]
    else:
        tests=[(x,y,0.) for x,y in ((12.159,.127),(12.159,2.16),(12.159,4.11),(5.91,1.712),(10.1,-3.17))]
        stairs=[]
    for category,points,limit in (('floor',tests,.012),('treads',stairs,.076)):
        if not points:continue
        diffs=[]
        for x,y,h in points:
            p=tree.ray_cast(V((x,y,h+.17)),V((0,0,-1)),.35)[0]
            assert p is not None,(x,y,h)
            diffs.append(abs(p.z-h))
        assert max(diffs)<limit,(category,diffs)
        stats['max_'+category+'_sample_m']=max(diffs)
    return stats


def run(master,dst):
    code=(HERE.parents[1]/'westlake'/'architecture'/'LotusCourt.inl').read_text()
    block=code.split('// BEGIN QY coverage from quyuan.py',1)[1].split('// END QY coverage from quyuan.py',1)[0]
    results={}
    for label,base,level in (('Pavilion','p',reg.STAGE),('Terrace','a',reg.TERRACE)):
        path=master/('Quyuan'+label+'.blend')
        bpy.ops.wm.open_mainfile(filepath=str(path.resolve()),load_ui=False,use_scripts=False)
        assert abs(bpy.context.scene.unit_settings.scale_length-1.)<1e-7
        comparison=contacts(block,base,level)
        tree,report=evaluated()
        report['cpp_wireframes']=comparison
        report.update(physical(tree,base=='p'))
        results[path.name]=report
        print(path.name,json.dumps(report,ensure_ascii=False))
    dst.write_text(json.dumps(results,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')


if __name__=='__main__':run(*[Path(s) for s in sys.argv[sys.argv.index('--')+1:]])
