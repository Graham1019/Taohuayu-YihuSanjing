"""Qūyuàn pavilion and waterfront. Run in Blender; never writes over a master.

Blender -b --factory-startup -t 1 --python-exit-code 1 -P final/art/architecture/quyuan.py -- /new/path
"""
import sys
from pathlib import Path
from math import sin, cos
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

import bpy
from mathutils import Matrix
import registration as reg
from woodshop import (X,Y,Z,V,Joinery,Bay,FACADES,new_file,save_file,
                      group,RAIL,OAK,WALNUT,FLASH,LIMEWASH)
from tiling import pyramidal,pinnacle,gable_roof
from lattice import shutters,opening,post,corbel,lintel,lean_rail,seat,ceiling,downlight,beam_shade
from waterfront import plinth,quay,court_wall,WHITE_SIZE,WEST,EAST
from coverage import Cover,output


def capture_axes(asset,angle,stage):
    c,s=cos(angle),sin(angle)
    local=Matrix(((c,-s,0),(s,c,0),(0,0,1)))
    cameras=group('95 · 同位相机 | Survey')
    for name in ('K1A1575','K1A1566','K1A1558','O02','T02'):
        record=reg.CAMERAS[name]
        m=Matrix(record['matrix_world'])
        pt=reg.local(m.translation,angle,stage)
        data=bpy.data.cameras.new(name)
        data.sensor_fit='HORIZONTAL'
        data.lens=36*record['fx_px']/record['width']
        data.sensor_width=36
        data.clip_start=.05
        data.clip_end=3000
        data.display_size=.16
        obj=bpy.data.objects.new(name,data)
        cameras.objects.link(obj)
        obj.location=pt
        obj.rotation_euler=(local@m.to_3x3()).to_euler()
        obj['survey_frame']=[record['width'],record['height']]
        asset.mount(obj)
    cameras.hide_viewport=True


def pavilion_room(asset,book,upper=False):
    name='上层' if upper else '下层'
    base=reg.SILL-reg.STAGE if upper else 0.
    shape=reg.UPPER if upper else reg.LOWER
    top=shape['eave']-reg.STAGE-base
    half=(2.488,2.596) if upper else (2.994,3.307)
    r=.106 if upper else .129
    cuts=[]
    for i,(face,u) in enumerate(FACADES):
        w,d=half[i%2],half[1-i%2]
        row=Bay(V((0,0,base)),u).move(0,d)
        label=name+' · '+face
        structure=asset.part(label+'柱枋')
        mid=w*(.436 if i%2==0 else .399)
        limits=(-w,-mid,mid,w)
        if i<2:cuts.append((-mid,mid))
        # Three shutter bays. The ground floor is entered from east or west.
        # Neither upper axis has a fictitious opaque surface behind the bars.
        lintel(structure,row,2*w,top,upper)
        clear=top-(.225 if upper else .277)
        for j,(a,b) in enumerate(zip(limits,limits[1:])):
            pilaster=row.move(a)
            post(structure,pilaster,top,r,upper=upper)
            book.wall(pilaster(),pilaster(),r,base,base+top)
            corbel(structure,pilaster,top,.82 if upper else .953,outer=(j!=0))
            center=row.move(.5*(a+b),-.135)
            wide=b-a-1.09*r
            side=label+('左扇','通间','右扇')[j]
            leaves=asset.part(side)
            if j==1:
                opening(leaves,center,wide,clear,upper=upper,water=(i%2==0))
                if upper:book.wall(center(-wide*.5),center(wide*.5),.087,base,base+.14)
            else:
                shutters(leaves,center,wide,clear,upper=upper,fold=i==3 and j==0)
                if i==3 and j==0:
                    # One leaf is folded north-west. The sill rail has its
                    # own collision, independent of this offset leaf.
                    angle=2.502 if upper else 1.941
                    book.wall(center(-wide*.5),center(0),.079,base,base+clear)
                    book.wall(center(0,-.082),center(.5*wide*cos(angle),-.082-.5*wide*sin(angle)),
                              .061,base,base+clear)
                else:
                    book.wall(center(-wide*.5),center(wide*.5),.079,base,base+clear)
        # A light corbel on the opposite corner is oriented along this wall.
        corbel(structure,row.move(w),top,.82 if upper else .953,outer=False)
        if not upper and i%2==0:
            edge=row.move(0,.114)
            lean_rail(asset,label+' · 倚栏',edge,6.763,bays=4,mitres=(3.281,3.281))
            book.wall(edge(-3.381),edge(3.381),.082,0,.617)
            if i==0:
                bench=row.move(0,-.322)
                seat(asset.part('临池坐槛'),bench,2.205)
                book.wall(bench(-.932),bench(.932),.195,0,.431)
        fixtures=asset.part(name+' · 檐下暗装灯')
        if upper:
            downlight(fixtures,row.move(0,.401,top+.077),.427)
        else:
            for spot in ((-2.046,2.046) if i<2 else (0.,)):
                downlight(fixtures,row.move(spot,.477,top+.107),.529)
        if not upper and i==1:
            obj=asset.mark('匾额接口 | gardenBoard 25',row(0,.356,3.024))
            obj['field_size']=[1.787,.456]
            obj['reference']='Existing inscription retained pending higher resolution or direct confirmation.'
    cen=Z*(base+top-.066)
    ceiling(asset.part(name+' · 天花梁架'),cen,*half,*cuts)
    holders=asset.part(name+' · 梁下罩灯')
    if upper:
        beam_shade(holders,V((0,cuts[1][1],base+top-.356)))
    else:
        for x in cuts[0]:
            beam_shade(holders,V((x,.565,base+top-.386)),Y)
    book.roof((0,0),2*shape['width'],2*shape['depth'],
              shape['eave']+.38*(shape['summit']-shape['eave'])-reg.STAGE)


