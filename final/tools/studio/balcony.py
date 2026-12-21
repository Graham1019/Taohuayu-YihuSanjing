"""YH-03. Derive a *range* for a small local edit with fixed gables and lenses.
Point picking is manual. Keep the two photos separate. N1604 is a negative control.
Inputs use the renderer's matrices, not an assumed 35 mm equivalent focal length.
"""
from register import Lens,read,write,unit,points,survey,final
import struct,argparse
from pathlib import Path
import numpy as np
from cook import format_v1

a=unit(np.array([.22,0,.9755]))
b=np.array([-a[2],0,a[0]])
o=np.array([-1346.018,0.,-906.991])+a*1.8+b*5.247
def wall(x,h,d):
    return o+x*a+d*b+np.array([0,h,0])
def local(p):
    return np.array([(p-o)@a,p[1],(p-o)@b])
def asset_vertices(root,key):
    raw=(root/(key+'.wlm')).read_bytes()
    magic,step,count=struct.unpack_from('<4sII',raw)
    if magic!=b'WLM1' or step!=40:raise ValueError('Unexpected WLM')
    return np.frombuffer(raw,format_v1,count,44)
def centre(array):
    return (np.max(array,axis=0).astype(float)+np.min(array,axis=0).astype(float))*.5
def actual_vertices(root):
    v=asset_vertices(root,'awning-s')
    posts=v[v['part']==458]['p']
    caps=asset_vertices(root,'awning-m')
    hand=caps[(caps['part']==458)&(caps['p'][:,1]>6.76)]['p']
    xs=np.unique(posts[:,0])
    pieces=np.split(xs,np.flatnonzero(np.diff(xs)>1)+1)
    if len(pieces)!=3 or not len(hand):raise ValueError('Lost post or railing')
    for name,xvals in zip(('postN','postC','postS'),pieces):
        p=centre(posts[np.isin(posts[:,0],xvals)])
        p[1]=centre(hand)[1]
        yield name,wall(*p)
    house=asset_vertices(root,'gable-s')
    rake=house[(house['part']==463)&(house['p'][:,1]>16.)]['p']
    for name,r in zip(('frontGable','rearGable'),(rake[:,2]>-1,rake[:,2]<-9)):
        if not r.any():raise ValueError('Rake apex missing')
        yield name,wall(*centre(rake[r]))
    house=asset_vertices(root,'gable-m')
    pots=house[(house['part']==457)&(house['p'][:,1]>15.3)]['p']
    for name,r in zip(('highStack','lowStack'),(pots[:,0]<0,pots[:,0]>3)):
        pair=pots[r]
        mouths=np.unique(pair[pair[:,1]==np.max(pair[:,1])],axis=0)
        if len(mouths)!=64:raise ValueError('Two 16-sided recessed tops required')
        yield name,wall(*centre(mouths))
    rail=v[v['part']==451]['p']
    xs=rail[:,0]
    # Both north and south corners of the actual full-width fascia.
    for name,x in zip(('canopyLeft','canopyRight'),(min(xs),max(xs))):
        edge=rail[xs==x]
        lip=edge[edge[:,2]==max(edge[:,2])]
        yield name,wall(*lip[lip[:,1].argmax()])
