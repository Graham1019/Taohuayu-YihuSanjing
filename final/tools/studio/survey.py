"""Reconstruct calibrated landscape cameras and anchors. Run inside Blender."""
import bpy, sys, csv, json, math
from mathutils import Vector, Matrix
from pathlib import Path
from bpy_extras.object_utils import world_to_camera_view

source=Path(__file__).resolve().parents[2]/'art/survey'
def rows(name):
    return list(csv.DictReader((source/name).read_text(encoding='utf-8-sig').splitlines()))
def select(scene,cam):
    scene.camera=cam
    scene.render.resolution_percentage=100
    scene.render.resolution_x=cam['width_px']
    scene.render.resolution_y=cam['height_px']
    scene.render.pixel_aspect_x=scene.render.pixel_aspect_y=1
def build(dest):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.unit_settings.system='METRIC'
    sc.name='湖面零高程 · 东北天'
    cams=bpy.data.collections.new('复拍镜头 · 36 mm 横向适配')
    pins=bpy.data.collections.new('控制点 · 水面基准，非楼板')
    for c in (cams,pins):sc.collection.children.link(c)
    for item in rows('anchors.csv'):
        o=bpy.data.objects.new(item['id']+' · '+item['name'],None)
        o.empty_display_type='CIRCLE';o.empty_display_size=2
        o.location=(float(item['east_m']),float(item['north_m']),0)
        for k,v in item.items():o[k]=v
        pins.objects.link(o)
    book=json.loads((source/'cameras.json').read_text())
    specs=book['views']; truth={r['frame']:r for r in rows('baseline.csv')}
    pts=rows('lotus.csv'); checks=[]
    for key,s in specs.items():
        c=bpy.data.cameras.new(key); o=bpy.data.objects.new(key,c); cams.objects.link(o)
        o.matrix_world=Matrix(s['matrix_world'])
        o['width_px']=s['width'];o['height_px']=s['height'];o['slate']=s['original']
        c.sensor_fit='HORIZONTAL';c.sensor_width=36.;c.lens=s['lens_mm']
        c.clip_start=s['clip_start_m'];c.clip_end=s['clip_end_m'];c.display_size=.35
    bpy.context.view_layer.update()
    for key,s in specs.items():
        o=cams.objects[key];select(sc,o)
        row=truth[key]
        def pt(p):return Vector((p[0],-p[2],p[1]))
        pos=pt([float(row['eye_'+k]) for k in 'xyz'])
        axis=pt([float(row['dir_'+k]) for k in 'xyz']).normalized()
        err=(pos-o.location).length
        ray=(o.matrix_world.to_3x3()@Vector((0,0,-1))-axis).length
        focal=o.data.lens/36*s['width']
        proj=world_to_camera_view(sc,o,pos+axis*100)
        assert err<.001 and ray<.00001 and abs(focal-s['fx_px'])<.01
        assert abs(proj.x-.5)*s['width']<.1 and abs(proj.y-.5)*s['height']<.1
        checks.append(dict(id=key,eye_error_m=err,axis_error=ray,fx_px=focal,cy_error_px=(proj.y-.5)*s['height']))
        for r in pts:
            if r['source']!='runtime' or r['view']!=key:continue
            p=pt(tuple(float(r[k]) for k in 'xyz'))
            q=world_to_camera_view(sc,o,p)
            r['blender_u_px']=q.x*s['width'];r['blender_v_px']=(1-q.y)*s['height']
    select(sc,cams.objects['K1A1575'])
    for i,key in enumerate(['K1A1575','K1A1566','K1A1558','O02','T02']):
        m=sc.timeline_markers.new(key,frame=i*24+1);m.camera=cams.objects[key]
    dest=Path(dest).resolve()
    if dest.exists():raise FileExistsError(dest)
    dest.parent.mkdir(parents=True,exist_ok=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)
    for name,items in [('checks',checks),('lotus', [p for p in pts if 'blender_u_px' in p])]:
        with dest.with_suffix('.'+name+'.csv').open('w',encoding='utf-8-sig',newline='') as f:
            out=csv.DictWriter(f,list(items[0]));out.writeheader();out.writerows(items)
    print(len(checks),'cameras',len(pins.objects),'anchors',max(abs(r['cy_error_px']) for r in checks),'max vertical centre drift (px)')
if __name__=='__main__':build(sys.argv[sys.argv.index('--')+1])
