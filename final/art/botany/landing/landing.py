"""Hand-fitted entry bank for Quyuan. One-time Blender authoring recipe.

The packed LandingBed.blend and LeeBed.blend can be edited or recooked without this script.
Rebuilding this starting point always requires a *new* output directory.
Coordinates in the master: east, north, up. Heights are above lake datum.
"""
from pathlib import Path
from math import sin,cos,pi,tau,sqrt,hypot,exp
from random import Random
import sys,hashlib,json,argparse
import bpy
import numpy as np
from mathutils import Vector as V
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
from atelier import Sheet,unit,orient,Z,relative_packing,clear_browser_history

def ease(a,b,x):
    t=np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)
def light(c):
    return tuple(((v+.055)/1.055)**2.4 if v>.04045 else v/12.92 for v in c)
def channel(im):
    data=np.empty(1024*1024*4,dtype=np.float32)
    im.pixels.foreach_get(data)
    return data.reshape(1024,1024,4)
def folder(root,name):
    c=bpy.data.collections.new(name)
    root.children.link(c)
    return c

# Poly Haven / eye-candy.xyz / Mud Forest (CC0), physical width 2.35 m.
sha={
    'diff':'b9a337f1c3a34f1dbbec0685e7e994e8581166c5a1e4629e9cf5b3f8cf2f8580',
    'nor_gl':'ebc74891dafa8650dd6c7ec799a4e0d581355df8bfb921fad90a1b90a8dc1d13',
    'rough':'7f3b442f2ff5526ec5977b2f428ea8898edd4fa53362eeee2a66f57de92f86f8',
    'disp':'844d465f5d7a51b3139410e28a7614aaa2469738144caf9e14774ca4cfb189a0',
}
def scan(root):
    layers={}
    for key,digest in sha.items():
        p=(root/('mud_forest_'+key+'_1k.png')).resolve()
        assert hashlib.sha256(p.read_bytes()).hexdigest()==digest,p
        im=bpy.data.images.load(str(p))
        im.name='ore.'+key
        im.colorspace_settings.name='sRGB' if key=='diff' else 'Non-Color'
        assert tuple(im.size)==(1024,1024)
        im.pack()
        relative_packing(im,'//sources/'+p.name)
        layers[key]=im
    return layers

def unpack(master,output):
    """Unpack just the four original CC0 channels from an existing master."""
    bpy.ops.wm.open_mainfile(filepath=str(master.resolve()),load_ui=False,use_scripts=False)
    output.mkdir(exist_ok=False)
    for key in sha:
        p=output/('mud_forest_'+key+'_1k.png')
        p.write_bytes(bpy.data.images['ore.'+key].packed_file.data)
    return output

class Paint:
    def __init__(self,layers):
        self.materials={}
        for i,name in enumerate(('林下 • 壤','冲积 • 碎砾','落羽 • 去岁','麦冬 • 细叶','矮丛 • 草心')):
            kind=56+i
            m=bpy.data.materials.new(name)
            m['wl_kind']=kind
            m['wl_part']=0.
            m['wl_srgb']=(1.,1.,1.)
            m.roughness=(.767,.814,.736,.49,.611)[i]
            self.materials[kind]=m
            m.use_nodes=True
            tree=m.node_tree;nd=tree.nodes;link=tree.links.new
            nd.clear()
            out=nd.new('ShaderNodeOutputMaterial')
            out.location=(710,0)
            p=nd.new('ShaderNodeBsdfPrincipled')
            p.location=(410,0)
            p.inputs['Roughness'].default_value=m.roughness
            link(p.outputs[0],out.inputs['Surface'])
            tint=nd.new('ShaderNodeVertexColor')
            tint.layer_name='wl_color';tint.location=(-840,430)
            if kind!=56:
                rgb=nd.new('ShaderNodeGamma')
                rgb.location=(-210,410)
                rgb.inputs[1].default_value=2.2
                link(tint.outputs[0],rgb.inputs[0])
                link(rgb.outputs[0],p.inputs['Base Color'])
                continue
            sample={}
            for k,ch in enumerate(sha):
                t=nd.new('ShaderNodeTexImage')
                t.image=layers[ch];t.label=ch;t.location=(-830,176-300*k)
                sample[ch]=t.outputs[0]
            mask=nd.new('ShaderNodeSeparateColor')
            mask.location=(-480,430)
            link(tint.outputs[0],mask.inputs[0])
            earth=nd.new('ShaderNodeMixRGB');earth.location=(-210,244)
            earth.inputs[1].default_value=(*light((.349,.368,.144)),1.)
            link(mask.outputs[0],earth.inputs[0])
            link(sample['diff'],earth.inputs[2])
            link(earth.outputs[0],p.inputs['Base Color'])
            link(sample['rough'],p.inputs['Roughness'])
            norm=nd.new('ShaderNodeNormalMap');norm.location=(-242,-306)
            norm.inputs['Strength'].default_value=.68
            link(sample['nor_gl'],norm.inputs['Color'])
            link(norm.outputs[0],p.inputs['Normal'])
            # The displacement scan supplies the undulations in the grid.
            # Its node is a labelled source, not a second render-time bump.
    def __call__(self,kind,_):return self.materials[kind]

