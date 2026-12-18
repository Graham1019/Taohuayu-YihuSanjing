"""Check the surveyed frame without warping it. Input from stage_probe.cpp.
P1604 crop observed at 1065x475, source y in [3700,5600]. The disks are
elliptical, the rays are not surveyed 3D control. The outer two involve
edge occlusion. Keep the exposure and framing supplied by the engine.
"""
from register import Lens,read,write,unit,survey
from pathlib import Path
import argparse,numpy as np
def main(o):
    lens=Lens(next(r for r in read(o.stations) if r['frame']=='P1604'))
    origin=np.array([-1449.63,0.,-748.97])
    along=unit(np.array([12.87,0,27.65]))
    side=np.array([-along[2],0,along[0]])
    up=np.array([0,1,0.])
    raw=[4262,5683]
    def probed(xy):
        return np.array(xy)*np.array([4262/1065,4])+[0,3700]
    heads=probed([(94,134),(287,145),(456,155),(628,166),(827,178),(1028,190)])
    edge=probed([(288,307),(456,324),(628,342),(827,363),(1028,383)])
    line=np.polyfit(edge[:,0],edge[:,1],1)
    def old(j):
        def anchor(i):return origin+along*(1.788+(i+.5)*1.017)
        # Same noise and lens centre as the previous C++ mesh.
        n=j;n^=n>>16;n=(n*0x7feb352d)&0xffffffff
        n^=n>>15;n=(n*0x846ca68b)&0xffffffff
        a=.737+.033*(((n^(n>>16))&65535)/65535.-.5)
        point=anchor(j)-.562*side+.577*up+.214*(np.cos(a)*side+np.sin(a)*up)
        return point,anchor(j)+1.0665*side+.106*up
    data=[]
    for layer in range(4):
        lamps=sorted([r for r in read(o.actual) if r['run']=='west' and int(r['layer'])==layer],
                     key=lambda r:float(r['along']))
        if len(lamps)!=27:raise ValueError('West row missing')
        for i,(r,obs) in enumerate(zip(lamps[12:18],heads)):
            def pick(prefix):
                return np.array([float(r[prefix+k]) for k in ('east','up','south')])
            previous,front=old(10+i)
            def errors(world,rim):
                delta=lens.project(world,raw)-obs
                lip=lens.project(rim,raw)
                return np.round([*delta,np.linalg.norm(delta),lip[1]-np.polyval(line,lip[0])],3)
            before=errors(previous,front)
            after=errors(pick(''),pick('front_'))
            data.append(dict(image='P1604',w=raw[0],h=raw[1],key=i+1,layer=layer,model=r['variant'],
               u=round(obs[0],2),v=round(obs[1],2),observation='edge' if i in (0,5) else 'estimate',
               east=r['east'],up=r['up'],south=r['south'],seat_delta_mm=r['delta_mm'],
               old_dx=before[0],old_dy=before[1],old_radial=before[2],old_lip_dy=before[3],
               new_dx=after[0],new_dy=after[1],new_radial=after[2],new_lip_dy=after[3]))
        for m in ['radial','lip_dy']:
            metric=lambda key:np.round(np.mean([abs(r[key+'_'+m]) for r in data if r['layer']==layer]),2)
            print('LOD',layer,m,'MAE px',metric('old'),'=>',metric('new'))
    write(o.output,data)
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('actual',type=Path)
    ap.add_argument('output',type=Path)
    ap.add_argument('--stations',type=Path,default=survey/'baseline.csv')
    main(ap.parse_args())
