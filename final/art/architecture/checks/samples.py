"""Measure original 1920x1080 RGB readbacks from the GL survey program.

The encoded luma metrics here are relative image checks, not radiometry.
No colour profile, resizing or edits are applied to the original files.
"""
import argparse
import csv
from hashlib import sha256
from pathlib import Path

from PIL import Image
import numpy as np

GATE={'west_mid':(.314,.537,.330,.657),'east_mid':(.67,.537,.686,.657),
      'west_toe':(.313,.748,.331,.815),'east_toe':(.669,.748,.687,.815),
      'west_beam':(.182,.397,.272,.428),'east_beam':(.727,.397,.817,.428),
      'crest':(.386,.236,.614,.247),'sky':(.318,.029,.689,.096)}


def image(path,frame):
    with (path/'stations.csv').open(encoding='utf-8-sig') as f:
        rows=[r for r in csv.DictReader(f) if r['frame']==frame]
    if len(rows)!=1:
        raise ValueError((path,frame))
    file=path/(frame+'.png')
    if sha256(file.read_bytes()).hexdigest()!=rows[0]['sha256']:
        raise ValueError(file)
    with Image.open(file) as im:
        if im.size!=(1920,1080) or im.mode!='RGB':
            raise ValueError((file,im.mode,im.size))
        return np.array(im)


def gate(base,groups):
    yield ('station','series','region','u0','v0','u1','v1','med_srgb_luma_255',
           'p95_srgb_luma_255','clip_any_channel_percent')
    for group in groups:
        for key in ('LL-entry-night','LL-entry-rain','LL-entry-day'):
            img=image(base/group,key)
            h,w=img.shape[:2]
            for name,(u,v,a,b) in GATE.items():
                rgb=img[round(h*v):round(h*b),round(w*u):round(w*a),:3]
                arr=rgb @ np.array([.2126,.7152,.0722])
                mid,p95=np.round(np.percentile(arr,[50,95]),2)
                yield key,group,name,u,v,a,b,mid,p95,round(float(100*np.mean(rgb.max(axis=2)==255)),3)


def tower(base,groups):
    yield ('station','series','sampled_pixels','warm_pixels')
    key='LF-cross-sunset'
    for group in groups:
        img=image(base/group,key).astype(np.int16)
        y,x=np.indices(img.shape[:2])
        r,g,b=img.transpose(2,0,1)
        roi=(312<y)&(y<365)&(abs(x-960)<.34*(y-296))
        yield key,group,roi.sum(),np.count_nonzero(roi&(r>g+11)&(g>b))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('kind',choices=('gate','tower'))
    p.add_argument('parent',type=Path)
    p.add_argument('output',type=Path)
    p.add_argument('series',nargs='+',help='Folders below parent with stations.csv + paired PNGs')
    args=p.parse_args()
    sample=gate if args.kind=='gate' else tower
    rows=list(sample(args.parent,args.series))
    with args.output.open('w',encoding='utf-8',newline='') as f:
        csv.writer(f,lineterminator='\n').writerows(rows)
    print(len(rows)-1,'measurements')


if __name__=='__main__':
    main()
