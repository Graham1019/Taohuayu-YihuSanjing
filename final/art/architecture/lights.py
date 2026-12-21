"""Report triangle-weighted light positions and areas from the exported loops."""
from pathlib import Path
import sys, csv, json
import numpy as np
import registration as reg


def emitters(folder):
    for file in sorted((Path(folder)/'architecture').glob('q*-*.wlx')):
        with np.load(file,allow_pickle=False) as z:
            a=z['loops'].reshape(-1,3,17)
            meta=json.loads(str(z['meta']))
        if file.name.startswith('qy-'):
            level,angle=reg.STAGE,reg.FRAME_ANGLE
        elif file.name.startswith('quay-'):
            level,angle=reg.TERRACE,reg.TERRACE_ANGLE
        else: continue
        start=0
        for info in meta['objects']:
            data=a[start:start+info['triangles']]
            start+=len(data)
            data=data[data[:,0,11]==12]
            if not len(data):continue
            assert (data[:,:,12]==-1).all()
            sets=[]
            for tri in data:
                p=tri[:,:3]
                refs={tuple(v) for v in p}
                joined=[]; free=[]
                for old,rows in sets:
                    if refs&old:joined.append((old,rows))
                    else:free.append((old,rows))
                batch=[p]
                for old,rows in joined:
                    refs.update(old)
                    batch.extend(rows)
                sets=free+[(refs,batch)]
            for _,triangles in sets:
                t=np.array(triangles)
                area=.5*np.linalg.norm(np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]),axis=1)
                c=np.average(t.mean(1),weights=area,axis=0)
                size=np.ptp(t.reshape(-1,3),axis=0)
                x,y,h=reg.world(c[0],c[1],c[2]+level,angle)
                yield (file.stem,info['name'],*[round(float(v),5) for v in (*c,*size,x,h,-y,area.sum())])


if __name__=='__main__':
    with open(sys.argv[2],'w',newline='',encoding='utf-8-sig') as out:
        w=csv.writer(out,lineterminator='\n')
        w.writerow('layer object local_x local_y local_z width_m depth_m height_m world_x world_y world_z area_m2'.split())
        w.writerows(emitters(sys.argv[1]))
