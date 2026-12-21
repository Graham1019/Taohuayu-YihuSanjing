"""Measure final WLM geometry directly, without fitting an image-space transform."""
import csv,math,struct,zlib,json,sys
from pathlib import Path
import numpy as np
from survey_routes import FINAL,bridges,KEYS
from verify import Slice
from sightlines import Camera,READ,YS,B0,TRIAL
sys.path.insert(0,str(FINAL/'tools/studio'))
from cook import format_v1

ROOT=FINAL/'assets/studio/bridges'


def geometry(key,suffix):
    data=(ROOT/(key+'-'+suffix+'.wlm')).read_bytes()
    magic,stride,n,i,checksum=struct.unpack_from('<4sIIII',data)
    assert magic==b'WLM1' and stride==40 and zlib.crc32(data[44:])==checksum
    v=np.frombuffer(data,dtype=format_v1,offset=44,count=n)
    tri=np.frombuffer(data,dtype='<u4',offset=44+40*n,count=i).reshape(-1,3)
    return v,tri


def mesh(key,layers='smdf'):
    return np.vstack([v['p'][t] for v,t in (geometry(key,i) for i in layers)]).astype('f8')


def projection(c,p):
    s=bridges()['yudai']
    u,v=s.unit
    x=p[...,0];y=p[...,1];z=p[...,2]
    vec=np.stack([s.center[0]+u*x-v*z,-s.center[1]-v*x-u*z,y],axis=-1)-c.eye
    eye=vec@np.array(c.m)[:3,:3]
    return np.stack([c.cx-c.fx*eye[...,0]/eye[...,2],c.cy+c.fy*eye[...,1]/eye[...,2]],axis=-1)


def hits(tri,line):
    out=[]
    for i in range(3):
        a,b=tri[:,i-1],tri[:,i]
        mask=(a[:,1]>=line)!=(b[:,1]>=line)
        x,y=a[mask],b[mask]
        out.extend(x[:,0]+(line-x[:,1])*(y[:,0]-x[:,0])/(y[:,1]-x[:,1]))
    return np.array(out)


def clip(poly,axis,d,positive):
    out=[]
    if not poly:return out
    a=poly[-1]
    for b in poly:
        if (a[axis]<d)!=(b[axis]<d):
            out.append(a+(b-a)*((d-a[axis])/(b[axis]-a[axis])))
        if (b[axis]>=d)==positive:out.append(b)
        a=b
    return out


def headroom(p,cx,radius,depth):
    # Clip all triangles intersecting the lane, including those which span
    # the complete beam with no vertex between its sides.
    area=(p[:,:,0].max(1)>=cx-radius)&(p[:,:,0].min(1)<=cx+radius)
    area&=(p[:,:,2].max(1)>=-depth)&(p[:,:,2].min(1)<=depth)
    low=math.inf
    for face in p[area]:
        if face[:,1].min()>low:continue
        f=clip(list(face),0,cx-radius,True)
        f=clip(f,0,cx+radius,False)
        f=clip(f,2,-depth,True)
        f=clip(f,2,depth,False)
        if f:low=min(low,min(q[1] for q in f))
    return low


def deckline(s,x):
    if s.key=='yudai':return np.array([s.deck(d) for d in x])
    scale=.76 if s.key=='changqiao' else 1.
    n=max(7,math.ceil(s.half/(2.3*scale)))
    nodes=np.r_[0.,np.linspace(.97*scale,s.half,n+1)]
    return np.interp(abs(x),nodes,[s.deck(k) for k in nodes])


