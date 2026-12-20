"""Reproject adjoining native frames of the fixed Quay zoom.

Use ../inlet/retreat.py --stations zoom or --stations tail for the public route.
The windows follow the same rays while the lens changes. Outputs compare
adjoining frames within one capture. Read them together with the original
images. The script does not attempt to remove wind, parallax or shadows.
"""
from pathlib import Path
from math import radians,tan
import argparse
import csv
import numpy as np
from PIL import Image

# x, y, width and height at m0335 on the 1920 x 1080 reference.
WINDOWS={'west':(648,399,138,124),'east':(791,378,156,142)}
FOV=39.92809481


def scale(row):
    return int(row['height'])/1080*tan(radians(.5*FOV))/tan(radians(.5*float(row['fov_y'])))


def region(row,name):
    x,y,w,h=WINDOWS[name]
    width,height=int(row['width']),int(row['height'])
    s=scale(row)
    left,top=(x-960)*s+width/2,(y-540)*s+height/2
    return tuple(map(int,(max(left,1),max(top,1),min(width-1,left+s*w),min(height-1,top+s*h))))


def pair(capture,row,prev,window):
    x0,y0,x1,y1=region(row,window)
    cx,cy=int(row['width'])/2,int(row['height'])/2
    factor=scale(prev)/scale(row)
    # Skip samples introduced at the frame edge by a wider lens.
    x0=max(x0,int(np.ceil(cx+(1.-cx)/factor)))
    y0=max(y0,int(np.ceil(cy+(1.-cy)/factor)))
    x1=min(x1,int(np.floor(cx+(cx-1.)/factor)))
    y1=min(y1,int(np.floor(cy+(cy-1.)/factor)))
    w,h=(x1-x0)//4*4,(y1-y0)//4*4
    if min(w,h)<8:return None
    offset=(factor,0.,cx+(x0-cx)*factor,0.,factor,cy+(y0-cy)*factor)
    with Image.open(capture/'frames'/(prev['frame']+'.ppm')) as old:
        a=old.transform((w,h),Image.Transform.AFFINE,offset,Image.Resampling.BILINEAR)
    with Image.open(capture/'frames'/(row['frame']+'.ppm')) as new:
        b=new.crop((x0,y0,x0+w,y0+h))
    def light(im):
        return np.asarray(im,dtype=np.float32)@np.array([.2126,.7152,.0722],np.float32)
    diff=light(a)-light(b)
    return np.abs(diff).mean(),np.abs(diff.reshape(h//4,4,w//4,4).mean((1,3))).mean()


def report(capture,events,context):
    with (capture/'frames/stations.csv').open(encoding='utf-8-sig') as f:
        rows={int(r['frame'][1:]):r for r in csv.DictReader(f)}
    for k,row in rows.items():
        if not 0<=k<=499:continue
        eye=np.array([float(row['eye_'+c])for c in 'xyz'])
        axis=np.array([float(row['dir_'+c]) for c in 'xyz'])
        if (np.linalg.norm(eye-[-1529.1016846,2.63,-803.40777588])>.001 or
            np.linalg.norm(axis-[-.9321603,.0396613,-.3598668])>.00001):
            raise ValueError('Unexpected camera in '+row['frame'])
    if not events:
        if next(iter(rows.values()))['quality']=='art':
            events=(52,59,223,236,336,341)
        else:
            events=(11,20,127,148,244,247,460,481)
    for n in sorted({j for k in events for j in range(k-context,k+context+1)}):
        if n-1 not in rows or n not in rows:continue
        line=[capture.name,str(n)]
        for k in WINDOWS:
            result=pair(capture,rows[n],rows[n-1],k)
            line.extend(['',''] if result is None else [f'{v:.4f}' for v in result])
        print(','.join(line))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture',type=Path,nargs='+')
    parser.add_argument('--event',action='append',type=int)
    parser.add_argument('--context',default=1,type=int)
    args=parser.parse_args()
    print('capture,new_frame,west_mae,west_block_mae,east_mae,east_block_mae')
    for d in args.capture:report(d,args.event,args.context)
