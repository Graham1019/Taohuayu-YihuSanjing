"""Original material swatches. All lengths in metres, all scalar maps data-linear.

New unsaved work only. Run 'cast.py' to rebake an edited source. The 2-pixel
overrun is for a wrap-aware ray cage; the four edges of the shader tile repeat.
"""
from pathlib import Path
import sys, math, argparse
import numpy as np
import bpy

sys.path.insert(0,str(Path(__file__).parent.resolve()))
from cast import swatches, cast, SIZE

N=SIZE
v,u=np.indices((N,N),np.float64)/N+0.5/N
tau=2*np.pi
f=np.fft.fftfreq(N,1/N)
def blur(sx,sy=None):
    if sy is None:sy=sx
    weight=np.exp(-.5*((f[None,:]/sx)**2+(f[:,None]/sy)**2))
    a=np.fft.ifft2(np.fft.fft2(rng.standard_normal((N,N)))*weight).real
    return np.clip((a-a.mean())/a.std(),-3.,3.)
def clip(a):
    return np.clip(a,0,1)
def smooth(a):
    a=clip(a)
    return a*a*(3-2*a)
def stroke(img,x,y,theta,rx,ry,pressure):
    # Tapered elliptical brush with periodic boundary and thin feathered lips.
    cx=int(x*N);cy=int(y*N)
    box=int(2.5*N*max(rx,ry))+2
    j,i=np.mgrid[cy-box:cy+box,cx-box:cx+box]
    s,c=math.sin(theta),math.cos(theta)
    dx=(i+.5)/N-x;dy=(j+.5)/N-y
    d=((dx*c+dy*s)/rx)**2+((dy*c-dx*s)/ry)**2
    img[j%N,i%N]+=pressure*np.exp(-d)*(.986-.322*d)
def daub(count,rad,thin,angle,scatter):
    b=np.zeros_like(u)
    for _ in range(count):
        size=rng.uniform(.4,1.54)*rad
        stroke(b,*rng.uniform(0.,1.,2),angle+scatter*rng.standard_normal(),size,size*thin,rng.uniform(.3,1.))
    return b
