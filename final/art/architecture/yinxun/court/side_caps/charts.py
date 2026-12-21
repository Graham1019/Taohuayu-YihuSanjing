"""Develop a single rolled overlap at metric scale, with U pointing upslope."""
import numpy as np

def chart(points):
    q=np.asarray(points,float).reshape(36,3)
    quads=np.array([(j,j+1,j+10,j+9) for j in range(27) if j%9!=8])
    # Average over the two admissible diagonals, since Blender can choose
    # either when it triangulates a slightly non-planar firing.
    tri=quads[:,[[0,1,2],[2,3,0],[1,2,3],[3,0,1]]].reshape(-1,3)
    # Discrete Cauchy-Riemann equations in each triangle's own tangent
    # frame. The old chart has negative orientation (across x upslope).
    p=q[tri]
    x,y=p[:,1]-p[:,0],p[:,2]-p[:,0]
    length=np.linalg.norm(x,axis=1)
    tx=np.sum(x*y,axis=1)/length
    ty=np.linalg.norm(y-(tx/length)[:,None]*x,axis=1)
    scale=1./np.sqrt(length*ty)
    n=len(p)
    direct=np.zeros((n,36))
    turn=np.zeros_like(direct)
    row=np.arange(n)
    a,b,c=tri.T
    direct[row,c]=length*scale
    direct[row,a]=(tx-length)*scale
    direct[row,b]=-tx*scale
    turn[row,b]=-ty*scale
    turn[row,a]=ty*scale
    op=np.block([[direct,turn],[-turn,direct]])
    u=np.zeros(72)
    u[31]=np.linalg.norm(q[31]-q[4])
    free=np.ones(72,bool)
    free[[4,31,40,67]]=False
    u[free]=np.linalg.lstsq(op[:,free],-op@u,rcond=None)[0]
    st=u.reshape(2,36).T
    a,b,c=st[tri].transpose(1,0,2)
    # Do not let pinning the middle of the fold change the metre scale.
    area=(c[:,0]-a[:,0])*(b[:,1]-a[:,1])-(c[:,1]-a[:,1])*(b[:,0]-a[:,0])
    if area.min()<=0.:raise ValueError('Overturned side lip chart')
    st*=np.sqrt(np.sum(length*ty)/np.sum(area))
    st-=st[0].copy()
    return st.reshape((4,9,2)).tolist()
