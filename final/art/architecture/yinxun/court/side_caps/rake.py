"""Sample the original roof-lap defects in a registered support camera sequence."""
from pathlib import Path
import sys,json,numpy as np
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART/'yinxun/court'),str(ART)]
from outline import cameras
from verify_court import read
from guard import PREFIX,names,flutes,require
PIXELS={
    'm0287':[(321,305),(286,314),(266,310),(235,306)],
    'm0296':[(685,326),(622,335),(584,341)],
    'm0305':[(1008,333)]}

def sample(objects,camera):
    label,eye,matrix,half,focus=camera
    require(tuple(half)==(960.,540.),'Expected 1920 x 1080')
    keys=(*names('西'),PREFIX+'西瓦 · F',flutes('西'))
    groups=[objects[k] for k in keys if k in objects]
    mesh=np.concatenate(groups).astype(float)
    view=(mesh[:,:,:3]-eye)@matrix
    mask=view[:,:,2].min(1)>.11
    view=view[mask]
    mesh=mesh[mask]
    screen=half+view[:,:,:2]*[focus,-focus]/view[:,:,2:]
    a=screen[:,0]
    b,c=(screen[:,j]-a for j in (1,2))
    det=b[:,0]*c[:,1]-b[:,1]*c[:,0]
    valid=abs(det)>1.e-9
    det[~valid]=1.
    out=[]
    for x,y in PIXELS[label]:
        v=[x+.5,y+.5]-a
        u=(v[:,0]*c[:,1]-v[:,1]*c[:,0])/det
        w=(b[:,0]*v[:,1]-b[:,1]*v[:,0])/det
        hit=valid&(u>=0.)&(w>=0.)&(u+w<=1.)
        require(hit.any(),'Open section in '+label)
        weights=np.stack((1.-u-w,u,w),axis=1)[hit]/view[hit,:,2]
        z=1./weights.sum(1)
        i=z.argmin()
        face=mesh[hit][i]
        view_dir=eye-(weights[i]*z[i])@face[:,:3]
        view_dir/=np.linalg.norm(view_dir)
        normal=np.cross(face[1,:3]-face[0,:3],face[2,:3]-face[0,:3])
        normal/=np.linalg.norm(normal)
        out.append(dict(pixel=[x,y],part=int(face[0,12]),depth=round(float(z[i]),5),
                        face=round(float(view_dir@normal),5)))
    return out
def run(previous,current,shots):
    old,_,_=read(previous,'quay')
    new,_,_=read(current,'quay')
    result={}
    for camera in cameras([shots]):
        label=camera[0]
        if label not in PIXELS:continue
        before=sample(old,camera)
        after=sample(new,camera)
        require(all(x['part']==-1 and x['face']<0. for x in before),'Unexpected original at '+label)
        require(all(x['part']==542 and x['face']>0. for x in after),'Exposed underside at '+label)
        result[label]=dict(before=before,after=after)
    require(set(result)==set(PIXELS),'Missing camera')
    return result
if __name__=='__main__':
    print(json.dumps(run(*(Path(v) for v in sys.argv[1:])),indent=2))
