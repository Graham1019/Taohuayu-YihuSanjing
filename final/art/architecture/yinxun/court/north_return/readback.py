"""Re-open the actual pavilion, audit anchors, light faces, roof contacts and sightlines."""
import json,sys
from pathlib import Path
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART),str(ART/'yinxun')]
import bpy
from mathutils.bvhtree import BVHTree
import check_quyuan as core
import registration as reg
from stamp import pieces

def require(ok,k):
    if not ok:raise ValueError(k)

def contact(report):
    prefix='北返 · 下檐 · '
    keys={'cast':'下檐 · 北瓦 · M','roll':prefix+'筒瓦 · D','pan':prefix+'板瓦 · D',
        'plate':prefix+'滴水 · D','bead':prefix+'滴水下沿 · F','hipR':'下檐 · 东转角 · S',
        'hipL':'下檐 · 北转角 · S','bed':'下檐 · 北坡 · S'}
    counts={'cast':39,'roll':39,'pan':38,'plate':38,'bead':38}
    data={}
    for k,key in keys.items():
        ob=bpy.data.objects[key]
        points=[ob.matrix_world@p.co for p in ob.data.vertices]
        faces=[];ids=[];indices=set()
        for item in pieces(ob):
            if k=='cast' and ob.data.materials[item.faces[0].material_index]['wl_kind']!=7:continue
            i=round(2.*item.c.x/.2315)
            indices.add(i)
            faces.extend(f.vertices[:] for f in item.faces)
            ids.extend([i]*len(item.faces))
        if k in counts:
            require(indices==set(range(1-counts[k],counts[k],2)),'Unexpected spacing '+k)
        data[k]=BVHTree.FromPolygons(points,faces),ids
    def pairs(k,l):
        a,b=data[k],data[l]
        return {(a[1][i],b[1][j]) for i,j in a[0].overlap(b[0])}
    summary={}
    for k,l in [('cast','roll'),('pan','plate'),('plate','bead'),('roll','pan'),('cast','plate'),
                ('roll','hipR'),('roll','hipL'),('pan','hipR'),('pan','hipL'),('roll','bed'),('pan','bed')]:
        fit=pairs(k,l)
        name=k+'-'+l
        summary[name]=[len(fit),sorted(set(a/2 for a,b in fit))]
        if (k,l) in [('cast','roll'),('pan','plate'),('plate','bead')]:
            require(len(fit)==counts[k] and all(a==b for a,b in fit),name)
        if l in {'hipL','hipR'}:require(len(fit)>=8,'Missing hip '+k)
    report['north_intersections']=summary

def main(out):
    p=Path(bpy.data.filepath)
    require(p.name=='QuyuanPavilion.blend','Master')
    require(abs(bpy.context.scene.unit_settings.scale_length-1.)<1e-7,'Units')
    paths=list(bpy.utils.blend_paths(absolute=False))
    require(not any(v.startswith('/') and not v.startswith('//') for v in paths),'Machine-dependent link')
    code=(ART.parents[1]/'westlake/architecture/LotusCourt.inl').read_text()
    block=code.split('// BEGIN QY coverage from quyuan.py',1)[1].split('// END QY coverage from quyuan.py',1)[0]
    comparison=core.contacts(block,'p',reg.STAGE)
    tree,report=core.evaluated()
    report['cpp_wireframes']=comparison
    report.update(core.physical(tree,True))
    if '北返 · 下檐 · 筒瓦 · D' in bpy.data.objects:contact(report)
    print(json.dumps(report,ensure_ascii=False),flush=True)
    Path(out).write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
if __name__=='__main__':main(sys.argv[sys.argv.index('--')+1])