def field(data):
    """Unsigned distance in metres using axial and diagonal relaxations."""
    d=np.where(data,0.,6.)
    for k in range(90):
        t=np.pad(d,1,mode='edge')
        d=np.minimum(d,np.minimum.reduce((t[1:-1,:-2],t[1:-1,2:],t[:-2,1:-1],t[2:,1:-1]))+.01)
        d=np.minimum(d,np.minimum.reduce((t[:-2,:-2],t[:-2,2:],t[2:,:-2],t[2:,2:]))+.01414214)
    return d

def noise(seed,scale):
    rng=np.random.default_rng(seed)
    n=rng.standard_normal((361,361))
    f=np.fft.fftfreq(361)
    g=np.exp(-2*pi*pi*(scale*100)**2*(f[:,None]**2+f[None,:]**2))
    a=np.fft.ifft2(np.fft.fft2(n)*g).real
    return a/np.std(a)

class Site:
    def map_surface(self):
        """Default map follows the flat survey. A steep bank can unfold it."""

    def profile(self,record):
        return np.load(record)['millimetres']

    def __init__(self,record,layers,lee=False,verge=None):
        self.lee=lee
        self.verge=verge
        mm=self.profile(record)
        self.soil,wood,stone,bank,walk,deck=np.moveaxis(mm.astype('d')/1000.,2,0)
        j,i=np.indices(self.soil.shape)
        east,north=self.e,self.n=(i-180)*.01,(180-j)*.01
        self.slant=np.hypot(*np.gradient(self.soil,.01))
        bole=(wood>self.soil-.009)|(east**2+north**2<.505**2)
        if lee:
            # Keep the 34–70 mm loam gap between the road and the leaning
            # bole. Broad dilation of the contact ring would close this slit.
            r=np.hypot(east,north)
            bins=192
            phi=(np.arctan2(north,east)*bins/tau)%bins
            rim=np.zeros(bins)
            at=wood>self.soil-.009
            np.maximum.at(rim,np.rint(phi[at]).astype(int)%bins,r[at])
            valid=np.nonzero(rim)[0]
            if len(valid)<bins*.8:raise ValueError('Incomplete lee collar trace')
            radius=np.interp(phi,valid,rim[valid],period=bins)
            bole=(r<=radius)|at
        self.edge=field(bole)-field(~bole)
        hard=(stone>self.soil+.004)|(walk<(.003 if lee else .023))|(bank<.03)|(deck>self.soil+.015)
        self.clearance=field(hard)
        self.walk=walk
        self.u=.521+east/2.35
        self.v=.413+north/2.35
        if lee:
            self.u+=.279
            self.v-=.187
        if verge:
            self.u+=verge.du
            self.v+=verge.dv
        self.map_surface()
        h=channel(layers['disp'])[:,:,0]
        h=h[(self.v*1024).astype(int)%1024,(self.u*1024).astype(int)%1024]
        g=(h-np.mean(h))/np.std(h)
        key=verge.seed if verge else 0
        r0,r1,r2,r3=noise(71+key,.128),noise(241+key,.052),noise(505+key,.022),noise(881+key,.006)
        # A longer washed apron on the low, lake-facing side and a much
        # thinner patch between the walk and the west root. No channel is
        # randomised again per LOD or tied to a camera's position.
        self.grit=r1*.648+r2*.398+r3*.344
        spread=.474+.163*ease(-.31,.58,east)+.067*r0+.032*r1+.01*r2
        if lee:spread=.238+.056*r0+.036*r1+.018*r2
        if verge:spread+=verge.width
        reach=np.minimum(spread-self.edge,self.clearance-.012)
        if lee:reach=np.minimum(spread-self.edge,self.clearance-.004)
        reach=np.minimum(reach,1.588-np.maximum(abs(east),abs(north)))
        # The inner lip is buried. Do not fade turf back in at its seam
        # with the root, even under a buttress that curls over the bank.
        skirt=ease(.022,.235,reach)
        reach=np.minimum(reach,.186+self.edge)
        outer=ease(-.073,.122,reach)
        if lee:
            skirt=ease(.003,.049,reach)
            outer=ease(-.009,.035,reach)
        lip=ease(.12,.0,self.edge)
        mask=.271+.562*ease(.32,.03,self.edge)+.139*r0+.151*r1+.128*r2+.124*r3
        mask=np.maximum(mask,.985*ease(.121,-.01,self.edge))
        self.weight=np.clip(mask*skirt,0.,1.)
        self.moist=np.clip(ease(.901,.25,self.soil)*.58+.123*r0+.115*r1+.81*lip,0.,1.)
        self.rim=1.-ease(.07,1.2,bank)
        self.relief=.013+(.024+.009*r0)*lip+skirt*(.0042*r1+.0031*r2+.0027*g+.0013*r3)
        self.relief=np.maximum(.008,self.relief)*outer-(1.-outer)*.013
        if lee:
            # A lower ridge along the swept margin. The soil is tucked under
            # the turf before reaching paving, revetment and the lake edge.
            self.relief=np.minimum(self.relief,.021+.003*r2)
            margin=ease(.149,.022,walk)
            self.relief+=margin*outer*(.0045*r1+.0022*r2)
            self.relief=np.minimum(self.relief,walk-.008)
        self.height=self.soil+self.relief
        self.reach=reach
        self.eligible=(self.edge>.036)&(self.edge<.698)&(self.clearance>.021)&(self.slant<.74)
        self.eligible&=(np.maximum(abs(east),abs(north))<1.52)
        if lee:self.eligible&=(self.edge<.26)&(self.reach>.012)
    def bed(self,lod):
        sheet=Sheet(56)
        step=(2,4,8)[lod]
        cache={}
        def point(j,i):
            key=(j,i)
            if key not in cache:
                c=(self.weight[key],self.moist[key],self.rim[key])
                p=(self.e[key],self.n[key],self.height[key])
                cache[key]=sheet.v(p,c,(self.u[key],self.v[key]),0.)
            return cache[key]
        for j in range(12,348,step):
            for i in range(12,348,step):
                t=self.reach[j:j+step+1:step,i:i+step+1:step]
                if t.max()<-.015:continue
                a,b,c,d=point(j,i),point(j+step,i),point(j+step,i+step),point(j,i+step)
                if abs(sheet.p[a][2]-sheet.p[c][2])<abs(sheet.p[b][2]-sheet.p[d][2]):
                    sheet.face(a,b,c);sheet.face(a,c,d)
                else:
                    sheet.face(d,a,b);sheet.face(b,c,d)
        return sheet
    def read(self,grid,x,y):
        x=180+x*100.;y=180-y*100.
        i,j=int(x),int(y)
        u=x-i;v=y-j
        return (grid[j,i]*(1.-u)+grid[j,i+1]*u)*(1.-v)+(grid[j+1,i]*(1.-u)+grid[j+1,i+1]*u)*v
    def surface(self,x,y):
        return max(self.read(self.soil,x,y),self.read(self.height,x,y))

