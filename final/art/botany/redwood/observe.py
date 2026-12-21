"""Blender-only source inspection for the original Grove and Quyuan Dawn masts.

The existing material preview is kept for near/far comparison. No changes are
saved into the opened .blend. Use the custom GL survey for acceptance.
"""
from pathlib import Path
import argparse
import sys
import bpy
from mathutils import Vector

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('source',help='Root key before -LOD e.g. spire, qy-dawn')
    parser.add_argument('dest',type=Path)
    parser.add_argument('--lod',default=0,type=int)
    parser.add_argument('--shots',nargs='+',default=['islet','side','winter','crown','base'])
    parser.add_argument('--samples',default=6,type=int)
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    dest=args.dest.resolve()
    dest.mkdir(exist_ok=True,parents=True)
    key=f"botany/{args.source}-{args.lod}"
    s=bpy.context.scene
    models=[o for o in s.objects if o.get('wl_asset')==key]
    if args.source=='qy-dawn':
        models+=[o for o in s.objects if o.get('wl_asset')==f'botany/qy-dawn-tips-{min(args.lod,3)}']
    assert models,key
    for o in s.objects:
        if o.type not in ('CAMERA','LIGHT'):
            o.hide_render = o not in models
    for coll in bpy.data.collections:
        coll.hide_render=False
    s.render.engine='CYCLES'
    s.cycles.device='CPU'
    s.cycles.samples=args.samples
    s.cycles.use_denoising=False
    s.cycles.max_bounces=1
    s.cycles.diffuse_bounces=1
    s.cycles.transparent_max_bounces=42
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGB'
    s.render.film_transparent=False
    lens=bpy.data.cameras.new('Inspection')
    lens.type='ORTHO'
    camera=bpy.data.objects.new('Inspection',lens)
    s.collection.objects.link(camera)
    s.camera=camera
    # Approximate view from the opposite shore expressed in prototype space.
    sys.dont_write_bytecode=True
    here=Path(__file__).resolve().parent
    sys.path[:0]=[str(here),str(here.parent)]
    from habit import SHORES
    shore=SHORES.get(args.source,SHORES['qy-dawn'])
    settings={
        'islet':((0,0,8.75),shore,18.92,600,1250),
        'winter':((0,0,8.75),shore,18.92,600,1250),
        'side':((0,0,8.75),(shore[1],-shore[0],-.116),18.92,600,1250),
        'crown':((.0,.0,13.291),shore,5.95,1072,912),
        'base':((0,0,.273),(.49,-1.,.241),2.84,1024,745),
        'arm':((1.6,.0,4.),(1.,.362,.117),5.571,1024,692)}
    if args.source=='qy-lee':
        for name in ('islet','side','winter'):
            target,ray,span,w,h=settings[name]
            settings[name]=((.34,-.17,9.14),ray,20.24,w,h)
        settings['crown']=((.623,-.269,15.97),shore,7.64,1072,912)
        settings['base']=((0,0,.239),(.698,-.717,.28),2.66,1024,745)
    for slot in args.shots:
        if slot=='macro':
            settings[slot]=(s['macro_focus'],s['macro_normal'],s['macro_span'],1160,860)
        if slot=='sprig':
            settings[slot]=(s['tip_focus'],s['tip_normal'],1.311,1030,780)
        if slot=='detail':
            settings[slot]=(s['tip_focus'],s['tip_normal'],s['tip_span'],1080,768)
        target,ray,span,w,h=settings[slot]
        for o in models:
            o.hide_render = slot=='winter' and (not o.data.materials or o.data.materials[0]['wl_kind']!=32)
        camera.location=Vector(target)+Vector(ray).normalized()*33.
        camera.rotation_euler=(-Vector(ray)).to_track_quat('-Z','Y').to_euler()
        s.render.resolution_x=w
        s.render.resolution_y=h
        lens.ortho_scale=span
        s.render.filepath=str(dest/(slot+'.png'))
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    main()
