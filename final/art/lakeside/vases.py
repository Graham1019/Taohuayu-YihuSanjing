"""At the carp pool. Four thrown and slab-built planters under the same roses."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *

porcelain=coat("龙泉白 | porcelain",0xd8dbd1,13,310,.29)
celadon=coat("翠影 | jade slip",0x204436,13,311,.26)
ink=coat("兰草 | underglaze cobalt",0x325882,13,312,.31)
slip=coat("青白釉 | blue-white",0xbfcfce,13,313,.32)
smoke=coat("霜痕 | smoke",0xf3e7d4,13,314,.32)
dark=coat("积翠 | dark run",0x152d28,13,315,.29)
rub=coat("涩圈 | clay foot",0x96684b,13,316,.78)
silt=coat("花泥 | compost",0x513327,15,317,.92)
ochre=coat("碎陶 | chips",0xac8461,4,318,.74)
straw=coat("松针 | mulch",0x7c5731,5,319,.74)
def vessel(folder,variant):
    styles=(('缟白钴线','Indigo',porcelain,ink,2.3),
            ('深翠方缸','Myrtle',celadon,dark,7.5),
            ('冰青莲瓣','Celadon',slip,porcelain,2.),
            ('仿古棱花','Fluted',smoke,slip,3.9))
    name,slug,glaze,accent,power=styles[variant]
    new_file(name+' | '+slug)
    rig=group('00 · 盆口与栽植基准')
    root=datum('台面 · y=0',rig)
    root['planting_surface_m']=.267
    root['variant']=variant
    root['scale_source']='T06, two sizes of rose group. Footprint constrained by the existing coping.'
    a=datum('郁土面',rig,(0,0,.267),.055);a.parent=root
    state=random.Random(1956+variant)
    base=[.147,.153,.132,.131][variant]
    neck=[.202,.194,.197,.193][variant]
    shape=([(.047,.008,rub),(.108,.008,rub),(base-.019,.004,rub),
            (base-.016,0,rub),(base-.007,0,rub),(base-.003,.003,rub),
            (base,.012,accent),(base,.020,accent),(base-.002,.025),
            (base-.004,.032),(base+.002,.038),(base+.004,.044)] +
        [[(.158,.069),(.175,.111),(.191,.172),(.198,.214),(.202,.244)],
         [(.169,.064),(.175,.122),(.181,.175),(.187,.211),(.191,.245)],
         [(.157,.069),(.181,.104),(.196,.151),(.204,.204),(.202,.242)],
         [(.151,.066),(.159,.095),(.172,.137),(.187,.213),(.191,.245)]][variant]+
        [(neck,.254,accent),(neck+.002,.26,accent),(neck+.001,.264),
         (neck,.271),(neck+.004,.276),(neck+.012,.28),( .216,.289,accent),
         (.216,.296,accent),(.213,.303),(.209,.307),(.196,.307),(.191,.304),
         (.188,.298,accent),(.187,.291),(.181,.266),(.179,.249),(.164,.177),
         (base-.009,.072,rub),(base-.014,.051,rub),(base-.022,.043,rub),
         (.079,.04,rub),(.047,.04,rub)])
    # Clay wall, rolled inner rim and unglazed foot. The throwing axis
    # stays at the actual instance origin; soil and plant are independent.
    def twist(p,i,a):
        weight=max(0,min(1,(p.z-.033)/.055,(.273-p.z)/.029))
        f=.00068*sin(3*a+p.z*8)+.00029*sin(5*a-.67)
        if i<24 and variant in (2,3):
            f+=weight*(.0027*cos((16 if variant==2 else 12)*a)+.0018)
        return p+V((f*cos(a),f*sin(a),min(p.z,.044)*.012*cos(3*a+.23)))
    def tint(i,a):
        r,h,*_=shape[i]
        print_stain=exp(-((h-.057)/.039)**2)*(.082+.061*sin(a*10.7)**2)
        v=1+.028*cos(a*7+h*13)+.013*cos(19*a+h*123)-print_stain
        if i>28:v*=.93
        return (v,v+.014,v-.012)
    for lod,n in enumerate([80,36,16]):
        node=f'lakeside/planter{variant}-{lod}'
        col=group(('10 · 口沿、积釉与露胎','20 · 中景','30 · 远岸')[lod])
        body=Clay()
        rows=[list(range(len(shape))),[0,3,6,9,11,13,15,17,19,20,22,23,25,26,27,29,31,35,38],
            [0,4,9,13,17,22,25,27,31,37]][lod]
        profile=[shape[i] for i in rows]
        body.spin(profile,glaze,n,power=power,adjust=lambda p,i,a:twist(p,rows[i],a),
                  tint=lambda i,a:tint(rows[i],a))
        ob=body.make('01 盆胎 · '+name,node,col,parent=root)
        hide_proxies(ob,lod)
        if not lod:
            # Keep the final upper lip in the mother file as an editable
            # local correction, tapering to zero before the foot and soil.
            ob.shape_key_add(name='Basis')
            key=ob.shape_key_add(name='窑变 · 北缘微收')
            for v in key.data:
                q=v.co;w=max(0,min(1,(q.z-.19)/.097))*exp(-((q.x-.04)/.073)**2)*max(0,q.y/.20)
                q.y-=.0023*w;q.z-=.0017*w
            key.value=.77
        soil=Clay()
        soil.spin([(.166,.232),(.181,.264),(.179,.268),(.125,.265),(.071,.269),(.017,.267)],silt,
            n//2,origin=V(),power=power,adjust=lambda p,i,a:p+Z*(.0015*cos(6*a+i)))
        if not lod:
            for k in range(63):
                a=state.random()*tau;r=sqrt(state.random())*.171
                p=lozenge(a,power)*r+Z*(.268+.0018*sin(13*a))
                s=state.uniform(.002,.009)
                soil.bead(p,(s,.73*s,.48*s),ochre if k%7==0 else silt,6,4)
            for k in range(9):
                a=state.random()*tau;r=state.uniform(.055,.139)
                p=lozenge(a,power)*r+Z*.27
                soil.twig([p-Y*.024,p,p+V((.022,.019,.002))],[.00032,.0011,.00045],straw,5)
        hide_proxies(soil.make('02 土面 · 枯针与陶粒',node,col,parent=root),lod)
    save_file(folder/(slug+'.blend'),(.71,-.96,.629),(0,0,.153),57.)
if __name__=='__main__':
    destination=workspace()
    for v in range(4):vessel(destination,v)
