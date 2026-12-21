"""Native Blender paint canvases for the nine carp pigments. No photograph is sampled."""
from math import pi,tau
import bpy, numpy as np, sys,json,hashlib,zlib,struct
from pathlib import Path

# Coordinates follow the spine from peduncle to upper lip. V=.5 is the
# centre of the back, V=0 is the belly. Strokes: x,y,half-width,height,
# slant and feather. These are colour studies, not labels for fish breeds.
snow=(243,228,196)
cream=(246,210,142)
red=(224,53,34)
ink=(47,43,44)
tangerine=(240,87,28)
cinder=(99,74,49)
saffron=(249,158,46)
pearl=(238,226,217)
skins=[
 ('红莲',red,[(tangerine,[(.71,.47,.21,.145,.04,.31),(.18,.31,.23,.19,-.31,.45)])]),
 ('丹顶',snow,[(red,[(.856,.504,.091,.123,-.13,.28)]),
                 (ink,[(.42,.671,.114,.081,.21,.34),(.294,.302,.046,.091,-.31,.42)])]),
 ('墨川',ink,[(cinder,[(.41,.449,.394,.161,.21,.67),(.82,.52,.212,.19,-.1,.63)]),
              (saffron,[(.289,.656,.061,.051,-.17,.46),(.731,.31,.066,.072,.52,.4)])]),
 ('金杏',saffron,[(cream,[(.629,.282,.352,.134,.11,.58),(.39,.726,.29,.117,-.21,.6)]),
              (tangerine,[(.79,.47,.208,.151,.24,.53)])]),
 ('秋朱',tangerine,[(red,[(.457,.55,.38,.32,-.086,.47),(.172,.414,.133,.265,.44,.47)])]),
 ('琉璃红',(221,43,40),[(cream,[(.097,.485,.121,.28,.31,.73)]),
                   (tangerine,[(.79,.503,.218,.172,-.226,.45)])]),
 ('云绶',pearl,[(red,[(.838,.553,.112,.153,.28,.25),(.679,.372,.112,.21,-.44,.28),
                              (.493,.514,.148,.226,.164,.19),(.218,.601,.122,.204,-.2,.24)]),
             (ink,[(.71,.567,.048,.087,.25,.39),(.288,.442,.058,.083,-.2,.29)])]),
 ('落枫',red,[(pearl,[(.18,.29,.272,.18,.262,.21),(.47,.671,.132,.173,-.567,.26),
                          (.839,.355,.189,.166,.078,.24)]),
              (ink,[(.648,.467,.119,.174,-.56,.26),(.356,.479,.082,.126,.4,.24),
                    (.519,.273,.067,.068,-.1,.43),(.181,.63,.068,.133,-.2,.29)])]),
 ('月白',pearl,[(saffron,[(.812,.318,.166,.208,-.25,.14),(.657,.49,.138,.176,.23,.26),
                          (.286,.524,.178,.192,-.33,.268),(.205,.629,.115,.121,.05,.24)])])
]

def smooth(a,b,t):
    q=np.clip((t-a)/(b-a),0,1)
    return q*q*(3-2*q)

def pigment(index,res=512):
    # A separate repeating grain for each side keeps the belly seam quiet.
    rng=np.random.default_rng(1993+index*3763)
    v,u=np.mgrid[0:res,0:res].astype(np.float32)
    u=(u+.5)/res;v=(v+.5)/res
    def wash(n):
        raw=rng.normal(0.,1.,(n,n)).astype('f')
        x=u*n;y=v*n
        i=x.astype(int);j=y.astype(int)
        fx=smooth(0,1,x-i);fy=smooth(0,1,y-j)
        def pick(k):return (1.-fx)*raw[(j+k)%n,i%n]+fx*raw[(j+k)%n,(i+1)%n]
        return (1.-fy)*pick(0)+fy*pick(1)
    a,b,c,d=(wash(n) for n in [7,20,47,118])
    colour=np.broadcast_to(np.array(skins[index][1],dtype='f'),(res,res,3)).copy()
    x=u+.013*a+.003*c
    y=v+.016*b+.0027*d
    goose=.107*a+.084*b+.051*c+.021*d
    for rgb,strokes in skins[index][2]:
        mask=np.zeros_like(v)
        for h,k,w,t,s,edge in strokes:
            dy=(y-k)/t;dx=(x-h-s*(y-k))/w
            r=np.sqrt(dx**2+dy**2)
            rr=r+goose*(.86 if w<.08 else 1)
            mask=np.maximum(mask,1-smooth(1-edge*.73,1+edge*.61,rr))
        colour+=mask[...,None]*(np.array(rgb)-colour)
    # Countershading with a pale abdomen and a continuous branchial border.
    crown=.5-.5*np.cos(tau*v)
    under=1-smooth(.039,.303,crown+.049*a)
    colour+=(.862*under)[...,None]*(np.array([251,219,177])-colour)
    edge=.731+.058*np.cos(tau*v)+.024*np.cos(2*tau*v)
    operculum=np.exp(-((u-edge)/.006)**2)*np.sin(v*tau)**2
    snout=smooth(.884,.995,u)
    colour+=(snout*.181)[...,None]*(np.array([255,188,123])-colour)
    # Interlocking rows open away from the jaw. Both embossing and
    # pigment cross the seam at an integer number of rows.
    row=v*26+.153*np.sin(tau*u)+.11*a
    offset=row%1-.5
    phase=(33.4*u+.5*(np.floor(row)%2)+.55*offset**2+.092*b+.03*c)%1
    fine=smooth(.009,.187,u)*(1-smooth(edge-.056,edge+.021,u))
    fine*=.33+.67*smooth(.13,.61,crown)
    high=np.exp(-((phase-.241)/.157)**2)*np.maximum(0,1-3.86*offset**2)
    groove=np.exp(-((phase-.084)/.105)**2)+.47*smooth(.358,.485,abs(offset))
    # Subtle interrupted lateral line, broken up at irregular intervals.
    line=np.exp(-((abs(v-.5)-.254-.016*np.sin(u*4))/.0047)**2)
    lateral=line*fine*(.37+.66*(np.sin(u*tau*33.4)>.06))
    color_shift=.982+.019*a+.013*c+.013*d+.032*snout
    value=(color_shift+fine*(.089*high-.095*groove)-.161*operculum-.214*lateral)
    colour*=value[...,None]
    form=.527+.031*c+.021*d+fine*(.339*high-.303*groove)-.289*operculum-.201*lateral
    return np.clip(np.rint(np.dstack((colour,form*255.))),0,255).astype('uint8')

