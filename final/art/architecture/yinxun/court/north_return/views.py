"""Dry/wet checks on the same layout as the recorded east approach."""
from pathlib import Path
import sys, math
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path('final/art/architecture').resolve()))
import registration as reg
north={
    'north-tip':((5.865,5.884,4.81),(4.297,4.705,4.12),36),
    'return-face':((4.002,6.774,4.243),(3.944,5.329,3.858),30),
    'return-edge':((5.368,6.094,4.049),(4.031,5.293,3.890),28),
    'return-rake':((4.768,5.699,4.805),(3.058,4.754,3.798),34),
    'return-sky':((2.735,6.674,3.283),(3.909,5.230,3.879),32),
    'return-slope':((2.061,6.394,4.622),(2.862,3.951,4.077),35),
    'return-throat':((3.304,5.957,3.995),(3.564,5.232,3.736),33),
    'return-hip':((2.776,4.217,5.335),(3.625,4.662,3.662),36),
    'return-join':((1.642,6.998,3.921),(1.487,5.316,3.556),30),
    'return-far':((.104,14.843,4.017),(0,5.242,3.637),36),
    'return-west':((-5.160,6.648,4.641),(-3.801,4.933,3.886),35),
}
def words(p):
    x,n,z=reg.world(p[0],p[1],p[2]+reg.STAGE)
    return f'{x:.7f} {z:.7f} {-n:.7f}'
def main():
    for weather in (0,1):
        for k,(eye,to,fov) in north.items():
            name=k+('-wet' if weather else '')
            print(f'{name} @ 1 {weather} 0 0 5 {words(eye)} {words(to)} {fov} empty')
def render(out,*names):
    import bpy
    from woodshop import camera,group
    scene=bpy.context.scene
    g=group('Lower roof north check')
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=5;scene.cycles.max_bounces=3;scene.cycles.seed=1566
    scene.cycles.use_denoising=True
    scene.render.resolution_x=1344;scene.render.resolution_y=756;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    dest=Path(out).resolve();dest.mkdir(exist_ok=True,parents=True)
    for key in names or north:
        eye,to,fov=north[key]
        scene.camera=camera(g,key,eye,to,18.*9/16/math.tan(math.radians(.5*fov)))
        scene.render.filepath=str(dest/(key+'.png'))
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    if '--' in sys.argv:render(*sys.argv[sys.argv.index('--')+1:])
    else:main()