def distribution(site):
    """One set of measured sites shared by all three meshes."""
    stones,leaves,flats,grasses=[],[],[],[]
    rng=Random(site.verge.seed if site.verge else 8571)
    occupied=[]
    def free(x,y,r):
        if any((x-u)**2+(y-v)**2<(r+w)**2 for u,v,w in occupied):return False
        occupied.append((x,y,r))
        return True
    if site.lee:
        # Fallen short shoots catch at an angle in the shallow groove.
        # Follow the tangent to each path. Keep the little tufts
        # out of the paving and occasional debris below the root.
        margin=site.verge.margin if site.verge else .074
        at=(site.edge>0.)&(site.edge<.09)&(site.clearance>.01)&(site.walk<margin)
        at&=(site.slant<.39)&(site.reach>.006)
        cells=list(zip(*np.nonzero(at)))
        rng.shuffle(cells)
        # Established clumps in wider cracks. Let a narrow blade run along
        # the joint when there is very little room for lateral spread.
        clumps=((-0.451,.037,.086),(-.232,.019,.053),(.107,.066,.11),(.428,.102,.073))
        tx,ty=-.588,.809
        heading=2.199
        if site.verge:
            clumps=site.verge.clumps
            tx,ty=-site.verge.ny,site.verge.nx
            heading=site.verge.heading
        for cell in cells:
            x,y=site.e[cell],site.n[cell]
            if site.clearance[cell]<.023:continue
            along=tx*x+ty*y
            for at,width,tip in clumps:
                d=abs(along-at)/width
                if d>1.5 or rng.random()>.63*exp(-d*d):continue
                scale=rng.uniform(.71,1.185)*(1.-.449*d)
                if free(x,y,.008):
                    grasses.append((x,y,tip*scale,rng.randrange(1000000)))
                break
        for cell in cells:
            x,y=site.e[cell],site.n[cell]
            margin=site.clearance[cell]
            roll=rng.random()
            if roll<.42 and margin>.018:
                span=rng.uniform(.035,.064)
                if free(x,y,.009):
                    leaves.append((x,y,heading+rng.uniform(-.431,.431)+rng.randrange(2)*pi,
                                   span,rng.randrange(1000000)))
            elif roll<.56 and site.grit[cell]>.15:
                if free(x,y,.008):stones.append((x,y,rng.uniform(.004,.008),rng.randrange(1000000)))
        print('SEAM',len(stones),len(leaves),len(grasses))
    sites=list(zip(*np.nonzero(site.eligible)))
    for _ in range(5250):
        cell=rng.choice(sites)
        x,y=site.e[cell],site.n[cell]
        edge=site.edge[cell]
        density=site.grit[cell]
        slope=site.slant[cell]
        gate=rng.random()
        if gate<.21 and len(stones)<132:
            if edge>.528 or rng.random()>.446+.39*density:continue
            r=.003+rng.random()**3*.023
            if r*1.4>site.clearance[cell]:continue
            if free(x,y,r+.006):stones.append((x,y,r,rng.randrange(1000000)))
        elif gate<.66 and len(leaves)<231:
            if slope>.61 or edge>.55 or rng.random()>.524-.267*density:continue
            a=rng.random()*tau
            size=rng.uniform(.033,.086)
            if edge<.042 or site.clearance[cell]<.054 or edge>.366:continue
            if free(x,y,.015):leaves.append((x,y,a,size,rng.randrange(1000000)))
        elif gate<.937 and len(grasses)<299:
            if edge<.061 or rng.random()>.193+.246*density+.21*(edge>.216):continue
            h=rng.uniform(.023,.063)+.038*site.moist[cell]
            h=min(h,site.clearance[cell]*.93)
            if free(x,y,.011):grasses.append((x,y,h,rng.randrange(1000000)))
        elif len(flats)<38 and edge>.192 and density>-.093 and site.clearance[cell]>.056:
            if free(x,y,.026):flats.append((x,y,rng.uniform(.022,.047),rng.randrange(1000000)))
    return stones,leaves,grasses,flats