def pavilion(dst):
    s=new_file('曲院 · 双檐阁与白台')
    s['anchor']='lotusPavilion, floor 2.005 m. +X along axis to the tea terrace, +Y to garden.'
    s['reference']='K1A1575 / K1A1566 / O02 / 2023 Xinhua overhead'
    s['uncertain']='Rear shutters, interior beams, stone joins and blade sections are interpretations.'
    asset=Joinery('qy','曲院双檐阁')
    cover=Cover(asset,'p',reg.STAGE)
    asset.pivot['east_north_m']=reg.CENTRE
    asset.pivot['height_m']=reg.STAGE
    asset.pivot['axis_radians']=-reg.FRAME_ANGLE
    plinth(asset,reg.STAGE,reg.TERRACE)
    cover.floor((0,0),*WHITE_SIZE,0)
    delta=reg.TERRACE-reg.STAGE
    quay(asset,WEST,delta,reg.TERRACE,'西岸平台',east=False)
    cover.floor(WEST[:2],*WEST[2:],delta)
    for k in (-1.,1.):
        cover.floor((4.314*k,0),1.692,2.208,delta*.5,-delta/1.692,axis=-k*X)
        for t in (-1.,1.):
            cover.wall((k*5.16,t*1.203),(k*3.468,t*1.203),.082,delta,.172)
            cover.wall((k*3.325,t*1.269),(k*3.325,t*3.407),.073,0,.615)
    cover.wall((-6.932,-1.628),(-3.486,-1.628),.072,delta,delta+.614)
    cover.wall((-6.892,-1.627),(-6.892,1.456),.072,delta,delta+.614)
    pavilion_room(asset,cover)
    pavilion_room(asset,cover,True)
    # The flashing and the dark sill sit below, never across, the upper lights.
    z=reg.SILL-reg.STAGE
    part=asset.part('二层 · 束腰')
    part.s.block((0,0,z-.456),(4.919,5.184,.895),WALNUT)
    part.m.block((0,0,z-.136),(5.033,5.256,.109),LIMEWASH,edge=.007)
    part.m.block((0,0,z-.068),(5.231,5.408,.116),FLASH,edge=.009)
    part.d.block((0,0,z-.006),(5.25,5.426,.017),OAK,edge=.003)
    pyramidal(asset,'下檐',reg.STAGE,reg.LOWER,140,True)
    pyramidal(asset,'上檐',reg.STAGE,reg.UPPER,911,False)
    pinnacle(asset,'陶宝顶',reg.UPPER['summit']-reg.STAGE,reg.CAP-reg.STAGE)
    capture_axes(asset,reg.FRAME_ANGLE,reg.STAGE)
    lines=cover.finish()
    asset.finish()
    save_file(dst/'QuyuanPavilion.blend',(17,-12,7.47),(0,0,4.318),39.)
    return lines


