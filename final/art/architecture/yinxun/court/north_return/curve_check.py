"""Report projected chord error on the highest front lip in recorded shots."""
import argparse,json,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path[:0]=[str(Path(__file__).resolve().parent),str(Path('final/art/architecture/yinxun/court').resolve())]
import numpy as np
from verify_court import load
from verify_press import rate,cameras
from sections import OLD,FACE,group,require

def object_parts(folder):
    q,info=load(folder/'wlx','qy-f')
    result={}
    offset=0
    for item in info['objects']:
        n=item['triangles']
        result[item['name']]=q[offset:offset+n].astype(float)
        offset+=n
    return result

def rings(folder):
    parts=object_parts(folder)
    fitted=FACE in parts
    if fitted:triangles=parts[FACE]
    else:
        loose=parts[OLD+'F']
        # Only the fourteen-point raised lips. Exclude the plate beads
        # and the 15-point ribs which belong to the stripped courses.
        v=loose[:,:,:3]
        axis=.2315*np.rint(v[:,:,0].mean(1)/.2315)
        lips=(v[:,:,1].min(1)>5.31)&(abs(v[:,:,0]-axis[:,None]).max(1)<.074)
        triangles=np.concatenate([loose[lips],parts[OLD+'筒瓦当 · F']])
    for i in range(-19,20):
        stock=group(triangles,i)
        if fitted:
            n=(len(stock)-368)//12
            stamp=stock[:12*n]
            require(n in (32,36,52),'Unexpected rim')
        else:
            n=14
            stamp=stock
            require(len(stamp)==84,'Unexpected old lip')
        points=np.unique(stamp[:,:,:3].reshape(-1,3),axis=0)
        points=points[:,[1,0,2]]*[1.,-1.,1.]
        axis=np.array((1.,0.,.032))/np.hypot(1.,.032)
        if fitted:
            arc=points[np.argsort(points@axis)[-n:]]
            centre=points.mean(0)
        else:
            plane=points[np.argsort(points@axis)[-2*n:]]
            centre=plane.mean(0)
            arc=plane[np.argsort(np.linalg.norm(plane-centre,axis=1))[-n:]]
        yield centre,arc

def run(a,b,paths,scale=1.):
    turn=np.array([[0.,-1.,0.],[1.,0.,0.],[0.,0.,1.]])
    shots=[(k,e@turn,turn.T@cam,half*scale,f*scale,near) for k,e,cam,half,f,near in cameras(paths)]
    require(shots,'No camera frames')
    out={'frames':len(shots)}
    for name,root in [('before',a),('after',b)]:
        values=rate(list(rings(root)),shots)
        records={k+3:v for k,v in values.items()}
        out[name]=dict(max=max(records.values(),key=lambda v:v['px']),rows=records)
    return out
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before',type=Path)
    parser.add_argument('after',type=Path)
    parser.add_argument('cameras',type=Path,nargs='+')
    parser.add_argument('--scale',type=float,default=1.,help='Scale image dimensions with the same FOV')
    args=parser.parse_args()
    require(0.<args.scale<100.,'Bad resolution multiplier')
    print(json.dumps(run(args.before,args.after,args.cameras,args.scale),ensure_ascii=False,indent=2))
