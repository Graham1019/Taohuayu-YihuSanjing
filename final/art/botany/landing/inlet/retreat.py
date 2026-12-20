"""Check the registered crown and the smaller opening under its right shoulder.

Use either --stations to print the public inlet camera route, or give capture
directories containing frames/stations.csv and frames/mNNNN.ppm. Nothing in
this tool opens the application, renders a frame or reads private imagery.
"""
import argparse
import csv
from math import tan, radians
from pathlib import Path
import numpy as np
from PIL import Image


def angle(i):
    if i<=149:
        t=i/149.
        return 9.+12.6*(.34*t+.66*t*t*(3.-2.*t))
    if i<=379:
        t=(i-149)/230.
        return 21.6+21.4*(.5*t+.5*t*t*(3.-2.*t))
    return 43.+.119*(i-379)


def stations(tail):
    for i in (range(215,500) if tail else range(380)):
        print(f'm{i:04d} @ 2 0 0 0 {6.37+i/30.:.8f} -1529.1017 2.63 -803.4078 '
              f'-1641.21118 7.4 -846.68842 {angle(i):.8f} empty')


def focal(deg,h):
    return .5*h/tan(radians(.5*deg))


def measure(directory,frame,tip):
    n=frame['frame']
    w,h=int(frame['width']),int(frame['height'])
    eye=np.array([float(frame['eye_'+axis]) for axis in 'xyz'])
    axis=np.array([float(frame['dir_'+c]) for c in 'xyz'])
    if (np.linalg.norm(eye-[-1529.1017,2.63,-803.4078])>.001 or
        np.linalg.norm(axis-[-.9321603,.0396613,-.3598668])>1.e-5):
        raise ValueError('Expected the stationary inlet lens')
    fov=float(frame['fov_y'])
    if abs(fov-angle(int(n[1:])))>.0001:raise ValueError('Unexpected field of view at '+n)
    f=focal(fov,h)
    with Image.open(directory/'frames'/(n+'.ppm')) as im:
        if im.size!=(w,h):raise ValueError('Frame size does not match CSV')
        if tip:
            # Same rays as x=1078..1110 and y=345..355 in the reference frame.
            scale=f/focal(angle(89),1080)
            a=im.transform((32,10),Image.Transform.AFFINE,
                           (scale,0.,w/2+118.*scale,0.,scale,h/2-195.*scale),
                           Image.Resampling.BILINEAR)
            rgb=np.asarray(a,float)
            green=rgb[:,:,1]-rgb[:,:,2]
            return float(np.mean(green>10))
        # Native pixel centres in the smaller sky opening, projected from
        # x=1017..1040, y=471..491 at the 1080p reference frame m0283.
        box=np.rint(np.array([57,-69,80,-49])*(f/focal(angle(283),1080))+
                    [w/2,h/2,w/2,h/2]).astype(int)
        r,g,b=np.asarray(im.crop(tuple(box)),float).transpose(2,0,1)
        return float(np.mean((b>136)&(b>r+32)&(b>g+5)))


def report(capture):
    with (capture/'frames'/'stations.csv').open(encoding='utf-8-sig') as f:
        frames={int(r['frame'][1:]):r for r in csv.DictReader(f)}
    print(capture.name,'first,last,statistic,minimum,mean,maximum')
    for lo,hi,tip in [(81,144,True),(260,292,False),(293,379,False),
                      (315,369,False),(370,413,False),(414,499,False)]:
        if not all(i in frames for i in range(lo,hi+1)):continue
        expected=720 if lo>=315 else 1080
        if int(frames[lo]['height'])!=expected:continue
        a=[measure(capture,frames[n],tip) for n in range(lo,hi+1)]
        key='green' if tip else 'sky'
        print(f'{lo},{hi},{key},{min(a):.5f},{np.mean(a):.5f},{max(a):.5f}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stations',choices=('zoom','tail'))
    parser.add_argument('capture',nargs='*',type=Path)
    args=parser.parse_args()
    if args.stations:stations(args.stations=='tail')
    else:
        for d in args.capture:report(d)