def tea_house(asset,book):
    center=V((12.159,3.176,0))
    half=(3.9785,2.421)
    top=3.026
    for i,(face,u) in enumerate(FACADES):
        w,d=half[i%2],half[1-i%2]
        row=Bay(center,u).move(0,d)
        label='茶舍 · '+face
        structure=asset.part(label+'柱枋')
        n=3 if i%2==0 else 2
        pitch=2*w/n
        lintel(structure,row,2*w,top,tea=True)
        for j in range(n):
            pilaster=row.move(-w+pitch*j)
            post(structure,pilaster,top,.123,finish=RAIL)
            book.wall(pilaster(),pilaster(),.126,0,top)
            corbel(structure,pilaster,top,.724,outer=(j!=0))
            # At each corner an inner jamb receives two perpendicular sashes.
            # Stop each leaf at its own shoulder. Extending both chamfers into
            # the corner made their mitres coincide after the world transform.
            if j==0:
                pilaster.bar(structure.s,.122,-.122,(top-.274)*.5,
                             .130,.130,top-.274,OAK,direction=2,edge=.005)
            track=row.move((j+.5-.5*n)*pitch,-.127)
            left=.1035 if j==0 else 0.
            right=.1035 if j==n-1 else 0.
            bay=track.move((left-right)*.5)
            wide=pitch-.147-left-right
            part=asset.part(label+('左扇','中扇','右扇')[j])
            if n==3 and j==1:
                opening(part,bay,wide,top-.274,tea=True)
                for k in (-1.,1.):
                    book.wall(bay(k*(wide*.5-.09)),bay(k*(wide*.5-.272),-.46),.069,0,2.283)
            else:
                shutters(part,bay,wide,top-.274,tea=True)
                # The proxy spans the assembly including the solid jambs.
                book.wall(track(-.5*(pitch-.147)),track(.5*(pitch-.147)),.081,0,top-.274)
    for k in (-1.,1.):
        wing=Bay(center,X).move(2.628*k,2.54)
        part=asset.part('茶舍 · 外坐槛')
        wing.bar(part.m,0,0,.237,2.483,.231,.456,LIMEWASH,edge=.009)
        wing.bar(part.m,0,0,.498,2.542,.31,.099,RAIL,edge=.01)
        book.wall(wing(-1.215),wing(1.215),.144,0,.545)
    ceiling(asset.part('茶舍 · 天花梁架'),center+Z*(top-.042),*half,(-half[0]/3,half[0]/3),(0.,))
    lamps=asset.part('茶舍 · 梁下与门内灯')
    for x in (-half[0]/3,half[0]/3):
        beam_shade(lamps,center+X*x+Z*(top-.362),Y)
    downlight(lamps,Bay(center,X).move(0,half[1]-.063,top-.318),.643)
    downlight(lamps,Bay(V((5.951,1.717,2.245)),X),.574)
    gable_roof(asset,'茶舍 · 歇山',center+Z*3.047,(4.806,3.3415),1.767,.417,.548)
    book.roof(center,9.612,6.683,3.047+.355*1.767)
    court_wall(asset,(5.951,1.717,0))
    for x0,x1 in ((3.036,4.964),(6.9375,8.3265)):
        book.wall((x0,1.717),(x1,1.717),.128,-.5,2.781)
    book.roof((5.951,1.717),2.226,.441,2.74)


def terrace(dst):
    s=new_file('曲院 · 东台茶舍')
    s['anchor']='lotusIslet, floor 1.218 m. Coordinates relative to pavilion centre, different yaw.'
    s['reference']='O02 / T02 / 2023 Xinhua overhead. Tea-room details are inferred.'
    asset=Joinery('quay','东台茶舍')
    asset.pivot['east_north_m']=reg.CENTRE
    asset.pivot['height_m']=reg.TERRACE
    asset.pivot['axis_radians']=-reg.TERRACE_ANGLE
    cover=Cover(asset,'a',reg.TERRACE)
    quay(asset,EAST,0,reg.TERRACE,'茶台',east=True)
    cover.floor(EAST[:2],*EAST[2:],0)
    cover.wall((2.855,-4.923),(17.675,-4.923),.084,0,.25)
    cover.wall((17.607,-.789),(17.607,-4.839),.087,0,.25)
    tea_house(asset,cover)
    for j,x in enumerate((7.184,9.731,12.229,14.734)):
        asset.mark('原程序茶座 '+str(j+1),(x,-3.584-.044*j,.755))
    for j,x in enumerate((6.019,10.946,13.496,16.677)):
        asset.mark('原程序伞架 '+str(j+1),(x,-3.668-.102*(j%2),1.))
    capture_axes(asset,reg.TERRACE_ANGLE,reg.TERRACE)
    lines=cover.finish()
    asset.finish()
    save_file(dst/'QuyuanTerrace.blend',(21,-18,7.6),(10.92,.39,1.97),37.)
    return lines


if __name__=='__main__':
    dst=Path(sys.argv[sys.argv.index('--')+1]).resolve()
    dst.mkdir(parents=True,exist_ok=True)
    for name in ('QuyuanPavilion.blend','QuyuanTerrace.blend','coverage.inc'):
        if (dst/name).exists():raise FileExistsError(dst/name)
    output(dst/'coverage.inc',[('Pavilion / apron / west flights',pavilion(dst)),
                               ('Tea terrace / hall / garden wall',terrace(dst))])
