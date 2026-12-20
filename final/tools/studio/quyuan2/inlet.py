"""Locate sudden changes during the 30 fps --inlet zoom from film.py.

Compare full-resolution raw PPMs. Register consecutive images by focal
length, then search overlapping windows on an 8-pixel grid. These are
display values, not radiance. Wind, water and moving shadows can also
contribute. Use the frame numbers to review the real footage.

--probe-only writes short slates for fixed-time and fixed-lens repeats.
"""
import argparse
import math
from pathlib import Path
import sys

import numpy as np
from PIL import Image

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
import pair
import retake

size=(1920,1080)
grid=(240,135)
coordinate=('eye_x','eye_y','eye_z','dir_x','dir_y','dir_z')

def focal(row):
    return .5*size[1]/math.tan(.5*math.radians(float(row['fov_y'])))

def shrink(image,scale):
    w,h=size
    x=w*.5*(1.-scale)
    y=h*.5*(1.-scale)
    plane=image.resize(grid,Image.Resampling.BILINEAR,box=(x,y,w-x,h-y))
    return np.asarray(plane,float)

def measure(a,b,ratio):
    # Register at the larger of the two focal lengths. Coordinates of
    # the maximum refer to that common angular field, not the full crop.
    delta=np.abs(shrink(a,min(1.,ratio))-shrink(b,min(1.,1./ratio)))
    integral=np.pad(delta,((1,0),(1,0))).cumsum(0).cumsum(1)
    result={}
    for n in (8,16):
        window=(integral[n:,n:]+integral[:-n,:-n]-integral[:-n,n:]-integral[n:,:-n])/(n*n)
        # Second search stops at y=712, above most rippling water.
        for label,limit in [('full',grid[1]),('upper',89)]:
            region=window[:limit-n+1]
            y,x=np.unravel_index(region.argmax(),region.shape)
            key=f'{label}_{n*8}'
            result[key]=round(float(region[y,x]),4)
            result[key+'_x']=int(x*8+n*4)
            result[key+'_y']=int(y*8+n*4)
    return result

def sample(path,rows):
    result=[]
    prev=None
    for j,row in enumerate(rows):
        key=f'm{j:04d}'
        if row['frame']!=key or any(row[k]!=rows[0][k] for k in coordinate):
            raise ValueError(f'Unexpected camera motion at {key}')
        ppm=path/'frames'/(key+'.ppm')
        if retake.sha(ppm)!=row['sha256']:raise ValueError(ppm)
        with Image.open(ppm) as image:
            if image.size!=size or image.mode!='RGB':raise ValueError(ppm)
            f=focal(row)
            lum=image.convert('L')
            item={'frame':key,'quality':row['quality'],'fov_y':row['fov_y'],'gap_g':''}
            if 42<=j<=62:
                # Track the leaf underneath the small patch of bronze,
                # not a fixed pixel during the zoom. Linear interpolation
                # avoids rounding the centre to integral image coordinates.
                k=f/focal(rows[46])
                u=960.+(422.-960.)*k
                v=540.+(142.-540.)*k
                box=(k,0,u-10*k,0,k,v-10*k)
                crop=image.transform((21,21),Image.Transform.AFFINE,box,Image.Resampling.BILINEAR)
                item['gap_g']=round(float(np.asarray(crop)[:,:,1].mean()),4)
        if prev is not None:
            item.update(measure(prev,lum,last/f))
            result.append(item)
        prev,last=lum,f
    return result

def slates(out,rows):
    # Preserve every other field, including lens and bridge controls.
    for title,idx in [('moving',None),('still_time',6),('still_lens',13)]:
        selected=[]
        for j in (*range(41,63),*range(342,353)):
            words=rows[j]['slate'].split()
            anchor=rows[50 if j<100 else 347]['slate'].split()
            if words[1]!='@' or abs(float(words[13])-float(rows[j]['fov_y']))>1.e-4:
                raise ValueError(words)
            if idx is not None:words[idx]=anchor[idx]
            selected.append(' '.join(words))
        (out/(title+'.txt')).write_text('\n'.join(selected)+'\n',encoding='utf-8')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('before',type=Path)
    p.add_argument('after',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--probe-only',action='store_true')
    args=p.parse_args()
    if len(pair.audit(args.before,args.after,contents=False))!=500:
        p.error('Capture --inlet for both builds at 1920x1080, 30 fps')
    args.out.mkdir(parents=True)
    slates(args.out,retake.read(args.after/'stations.csv'))
    if args.probe_only:return
    for title,path in [('before',args.before),('after',args.after)]:
        data=sample(path,retake.read(path/'stations.csv'))
        retake.save(args.out/(title+'.csv'),data)
        gap=[x['gap_g'] for x in data if x['gap_g']!='']
        print(title,'max 21x21 tracked green step',round(float(np.max(abs(np.diff(gap)))),3))
        for key in ('full_64','upper_64','full_128','upper_128'):
            sample_row=max(data,key=lambda r:r[key])
            print(key,sample_row['frame'],sample_row[key],sample_row[key+'_x'],sample_row[key+'_y'])

if __name__=='__main__':main()