def project(args):
    lens={r['frame']:Lens(r) for r in read(survey/'baseline.csv')}
    for folder in args.tables:lens.update({r['frame']:Lens(r) for r in read(folder/'stations.csv')})
    obs={}
    F=['N1601','P1604'];names=['canopyLeft','canopyRight']
    for frame,name,part,certainty,p,size,uv in points():
        if frame not in F+['N1604']:continue
        obs[(frame,name)]=[np.array(p),np.array(size),np.array(uv)]
    # Six post centres read at the level of the upper rail. These are
    # supplemental design controls. No window is used as a free anchor.
    for f,line in zip(F,[[(2169,785+1200),(2375,782+1200),(2584,778+1200)],
                         [(1156,2671),(1310,2668),(1468,2665)]]):
        for key,x,uv in zip(['postN','postC','postS'],[-3.72,0,3.72],line):
            obs[f,key]=[wall(x,6.797,1.334),obs[f,'canopyLeft'][1],np.array(uv)]
    def inverse(f,name,depth):
        cam=lens[f]
        _,size,uv=obs[f,name]
        ray=cam.ray(uv,size)
        return local(cam.eye+ray*(depth-(cam.eye-o)@b)/(b@ray))
    def errors(f,name,p):
        _,size,uv=obs[f,name]
        return (lens[f].project(p,size)-uv).round(3)
    scans=[]
    for name in names+['postN','postC','postS']:
        for d in [.0,.701,.914,1.023,1.2,1.452,1.847]:
            for i,f in enumerate(F):
                x,h,_=inverse(f,name,d)
                dx,dy=errors(F[1-i],name,wall(x,h,d))
                scans.append(dict(mark=name,photo=f,outreach=d,along=round(x,3),up=round(h,3),
                                  held_out=F[1-i],du=dx,dv=dy))
        paths=[inverse(f,name,0.) for f in F]
        q=[inverse(f,name,1.)-p for f,p in zip(F,paths)]
        d=(paths[1]-paths[0])[:2];g=(q[0]-q[1])[:2]
        naive=float(d@g/(g@g))
        print('free-depth',name,round(naive,3),'m',np.round(inverse(F[0],name,naive),3))
    write(args.output/'unconstrained.csv',scans)
    # A focal-only model cannot move the entire eave right while retaining
    # two stacks and the apex. Re-aiming the crop has the same contradiction.
    optical=[]
    for f in F:
        cam=lens[f]
        for anchors in [['frontGable','highStack','lowStack'],names,['rearGable']]:
            xy=[];target=[]
            for name in anchors:
                p,size,uv=obs[f,name];xy.append(cam.project(p,size)-size*.5);target.append(uv-size*.5)
            xy=np.array(xy);target=np.array(target)
            gain=np.sum(xy*target)/np.sum(xy**2)
            offset=(target-xy).mean(axis=0)
            for mark in ['frontGable','highStack','lowStack','rearGable']+names:
                p,size,uv=obs[f,mark];q=cam.project(p,size)
                score=lambda v:round(np.linalg.norm(v-uv),2)
                optical.append(dict(photo=f,fitted_to='+'.join(anchors),check=mark,
                    focal_ratio=round(gain,6),aim_x=round(offset[0],2),aim_y=round(offset[1],2),
                    nominal=score(q),focal_only=score((q-size*.5)*gain+size*.5),crop_only=score(q+offset)))
    write(args.output/'optical.csv',optical)
    if args.skip:return
    revised=dict(actual_vertices(args.assets))
    result=[dict(key=key,east=p[0],up=p[1],south=p[2]) for key,p in revised.items()]
    write(args.output/'vertices.csv',result)
    checks=[]
    for (f,name),(p,size,uv) in obs.items():
        if name not in revised:continue
        du,dv=errors(f,name,p)
        x,h,d=local(revised[name]).round(4)
        dx,dy=errors(f,name,revised[name])
        checks.append(dict(frame=f,key=name,u=uv[0],v=uv[1],along=x,up=h,outreach=d,
             old_x=du,old_y=dv,new_x=dx,new_y=dy,supplemental=int(name.startswith('post'))))
        if f in F:
            print(f,name,'X',du,'=>',dx,'Y',dv,'=>',dy)
            if name in names and (abs(dx)>abs(du) or abs(dy)>7):raise ValueError('Eave registration')
    write(args.output/'balcony.csv',checks)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('output',type=Path)
    p.add_argument('tables',type=Path,nargs='*')
    p.add_argument('--assets',type=Path,default=final/'assets'/'studio'/'lakeside')
    p.add_argument('--skip',action='store_true',help='Sensitivity and withheld photos only')
    args=p.parse_args()
    args.output.mkdir(exist_ok=True,parents=True)
    project(args)