def canvas():
    for i,(name,*_) in enumerate(skins):
        im=bpy.data.images.new('锦鳞 %02d · '%i+name,512,512,alpha=True)
        im.colorspace_settings.name='Non-Color'
        im.alpha_mode='CHANNEL_PACKED'
        im['fish_pattern']=i
        im['channels']='RGB pigment sRGB, A scale relief. +U forward. Belly seam at V=0.'
        im.use_fake_user=True
        image=(pigment(i).astype('f')/255.).reshape(-1)
        im.pixels.foreach_set(image)
        im.update()
        im.file_format='PNG'
        im.pack()
def attach(mat):
    graph=mat.node_tree
    bsdf=graph.nodes.get('Principled BSDF')
    node=graph.nodes.new('ShaderNodeTexImage')
    node.image=next(im for im in bpy.data.images if im.get('fish_pattern')==6)
    node.location=(-670,0)
    node.label='选择锦鳞 00 至 08 · RGB 色 / A 鳞片'
    gamma=graph.nodes.new('ShaderNodeGamma');gamma.inputs[1].default_value=2.18
    gamma.location=(-328,310)
    bump=graph.nodes.new('ShaderNodeBump');bump.location=(-360,-122)
    bump.inputs['Strength'].default_value=.39;bump.inputs['Distance'].default_value=.001
    graph.links.new(node.outputs['Color'],gamma.inputs[0])
    graph.links.new(gamma.outputs[0],bsdf.inputs['Base Color'])
    graph.links.new(node.outputs['Alpha'],bump.inputs['Height'])
    graph.links.new(bump.outputs[0],bsdf.inputs['Normal'])
    graph.nodes.active=node

def save(dst):
    # Reopen the master and read the artist's actual packed layers, preserving
    # paint changes made since creation, regardless of the brush recipe above.
    imgs=sorted((i for i in bpy.data.images if 'fish_pattern' in i),key=lambda i:i['fish_pattern'])
    if [i['fish_pattern'] for i in imgs]!=list(range(9)): raise ValueError('Expected nine canvases')
    payload=bytearray();stats=[]
    for i in imgs:
        if tuple(i.size)!=(512,512) or i.colorspace_settings.name!='Non-Color' or not i.packed_file:
            raise ValueError(i.name+' must be a packed 512px data texture')
        x=np.empty(512*512*4,'f');i.pixels.foreach_get(x)
        b=np.rint(x*255).clip(0,255).astype('u1').tobytes()
        stats.append(dict(name=i.name,pattern=i['fish_pattern'],layer=8+i['fish_pattern'],
            bytes=len(b),sha256=hashlib.sha256(b).hexdigest()))
        payload.extend(b)
    dst.mkdir(exist_ok=True,parents=True)
    out=struct.pack('<4sIII',b'WLT1',512,9,zlib.crc32(payload))+payload
    (dst/'scales.bin').write_bytes(out)
    (dst/'scales.json').write_text(json.dumps(dict(canvases=stats,sha256=hashlib.sha256(out).hexdigest()),
        ensure_ascii=False,indent=2)+'\n')
    print('fish pigment',len(out),'bytes',hashlib.sha256(out).hexdigest())

if __name__=='__main__':save(Path(sys.argv[sys.argv.index('--')+1]).resolve())