def gravel(site,stones,lod):
    s=Sheet(57)
    for x,y,r,seed in stones:
        if lod and r<.021:continue
        rng=Random(seed)
        centre=V((x,y,site.surface(x,y)))
        a=orient(rng.random()*pi)
        b=Z.cross(a)*rng.uniform(.551,.89)
        h=r*rng.uniform(.167,.52)
        tone=V(rng.choice([(.473,.423,.341),(.32,.349,.318),(.388,.362,.321),(.548,.537,.499)]))
        part=rng.random()
        count=6+int(r>.009)+2*int(r>.018)
        top=s.v(centre+Z*h,tone,(.5,.5),part)
        ring=None
        sides=[(tau*(i+rng.uniform(-.21,.21))/count,rng.uniform(.728,1.149)) for i in range(count)]
        for t,z in ((.64,.742),(1.,.201),(.972,-1.38)) if not lod else ((.98,-.61),):
            row=[]
            for angle,k in sides:
                u=sin(angle)*k*t;v=cos(angle)*k*t
                base=centre+(a*v+b*u)*r
                base.z+=h*z*rng.uniform(.771,1.125)
                color=tone*(.583+.347*max(z,0.)+.158*rng.random())
                row.append(s.v(base,color,(.5+v*.4,.5+u*.4),part))
            for k in range(count):
                if not ring:s.face(top,row[k-1],row[k])
                else:s.face(ring[k-1],row[k-1],row[k],ring[k])
            ring=row
    return s

