"""Build a new willow master in an empty output directory. Never overwrite edits."""
from pathlib import Path
import argparse,sys,csv
import bpy
sys.dont_write_bytecode=True

def build(opts):
    home=Path(__file__).parent
    sys.path[:0]=[str(home),str(opts.botany)]
    from atelier import collection,clear_browser_history
    from drape import Willow,Stock
    from cultivate import compose
    import arbor
    def study(name,lod,parent,materials):
        view=Willow(lod)
        view.compose(source,opts.specimen)
        key='qy-drape-'+str(lod)
        view.finish(parent,key,materials)
        with (opts.output/f'{key}.csv').open('w') as f:
            write=csv.writer(f)
            write.writerow('limb twig whip part root_e root_n root_h base_e base_n base_h tip_e tip_n tip_h'.split())
            for i,j,k,part,node,a,b in view.trace:write.writerow((i,j,k,part,*node,*a,*b))
        print('DRAPE',key,len(view.trace))
    class Plant:
        setup=staticmethod(arbor.setup)
        LABELS={'willow':'东桥 · 低垂柳'}
        create=staticmethod(study)
        EVIDENCE='桥边树冠仅以实地观感校准，沿用树干与树位。小枝弧度、宽度和叶片交互关系为模型推定。'
    source=Stock()
    opts.output.mkdir(parents=True,exist_ok=False)
    scene=compose('曲院 · 东桥垂柳',Plant,[(0,0,0)],6.53,12.8,opts.atlas,['willow'])
    scene['planting']='仅东桥一株。根位、旋转与大小由原实例控制。'
    scene['growth']='保留主干与主枝节点。调整侧芽时同时检查下垂枝和柳梢叶簇的附着。'
    scene['origin']=(-1644.161743,.9017458558,-855.8101807)
    scene['scale_in_scene']=1.40074122
    scene['editor']='仅带 wl_asset 的可编辑对象参与导出。短梢单叶、下垂梗和柳梢面片分开。'
    scene.camera.location.x+=1.16
    scene.render.resolution_x=1120
    scene.render.resolution_y=786
    bpy.context.view_layer.update()
    clear_browser_history()
    bpy.ops.wm.save_as_mainfile(filepath=str((opts.output/'Drape.blend').resolve()),compress=True,relative_remap=False)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('botany',type=Path)
    parser.add_argument('atlas',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--specimen',type=int,nargs=2)
    build(parser.parse_args(sys.argv[sys.argv.index('--')+1:]))
