"""Measure residual change during the fixed-eye zoom in film.py --under.

The patch lies under the foreground fronds, at the dark Y fork on the path.
Reproject both frames to a 53 degree vertical lens before measuring. The
remaining change includes wind, shading, filtering and any level exchange.
"""
import argparse
import csv
from math import radians, tan
from pathlib import Path
import sys
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[3]/'art/botany/landing/waning'))
from jump import LUMA, ORIGIN, bilinear, pose, project, read_frame

def measure(folder):
    with (folder/'stations.csv').open(encoding='utf-8-sig',newline='') as f:
        rows=[r for r in csv.DictReader(f) if r['shot']=='lower-zoom']
    if len(rows)<8:
        raise ValueError('Expected film.py --under at 1920 x 1080')
    eye,basis,_=pose(rows[0])
    y,x=np.mgrid[575:715,555:739]
    q=(np.stack((x,y),axis=-1)-ORIGIN)*tan(radians(53./2.))/540.
    rays=eye+np.concatenate((q,np.ones_like(q[:,:,:1])),axis=-1)@basis
    last=None
    for i,row in enumerate(rows):
        camera=pose(row)
        if not np.allclose(eye,camera[0],rtol=0.,atol=1.e-5):
            raise ValueError('Zoom origin moved')
        if not np.allclose(basis,camera[1],rtol=0.,atol=1.e-5):
            raise ValueError('Zoom axis moved')
        rgb=bilinear(read_frame(folder,i),project(camera,rays))
        current=(rgb@LUMA).reshape(35,4,46,4).mean((1,3))
        if last is not None:
            d=np.abs(current-last)
            yield [row['frame'],row['sim_s'],row['fov_y'],round(d.mean(),5),int((d>32).sum())]
        last=current

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures',nargs='+',type=Path)
    args=parser.parse_args()
    out=csv.writer(sys.stdout,lineterminator='\n')
    out.writerow(['run','frame','sim_s','fov_y','block_mae','blocks_over_32'])
    for run,folder in enumerate(args.captures,1):
        for row in measure(folder):
            out.writerow([run,*row])