def reed(site,positions,lod,round_leaf=False):
    # Painted basal shade and folded edges. A tuft comes from one crown.
    # Grasses arch down the slope; the shorter companion herb is rosetted.
    s=Sheet(60 if round_leaf else 59)
    for i,(x,y,h,seed) in enumerate(positions):
        if lod and h<.056:continue
        rng=Random(seed)
        centre=V((x,y,site.surface(x,y)-.008))
        a=rng.uniform(0,tau)
        dry=rng.random()
        shade=rng.uniform(.72,1.17)
        for j in range(rng.randint(6,10) if round_leaf else rng.randint(5,12)):
            phase=rng.random()
            cast=orient(a+j*2.39996+rng.uniform(-.272,.267))
            right=Z.cross(cast)
            radius=h*rng.uniform(.358,.963)
            height=h*rng.uniform(.728,1.236)
            w=rng.uniform(.0018,.0049)
            if round_leaf:
                w*=2.89
                height*=.601
                radius*=1.142
            turn=rng.uniform(-.292,.243)
            stem=centre+orient(rng.random()*tau)*rng.uniform(0.,.006)
            if dry>.931 or phase>.936:tone=V((.534,.416,.218))
            elif round_leaf:tone=V((.249,.416,.127))
            else:tone=V(rng.choice([(.289,.386,.183),(.347,.445,.162),(.391,.418,.183),(.269,.319,.151)]))
            tone*=shade*rng.uniform(.931,1.287)
            tight=site.lee and site.read(site.walk,x,y)<.069
            if tight:
                radius*=.605
                height*=1.19
                tone*=.77
            prev=None
            grid=(0.,.68,1.) if lod else (0.,.22,.42,.61,.78,.91,1.)
            for k,t in enumerate(grid):
                p=stem+cast*(radius*t**1.323)+Z*(height*t*(1.46-t*t))+right*(radius*turn*t*t)
                if tight:
                    # Keep stems off the paving even through the arch.
                    inward=(site.verge.nx,site.verge.ny,0) if site.verge else (.809,.588,0)
                    p+=V(inward)*max(.0,.009-site.read(site.walk,p.x,p.y))
                z0=site.surface(p.x,p.y)
                if k:p.z=max(p.z,z0+.002*t)
                color=tone*(.395+.782*t**.652)
                if k+1==len(grid):
                    tip=s.v(p,color,(t,.5),phase)
                    s.face(prev[0],tip,prev[1])
                else:
                    width=w*(.323+.987*sin(t*pi) if round_leaf else 1.063-.586*t)
                    side=(right+Z*(turn-.215*t))*width*.5
                    row=[s.v(p-side,color*.831,(t,0.),phase),
                         s.v(p+side,color,(t,1.),phase)]
                    if prev:s.face(prev[0],row[0],row[1],prev[1])
                    prev=row
    return s

