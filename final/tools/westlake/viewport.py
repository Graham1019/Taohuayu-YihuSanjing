#!/usr/bin/env python3
"""Check rendered edges as well as dimensions on the first hidden GL back buffer.

Reproduces a WGL failure where GLFW reported the requested size but the first
read only populated a 960 by 540 lower-left rectangle. Needs Python 3.9+ and GL.
"""
from pathlib import Path
import argparse, hashlib, json, subprocess

def inspect(path, w, h):
    with path.open("rb") as fp:
        if fp.readline().strip() != b'P6' or fp.readline().split() != [str(w).encode(), str(h).encode()] or fp.readline().strip() != b'255':
            raise ValueError('Unexpected RGB8 PPM extent in '+str(path))
        pixels = fp.read()
    if len(pixels) != w*h*3:
        raise ValueError('Truncated PPM')
    # Do not use a driver-specific golden image. The selected daylight views
    # have several textured, lit objects on both sides and in the upper area.
    regions = {}
    for label,x0,y0 in (('upper',w//2,0),('right',w-64,h//2),('far',w-64,0),('origin',0,h-64)):
        data = b''.join(pixels[3*(w*y+x0):3*(w*y+x0+64)] for y in range(y0,y0+64))
        lit = sum(max(data[k:k+3]) > 4 for k in range(0,len(data),3))
        regions[label] = lit
        if lit < 4096//2 or len(set(data)) < 4:
            raise ValueError(f'{path.name} has an empty {label} edge ({lit}/4096 lit pixels)')
    return dict(image=path.name,size=[w,h],tested_pixels_per_region=4096,lit=regions,
                rgb_sha256=hashlib.sha256(pixels).hexdigest())

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--exe',required=True,type=Path)
    ap.add_argument('--out',required=True,type=Path)
    args=ap.parse_args()
    root=args.out.resolve()
    root.mkdir(parents=True, exist_ok=False)
    exe=args.exe.resolve(strict=True)
    result=[]
    for view,w,h in [('jingci-strike',1281,721),('leifeng',1920,1080)]:
        dest=root/(view+'.ppm')
        argv=[str(exe),'--hidden','--silent','--no-vsync','--clean','--width',str(w),'--height',str(h),
              '--lake',view,'--season','2','--weather','0','--hour','0','--capture',str(dest)]
        with (root/(view+'.log')).open('wb') as log:
            subprocess.run(argv,cwd=root,check=True,stdout=log,stderr=subprocess.STDOUT,timeout=240)
        result.append(inspect(dest,w,h))
    (root/'edges.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf8')
    print('Two full initial back buffers verified.')

if __name__=='__main__':
    main()