def paint(name):
    base=blur(4); cloud=blur(11); mid=blur(38); sand=blur(92); fine=blur(219)
    pore=smooth((sand+.51*fine-1.285)*1.43)
    fleck=smooth((fine+.31*mid-1.72)*1.75)
    if name=='ashlar':
        # Chisel bites are grouped according to pressure. No illumination in the paint.
        cuts=daub(3450,.0107,.41,-.17,.34)*smooth(.74+.42*cloud+.19*mid)
        vein=np.exp(-((np.sin(tau*(u+2*v)+.42*base)+.016*mid)/.038)**2)
        z=.23*cloud+.23*mid+.143*sand+.107*fine-.74*pore-1.68*cuts+.12*vein
        val=.027*base+.028*cloud+.018*mid+.035*sand+.022*fine-.129*pore+.14*fleck-.137*cuts+.061*vein
        rough=.774+.032*base+.039*mid+.16*pore+.14*cuts-.184*fleck
    if name in ('fir','lacquer'):
        # Thin annual latewood and one elliptical knot bend on the long U axis.
        dx=np.sin(np.pi*(u-.246));dy=np.sin(np.pi*(v-.61))
        radius=np.sqrt((dx*1.72)**2+dy**2+.000003)
        inset=np.exp(-radius*radius*22)
        hollow=np.exp(-radius*radius*184)
        fibre=blur(3,91);vessel=blur(8,189)
        grain=v+.064*inset*np.sin(tau*(v-.61))+.0039*blur(1.7,6)+.00059*fibre
        ring=.5+.5*np.sin(tau*44*grain+.47*np.sin(tau*5*v))
        streak=ring**5
        ripples=np.sin(radius*141)*inset
        tear=daub(214,.027,.056,.015,.052)
        rub=smooth(.28+.261*mid+.362*base-.15*cloud+.12*fine)
        z=.106*fibre+.064*vessel+.019*fine-.158*streak-.365*tear+.053*cloud-.25*hollow+.124*ripples
        val=.029*base+.036*fibre+.019*vessel+.011*fine-.125*(streak-.26)-.137*tear-.24*hollow+.119*ripples
        rough=.548+.061*fibre+.048*streak+.075*tear-.04*cloud
        if name=='lacquer':
            z=z*(.26+.58*rub)+.019*mid
            val=val*(.24+.61*rub)+.041*cloud+.038*rub-.018
            rough=.383+.076*rub+.043*mid+.028*vessel
    if name=='tile':
        scar=daub(431,.0088,.332,.02,.45)
        salt=smooth((cloud*.54+mid*.32+sand*.27+base*.26-.689)*1.36)
        drag=blur(71,6)
        z=.24*base+.146*drag+.098*mid+.073*sand+.047*fine-.74*scar-.331*pore+.088*salt
        val=.055*base+.036*cloud+.026*drag+.026*mid+.025*fine-.089*pore+.114*salt-.122*scar
        rough=.533+.078*cloud+.122*salt+.106*pore+.056*sand
    if name=='lime':
        trowel=daub(83,.066,.13,.37,.55)
        streak=blur(9,2)
        z=.346*base+.153*cloud+.186*trowel+.085*mid+.112*sand+.081*fine-.315*pore
        val=.013*base+.011*cloud+.015*streak+.008*mid+.008*sand+.017*fine-.069*pore+.018*trowel
        rough=.863-.043*trowel+.036*mid+.027*sand
    if name=='bronze':
        pits=daub(316,.0058,.52,.18,.68)
        patina=smooth(.081+.232*base+.224*cloud+.126*mid+.1*sand)
        cuts=daub(236,.024,.059,-.34,.32)
        z=.103*cloud+.051*mid+.028*sand+.021*fine-.193*pits+.039*patina-.14*cuts
        val=.023*base+.01*cloud+.041*mid+.026*fine-.122*patina-.099*pits-.138*cuts+.042*fleck
        rough=.352+.34*patina+.048*pits+.12*cuts+.03*mid
    if name=='slate':
        # Partly polished steps. Scuffs and tight cleavage lines.
        lamina=blur(3.5,35)
        crack=np.exp(-((np.sin(tau*(2*v+u)+base*.38)+mid*.016)/.022)**2)
        rub=daub(89,.034,.27,.36,.47)
        z=.232*base+.208*cloud+.149*lamina+.102*mid+.056*sand+.071*fine-.548*crack-.27*pore
        val=.024*base+.027*cloud+.022*lamina+.029*sand+.016*fine-.118*crack+.049*rub-.092*pore
        rough=.646+.042*mid+.045*cloud-.181*rub+.17*crack+.063*sand
    if name=='bank':
        cell=blur(7,18);rim=1.-smooth(np.abs(.59*cell+.13*mid+.097*sand)*13.)
        quartz=daub(307,.014,.24,.16,.29)
        fissure=-1.535*rim*smooth(.64+cloud*.3)
        z=.645*base+.407*cell+.497*mid+.255*sand+.116*fine+.331*quartz+fissure-1.015*pore
        val=.047*base+.051*cell+.036*mid+.028*sand+.042*fine+.16*quartz+.112*fissure-.101*pore
        rough=.821+.031*cell+.065*mid-.155*quartz-.078*fissure
    # The centre represents exactly unit multiplier in both Blender and GL.
    return z*.001,clip(.5+val-val.mean()),clip(rough)
def image(name,a):
    im=bpy.data.images.new(name,N,N,alpha=False,float_buffer=False,is_data=True)
    im.colorspace_settings.name='Non-Color'
    values=np.stack([a,a,a,np.ones_like(a)],axis=-1)
    im.pixels.foreach_set(np.ascontiguousarray(values,np.float32).ravel())
    im.update();im.pack()
    return im