def litter(site,positions,lod):
    s=Sheet(58)
    for x,y,a,span,seed in positions:
        if lod and span<.069:continue
        rng=Random(seed)
        forward=orient(a)
        side=Z.cross(forward)
        turn=rng.uniform(-.29,.27)
        tone=V(rng.choice([(.538,.283,.141),(.754,.483,.211),(.657,.381,.158),(.692,.514,.266),(.354,.262,.141)]))
        tone*=rng.uniform(.627,.929)
        phase=rng.random()
        def node(t):
            p=V((x,y,0))+span*(forward*(t-.5)+side*(turn*t*t))
            p.z=site.surface(p.x,p.y)+.0018+.0023*sin(pi*t)
            return p
        prev=None
        for j in range(7):
            t=j/6.
            p=node(t)
            w=.00064*(1.-.54*t)
            row=[s.v(p-side*w,tone*.652,(t,0.),phase),s.v(p+side*w,tone*.72,(t,1.),phase)]
            if prev:s.face(prev[0],row[0],row[1],prev[1])
            prev=row
        if lod:continue
        for i in range(int(span/.0041)):
            t=.113+.89*i/int(span/.0041)
            neck=node(t)
            for sign in (-1,1):
                if rng.random()<.379:continue
                aim=unit(side*sign+forward*(rng.uniform(.179,.664)+.513*t))
                extent=rng.uniform(.0065,.0126)*(1.-.39*t*t)
                cross=Z.cross(aim)*rng.uniform(.0006,.001)
                tip=neck+aim*extent
                tip.z=max(neck.z+rng.uniform(-.002,.003),site.surface(tip.x,tip.y)+.001)
                tint=tone*rng.uniform(.846,1.162)
                s.face(s.v(neck-cross*.594,tint*.74,(0.,0.),phase),
                       s.v(tip-cross*.778,tint,(1.,.182),phase),
                       s.v(tip+cross*.778,tint,(1.,.818),phase),
                       s.v(neck+cross*.594,tint*.74,(0.,1.),phase))
    return s

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('textures',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--profile',type=Path)
    parser.add_argument('--lee',action='store_true')
    a=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    out=a.out.resolve()
    name='LeeBed.blend' if a.lee else 'LandingBed.blend'
    if (out/name).exists():raise FileExistsError('Choose a new output for a new authoring pass')
    if a.profile is None:a.profile=here/('lee.npz' if a.lee else 'landing.npz')
    out.mkdir(parents=True,exist_ok=True)
    if a.textures.suffix=='.blend':a.textures=unpack(a.textures,out/'scans')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.unit_settings.system='METRIC'
    sc.name='曲院 • 桥畔根际'
    sc['datum']='x east, y north, z above water. West Lake root (-1655.48, 0, -892.718)'
    if a.lee:
        sc.name='曲院 • 沿径杉木根际'
        sc['datum']='x east, y north, z above water. West Lake root (-1661.23, 0, -911.77)'
    layers=scan(a.textures);materials=Paint(layers)
    site=Site(a.profile,layers,a.lee)
    stones,leaves,grass,herbs=distribution(site)
    print('PLANT',len(stones),len(leaves),len(grass),len(herbs),flush=True)
    for lod in range(3):
        c=folder(sc.collection,['零 • 近看','壹 • 游径','贰 • 对岸'][lod])
        sheets=[site.bed(lod)]
        if lod<2:sheets.extend([gravel(site,stones,lod),litter(site,leaves,lod),
                                 reed(site,grass,lod),reed(site,herbs,lod,True)])
        for i,s in enumerate(sheets):
            key='qy-lip-' if a.lee else 'qy-bed-'
            o=s.finish(('覆土','冲砾','落羽','草叶','小叶')[i]+' · '+str(lod),c,key+str(lod),materials)
            if not o:continue
            o.hide_render=bool(lod)
            o.hide_set(bool(lod))
    clear_browser_history()
    bpy.ops.wm.save_as_mainfile(filepath=str(out/name),relative_remap=False,compress=True)
    sys.path.insert(0,str(here.parents[2]/'tools'/'studio'))
    import export,inspect_master
    inspect_master.main(out/'master.json')
    export.main(out/'interchange')
if __name__=='__main__':main()
