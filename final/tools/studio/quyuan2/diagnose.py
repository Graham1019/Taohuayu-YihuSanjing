"""Run diagnostic replacements in a fresh disposable viewer copy.

Supply the actual built executable, the directory produced by fixture.py
and a fresh work directory. --slots is ONLY for a tagged, otherwise identical
first-round WLM export. No input assets are modified.
"""
import argparse
import csv
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import zlib

import numpy as np
from PIL import Image, ImageDraw, ImageFont

here = Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
import retake
# The inspection view bypasses the art grade, so these are measured in
# the matched neutral display curve with the original scene perspective.
solid = '''
#ifndef GARDEN
    if(studioView>=20 && studioView<=21){
        int m=int(id.y+.5);
        vec3 mark=vec3(.019);
        if(m==501)mark=vec3(.95,.032,.028);
        if(m==502)mark=vec3(.043,.87,.1);
        if(m==503)mark=vec3(.034,.57,.85);
        if(m==504)mark=vec3(.84,.03,.46);
        if(m==505||m==506)mark=vec3(.39,.07,.65);
        if(m==507||m==518||m==519||m==542||(m>=535&&m<=538))mark=vec3(.024,.14,.87);
        if(m==508||(m>=539&&m<=541))mark=vec3(.15,.67,.56);
        if(m==509)mark=vec3(.73,.18,.038);
        if(m==510||m==511||m==512)mark=vec3(.88,.62,.029);
        if(m==513)mark=vec3(.4,.47,.48);
        if(m==514||m==515)mark=vec3(.88,.79,.57);
        if(m==516||m==517)mark=vec3(.82,.404,.038);
        if(m==528)mark=vec3(.07,.151,.678);
        if(m==529)mark=vec3(.131,.689,.52);
        if(m==530)mark=vec3(.717,.057,.103);
        if(m==531)mark=vec3(.059,.701,.84);
        if(m==532)mark=vec3(.32,.03,.466);
        if(m==533)mark=vec3(.811,.081,.39);
        if(m==534)mark=vec3(.98,.662,.01);
        int slot=finishIndex(k);
        if(studioView==21 && studio && slot>=0)
            mark=textureGrad(studioSurface,vec3(tex/.4,slot),dFdx(tex/.4),dFdy(tex/.4)).rgb;
        scene=vec4(mark,1.);
        identity=vec4(0.);
        return;
    }
#endif
'''
leaf = '''
    if(studioView>=22 && studioView<=27 && k>=33 && k<=43){
#ifdef SHOOT_MASK
        // Inspect the atlas itself before the sample pattern is applied.
        gl_SampleMask[0]=-1;
#endif
        vec4 tr=k==43?vec4(pigment,1.):spraySample(tex);
        if(studioView!=22 && tr.a<.479)discard;
        vec3 ink=vec3(tr.a);
        if(studioView==23)ink=.5+.5*normalize(normalW);
        if(studioView==24)ink=gl_FrontFacing?vec3(.12,.71,.91):vec3(.91,.24,.041);
        if(studioView==25)ink=pow(max(pigment,vec3(.0001)),vec3(2.18));
        if(studioView==26)ink=pow(max(unwashed,vec3(.0001)),vec3(2.18));
        if(studioView==27)ink=tr.rgb/max(tr.a,.001);
        scene=vec4(ink,1.);
        identity=vec4(0.);
        return;
    }
'''

