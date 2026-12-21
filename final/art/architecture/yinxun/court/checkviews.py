"""Match underside and face views using the two local frames of the original site."""
from pathlib import Path
import sys, math
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
import registration as reg
hall={
 'tea-join':((12.279,-1.876,3.202),(12.279,-.215,3.028),28),
 'tea-run':((12.02,-1.53,2.385),(14.32,-.167,3.098),30),
 'tea-turn':((16.16,-2.232,4.236),(15.87,-.26,3.29),32),
 'tea-face':((10.140,-1.819,3.116),(10.140,-.231,3.075),29),
 'tea-rake':((12.076,-1.086,2.557),(10.455,-.217,3.008),31),
 'tea-low':((13.160,-1.880,1.572),(10.882,-.198,3.00),40),
 'wall-face':((4.526,.194,3.181),(4.526,1.652,2.904),28),
 'wall-rake':((5.942,.572,3.427),(3.921,1.689,2.886),24),
 'wall-back':((3.972,3.429,3.285),(4.655,1.668,2.913),26),
}
pavilion={
 'wing-face':((6.712,-3.454,3.917),(4.321,-3.454,3.738),27),
 'wing-rake':((5.587,-2.407,4.657),(4.132,-3.526,3.812),31),
 'north-face':((6.712,3.454,3.917),(4.321,3.454,3.738),27),
 'north-rake':((5.587,2.407,4.657),(4.132,3.526,3.812),31),
 'north-above':((5.028,3.922,5.246),(3.839,3.556,3.821),43),
 'north-tip':((5.865,5.884,4.81),(4.297,4.705,4.12),36),
 'wing-above':((5.028,-3.922,5.246),(3.839,-3.556,3.821),43),
}

def main():
    for group,angle,h in ((hall,reg.TERRACE_ANGLE,reg.TERRACE),(pavilion,reg.FRAME_ANGLE,reg.STAGE)):
        def east(p):
            x,n,z=reg.world(p[0],p[1],p[2]+h,angle)
            return f'{x:.7f} {z:.7f} {-n:.7f}'
        for key,(eye,to,fov) in group.items():
            print(f'{key} @ 1 0 0 0 5 {east(eye)} {east(to)} {fov} empty')

def render():
    import bpy
    from woodshop import camera,group
    sc=bpy.context.scene
    a='东台茶舍' in bpy.data.objects
    title='Tea' if a else 'Wing'
    angle,h=(reg.TERRACE_ANGLE,reg.TERRACE) if a else (reg.FRAME_ANGLE,reg.STAGE)
    views=dict(hall if a else pavilion)
    # Captured engine view vectors. Keep the original framing alongside
    # the close inspection shots. No local captures are needed for replay.
    originals={
        'tile':(-1690.6040039,7.5,-890.80999756,-.91792434454,-.35661038756,-.17390787601,35.),
        'plaque-left':(-1693.6582031,4.7890000343,-890.92852783,-.38890895247,.10667103529,-.91507977247,44.),
        'quyuan-walk':(-1684.7713623,2.7899999619,-890.75964355,-.95932376385,.20469602942,-.19441562891,51.)}
    for key in (('quyuan-walk','plaque-left') if a else ('tile',)):
        x,y,z,dx,dy,dz,fov=originals[key]
        views[key]=(reg.local((x,-z,y),angle,h),reg.local((x+dx,-z-dz,y+dy),angle,h),fov)
    d,*names=sys.argv[sys.argv.index('--')+1:]
    out=Path(d).resolve();out.mkdir(exist_ok=True,parents=True)
    col=group('Check · '+title)
    sc.render.engine='CYCLES'
    sc.cycles.samples=5; sc.cycles.use_denoising=True; sc.cycles.max_bounces=4
    sc.cycles.seed=1566
    sc.render.resolution_x=1024; sc.render.resolution_y=576; sc.render.resolution_percentage=100
    sc.render.image_settings.file_format='PNG'
    for name in names or views:
        eye,to,fov=views[name]
        sc.camera=camera(col,name,eye,to,18.*9/16/math.tan(math.radians(.5*fov)))
        sc.render.filepath=str(out/(name+'.png'))
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    if '--' in sys.argv: render()
    else:main()