def footpaths(out):
    levels=[]
    lanes=[]
    for key,s in bridges().items():
        if key=='jindai':continue
        p=mesh(key)
        depth=s.w+1.
        apertures=[(0.,1.42)]
        if key=='yudai':apertures+=[(-5.972,1.42),(6.072,1.42)]
        for center,beam in apertures:
            row=[key,center,2*beam,2*depth,headroom(p,center,beam,depth)]
            through=p[(p[:,:,2].max(1)>-depth)&(p[:,:,2].min(1)<depth)]
            for y in (.011,1.):
                x=hits(through[:,:,:2],y)
                a,b=x[x<center].max(),x[x>center].min()
                row.extend((a,b,b-a))
            lanes.append([row[0]]+[round(v,5) for v in row[1:]])
        # At 5 cm stations find the highest visible surface under the foot
        # envelope. Do not confuse an overhead roof with a walking plane.
        x=np.linspace(-s.half+.013,s.half-.013,math.ceil(s.half*40)+1)
        track=deckline(s,x)
        offsets=[0.,-.588,.588]
        if key=='yudai':offsets.extend([-1.643,1.643])
        for z in offsets:
            line=p[(p[:,:,2].min(1)<=z+1.e-5)&(p[:,:,2].max(1)>=z-1.e-5)]
            cut=Slice(line,1)
            delta=[]
            for a,b in zip(x,track):
                ys=cut.at(a,z)
                assert not np.any((ys>b+.224)&(ys<b+1.93)),(key,a,z,b,ys)
                near=ys[(ys>b-.209)&(ys<b+.224)]
                assert len(near),(key,a,z,b,ys)
                delta.append(near.max()-b)
            levels.append([key,z,len(x),*[round(y*1000,3) for y in
                  [min(delta),max(delta),np.percentile(np.abs(delta),95)]]])
    for title,columns,rows in (
            ('lanes','span cx_m beam_m depth_m overhead_m left011 right011 clear011 left1 right1 clear1',lanes),
            ('feet','span z_m samples low_mm high_mm p95_abs_mm',levels)):
        with (out/(title+'.csv')).open('w',encoding='utf-8') as fp:
            w=csv.writer(fp,lineterminator='\n')
            w.writerow(columns.split())
            w.writerows(rows)
        print(title,len(rows))


def yt(out):
    p=mesh('yudai')
    with (out/'yudai_mesh.csv').open('w',encoding='utf-8') as ff:
        csvout=csv.writer(ff,lineterminator='\n')
        csvout.writerow(['frame','feature','photo','B0_shape','trial','B5_WLM','delta'])
        for key in READ:
            cam=Camera(key)
            tri=projection(cam,p)
            x=hits(tri,cam.row)
            edges=[]
            for l,r in zip(cam.read[0::2],cam.read[1::2]):
                u=(l+r)/2
                edges.extend((max(x[x<u]),min(x[x>u])))
            mid=(edges[2]+edges[3])/2
            v=hits(tri[...,::-1],mid)
            widths=np.array(edges[1::2])-edges[0::2]
            top=max(v[v<cam.row])
            print(key,'clear',widths.round(2),'soffit',round(top,2),'bounds',np.round(edges,2))
            measured=edges+list(widths)+[None,top]
            for (name,r,a),(_,_,t),b in zip(cam.samples(B0),cam.samples(TRIAL),measured):
                if b is not None:csvout.writerow([key,name,r,round(a,2),round(t,2),round(b,2),round(b-r,2)])


def crown(out):
    # Native image y. The open crest and the wing tips are different features.
    reads={'N1603':(3022,2997,3156,3280),'P1595':(1747,1734,1824,1886)}
    p=mesh('yudai')
    ring=mesh('yudai','d').reshape(-1,3)
    with (out/'roof.csv').open('w',encoding='utf-8') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['frame','feature','read_y','WLM_y','delta_y'])
        for key,measured in reads.items():
            c=Camera(key)
            tri=projection(c,p)
            column=hits(tri[...,::-1],c.project(0,12.34,0)[0])
            ys=[column.min(),tri[...,1].min()]
            for y,z in [(9.983,-3.368),(7.942,-4.629)]:
                # The visible bottom of the front central roundel.
                where=((abs(ring[:,0])<.09) & (ring[:,2]<z-.09) &
                       (abs(ring[:,1]-y)<.18) & (ring[:,2]>z-.15))
                ys.append(projection(c,ring[where])[:,1].max())
            for name,r,y in zip(['crest','end key','upper eave','lower eave'],measured,ys):
                w.writerow([key,name,r,round(y,2),round(y-r,2)])


def rail(out):
    s=bridges()['changqiao']
    cut=Slice(mesh(s.key),1)
    with (out/'openrail.csv').open('w',encoding='utf-8') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['view','x_m','z_m','deck_m','lens_m','top_m','hole_m','fraction'])
        for name,x in [('gap',-6.44),('sloped',-1.83)]:
            for z in (-1.241,1.241):
                a=cut.at(x,z)
                y=deckline(s,np.array([x]))[0]
                deck=max(a[a<y+.05])
                lens=min(a[a>y+.20])
                top=max(a)
                # The arched section has a 26 mm raised kerb at this line.
                assert y-.016<deck<y+.027 and top>lens>deck+.35
                w.writerow(['changqiao-'+name,x,z,*[round(t,5) for t in
                   (deck,lens,top,lens-deck,(lens-deck)/(top-deck))]])


if __name__=='__main__':
    dest=Path(sys.argv[1]);dest.mkdir(exist_ok=True,parents=True)
    yt(dest)
    crown(dest)
    rail(dest)
    footpaths(dest)