def mesh(name,vertices,indices):
    m=bpy.data.meshes.new(name)
    n=len(indices)
    m.vertices.add(len(vertices))
    m.vertices.foreach_set('co',np.ascontiguousarray(vertices,np.float32).ravel())
    m.loops.add(n*indices.shape[1])
    m.loops.foreach_set('vertex_index',np.ascontiguousarray(indices,np.int32).ravel())
    m.polygons.add(n)
    m.polygons.foreach_set('loop_start',np.arange(n,dtype=np.int32)*indices.shape[1])
    m.update(calc_edges=True)
    ob=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(ob)
    return ob
def swatch(name,folder,atlas):
    label,dx,dy,base=swatches[name]
    z,colour,rough=paint(name)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name=label;s.unit_settings.system='METRIC'
    s['wl_swatch']=name;s['wl_pitch_m']=(dx,dy);s['wl_version']=1
    s['wl_workflow']='Unhide relief to sculpt. Paint tint and roughness on Receiver. Recast with cast.py.'
    s.world=bpy.data.worlds.new('D65 • inspection');s.world.color=(.62,.62,.62)
    # One guard ring on each side. Pixel centres are registered on vertices.
    zz=np.pad(z,2,mode='wrap')
    yy,xx=np.indices(zz.shape)
    co=np.stack([((xx-1.5)/N-.5)*dx,((yy-1.5)/N-.5)*dy,zz],axis=-1)
    stride=zz.shape[0]
    idx=(xx+yy*stride)[:-1,:-1].reshape(-1,1)
    high=mesh('Relief',co.reshape(-1,3),idx+np.array([0,1,1+stride,stride]))
    high.data.polygons.foreach_set('use_smooth',np.ones(len(idx),np.bool_))
    high['label']=label+' · 可以雕刻的表面'
    corners=np.array([[0,0],[1,0],[1,1],[0,1]])
    low=mesh('Receiver',np.column_stack(((corners-.5)*[dx,dy],np.zeros(4))),np.array([[0,1,2],[0,2,3]]))
    low['label']=label+' · 低模与绘制层'
    uv=low.data.uv_layers.new(name='Metric tile')
    for i,l in enumerate(low.data.loops):uv.data[i].uv=tuple(corners[l.vertex_index])
    mat=bpy.data.materials.new(label);mat.use_nodes=True;low.data.materials.append(mat)
    nodes=mat.node_tree.nodes;connect=mat.node_tree.links.new
    p=nodes.get('Principled BSDF')
    def node(t,x,y):
        a=nodes.new(t);a.location=(x,y);return a
    def tex(role,im,y):
        a=node('ShaderNodeTexImage',-890,y);a.name=role;a.label=role;a.image=im;return a
    tint=tex('Paint',image('Paint',colour),479)
    r=tex('Roughness',image('Roughness',rough),145)
    t=tex('Baked',None,-206)
    mix=node('ShaderNodeMixRGB',-473,411);mix.blend_type='MULTIPLY'
    mix.inputs[0].default_value=1;mix.inputs[1].default_value=tuple(2*(v/255)**2.18 for v in bytes.fromhex(base))+(1.,)
    connect(tint.outputs[0],mix.inputs[2]);connect(mix.outputs[0],p.inputs['Base Color'])
    connect(r.outputs[0],p.inputs['Roughness'])
    if name=='bronze':p.inputs['Metallic'].default_value=.78
    norm=node('ShaderNodeNormalMap',-474,-192);norm.space='TANGENT'
    connect(norm.outputs[0],p.inputs['Normal'])
    cast(atlas,folder/(name+'.blend'))
parser=argparse.ArgumentParser()
parser.add_argument('folder',type=Path);parser.add_argument('atlas',type=Path)
parser.add_argument('keys',nargs='*')
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
args.folder.mkdir(exist_ok=True,parents=True)
for key in args.keys or swatches.keys():
    if (args.folder/(key+'.blend')).exists():raise FileExistsError(key)
    rng=np.random.default_rng(490339+list(swatches).index(key))
    swatch(key,args.folder,args.atlas)