def grid():
    """A fresh 40 cm engineering chart. Each labelled square = 10 cm."""
    im = Image.new('RGB',(512,512))
    font = ImageFont.load_default(size=38)
    d = ImageDraw.Draw(im)
    for i in range(16):
        x, y = 128*(i%4), 128*(3-i//4)
        d.rectangle((x, y, x+127, y+127), (33+25*(i%4), 34+23*(i//4), 90 if (i+i//4)%2 else 30), (7,8,10),3)
        d.text((x+37,y+28),f'{i+1:02d}',(225,222,178),font=font)
        d.line((x+16,y+110,x+98,y+110),fill=(232,38,28),width=7)
        d.polygon([(x+94,y+99),(x+119,y+110),(x+94,y+121)], (255,53,27))
        d.line((x+17,y+105,x+17,y+24),fill=(13,232,60),width=7)
        d.polygon([(x+7,y+31),(x+17,y+7),(x+27,y+31)], (27,238,46))
    return np.array(im)[::-1]

def write_atlas(file, raw):
    data = raw.tobytes()
    file.write_bytes(struct.pack('<4sIII', b'WLT1', 512, len(raw), zlib.crc32(data))+data)

def tweak(path, *pairs):
    src = path.read_text(encoding='utf-8')
    for needle, replacement in pairs:
        if src.count(needle)!=1:
            raise ValueError(f'Check insertion point {path} {needle}')
        src=src.replace(needle, replacement)
    path.write_text(src, encoding='utf-8')

def score(out):
    # 2.50m field, four card centres from fixture.py, plus or minus six pixels.
    rows = []
    for mode in ['flat','direction']:
        pixels = np.array(Image.open(out/mode/'centre.png'))
        for i in range(4):
            x = round(960+(i-1.5)*.6*768)
            swatch = np.median(pixels[289:299,x-5:x+5,:],axis=(0,1))
            rows.append([mode,i,*map(int,swatch)])
    with (out/'axes.csv').open('w',newline='',encoding='utf8') as f:
        csv.writer(f).writerows([['mode','card','red','green','blue'],*rows])
    v = np.array([line[2:] for line in rows]).astype(float)
    assert np.ptp(v[:4],axis=0).max()<10, rows
    d = v[4:]-v[:4]
    assert (np.sign(d[:,:2])==[[1,1],[-1,1],[1,-1],[-1,1]]).all(), rows
    print('Normal channels on four planes',rows,flush=True)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe',type=Path)
    ap.add_argument('fixture',type=Path)
    ap.add_argument('out',type=Path)
    ap.add_argument('--slots',type=Path,help='Directory containing the four qy WLMs with only part tags changed')
    ap.add_argument('--only',nargs='+',choices=('axes','slots','leaf'))
    args=ap.parse_args()
    out=args.out.resolve()
    if out.exists() or args.exe.parent.resolve() in out.parents:
        raise FileExistsError('Use a new output directory outside the runtime')
    out.mkdir(parents=True)
    binary=out/'instrument'/args.exe.name
    shutil.copytree(args.exe.resolve().parent,binary.parent)
    runtime=binary.parent/'assets'
    shaders=runtime/'shaders'
    if args.slots:
        for tag in 'smdf':
            name=f'qy-{tag}.wlm'
            shutil.copyfile(args.slots/name,runtime/'studio/architecture'/name)
    # No conditional logic remains in the game. Only this temporary copy gains
    # the instrumented views. 9, 10 and 14 are native to the unmodified game.
    original=(runtime/'studio/coats.bin').read_bytes()
    assert struct.unpack_from('<4sIII',original)==(b'WLT1',512,8,zlib.crc32(original[16:]))
    base=np.frombuffer(original,dtype=np.uint8,offset=16).reshape(8,512,512,4)
    atlas=runtime/'studio/coats.bin'
    groups=args.only or ['axes','slots','leaf']
    def take(label, mode, shots=None):
        env=retake.viewer_env(WL_INSPECT=str(mode))
        if shots:
            lines=(here/'stations.txt').read_text(encoding='utf8').splitlines()
            samples = [line for line in lines if line and line.split()[0] in shots.split()]
            assert len(samples)==len(shots.split())
            slate=out/(label+'.txt')
            slate.write_text('\n'.join(samples)+'\n',encoding='utf8')
        else:
            env['WL_MATERIAL_RIG_DIR']=str(args.fixture.resolve()/'studio')
            slate=args.fixture/'axes.txt'
        subprocess.run([sys.executable,here.parent/'retake.py',binary,out/label,'--slate',slate],
                       env=env,check=True)
    if 'axes' in groups:
        data=base.copy()
        data[:,:,:,:]=[128,128,109,128]
        data[2,:,:,2]=31
        data[0,:,:,2]=232
        write_atlas(atlas,data)
        take('roughness',9)
        take('flat',10)
        data[1,:,:,:2]=[182,167]
        write_atlas(atlas,data)
        take('direction',10)
        take('channels',14)
        score(out)
    atlas.write_bytes(original)
    bay=runtime/'studio/bay.bin'
    calibrated=bay.exists() and not args.slots
    if 'slots' in groups:
        shots='bay beam step frame tile end post eave'
        if calibrated:shots+=' namefront name-seal plaque tea-face tea-rake wall-face wing-rake'
        take('unreplaced',14,'bay step')
        change=bay if calibrated else atlas
        raw=change.read_bytes()
        amount=struct.unpack_from('<I',raw,8)[0]
        data=np.frombuffer(raw,dtype=np.uint8,offset=16).reshape(amount,512,512,4).copy()
        # On the second pass the posts actually read layer 18 (slot 1 in
        # bay.bin). Replacing the legacy coat would miss the new stock.
        data[1,:,:,:3]=grid()
        write_atlas(change,data)
        take('replaced',14,'bay step')
        change.write_bytes(raw)
        for key in ('bay','step'):
            x=np.asarray(Image.open(out/'unreplaced'/(key+'.png'))).astype('i2')
            y=np.asarray(Image.open(out/'replaced'/(key+'.png'))).astype('i2')
            different=int(np.sum(np.max(abs(x-y),axis=2)>16))
            print('Measured texture replacement',change.name,key,different,flush=True)
            if key=='bay':assert different>5000
        tweak(shaders/'westSurface.glsl', ('    vec3 v=eye-world;',solid+'\n    vec3 v=eye-world;'))
        take('kinds',20,shots)
        data=base.copy()
        data[:,:,:,:3]=grid()
        write_atlas(atlas,data)
        Image.fromarray(grid()[::-1]).save(out/'chart.png')
        take('grid',21,shots)
    atlas.write_bytes(original)
    if 'leaf' in groups:
        tweak(shaders/'westShape.glsl', ('out vec3 world, normalW, pigment;', 'out vec3 world, normalW, pigment;\nout vec3 unwashed;'),
              ('    coat=vertex;', '    coat=vertex;\n    unwashed=albedo;'))
        tweak(shaders/'westSurface.glsl', ('in vec3 world, normalW, pigment;', 'in vec3 world, normalW, pigment;\nin vec3 unwashed;'),
              ('    plantFragment(c,tex,id.x,id.y,world,objectInfo.xy);', leaf+'\n    plantFragment(c,tex,id.x,id.y,world,objectInfo.xy);'))
        for index,label in enumerate('alpha normal face tint pigment ink'.split(),22):
            take(label,index,'bough peak side frond blade-top'+(' green-high lee-rear' if calibrated else ''))
        if calibrated:
            post='''
#ifdef GARDEN
    if(studioView==28||studioView==29){
        vec3 mark=vec3(.01);
        float area=shootCoverage;
#ifdef SHOOT_MASK
        gl_SampleMask[0]=shootBits;
        bvec4 live=notEqual(ivec4(shootBits)&ivec4(1,2,4,8),ivec4(0));
        area=.25*dot(vec4(live),vec4(1.));
#endif
        if(k==38&&tex.x>=2.&&tex.x<3.){
            mark=studioView==28 ? .5+.5*n :
                vec3(.19*log2(max(1.,2048.*max(length(dFdx(tex)),length(dFdy(tex))))),
                     .125*floor(fract(tex.y)*4.),area);
        }
        if(k==43&&id.y>=4.&&id.y<5.)mark=studioView==28?.5+.5*n:vec3(.064,.81,.253);
        if(k==32&&id.y>=2.&&id.y<4.)mark=studioView==28?.5+.5*n:vec3(.71,.18,.01);
        scene=vec4(mark,shootCoverage);
        identity=vec4(0.);
        return;
    }
#endif
'''
            tweak(shaders/'westSurface.glsl',('    float nl=dot(n,sun);',post+'\n    float nl=dot(n,sun);'))
            take('mapped',28,'bough peak side frond blade-top root')
            take('footprint',29,'bough peak side frond blade-top root')
    (out/'receipt.json').write_text(json.dumps(dict(groups=groups,tagged=bool(args.slots),bay=calibrated,
             chart_tile_cm=40,roughness_bytes=[31,232],direction_bytes=[182,167]),indent=2)+'\n')

if __name__=='__main__':
    main()
