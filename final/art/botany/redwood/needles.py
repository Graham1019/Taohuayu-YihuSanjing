"""Measure physical F0 leaf widths and chords from the shipped WLM mesh.

The topology check targets the leaf profiles used by Graft.needle().
The smaller geometry-only survey uses the endpoints of the outer short shoot
in the original tree frame. Move the endpoints after moving that shoot.
"""
import argparse
from pathlib import Path
import numpy as np
from measure import mesh, LOCATIONS

# U increases towards the tip. At each station sort by V, so the two
# margins bracket the rib on the four three-point sections of a close leaf.
# Values are the number of samples at successive stations.
SECTIONS = {8:(2,2,2,2),10:(2,2,1,2,2,1),12:(2,2,1,2,2,2,1),
            16:(2,2,2,1,2,2,2,2,1),19:(2,2,3,3,3,3,2,1)}


def islands(faces):
    """Join loops split for tangents, then collect each separate blade."""
    points=faces['p'].reshape(-1,3)
    xyz,first,index=np.unique(points,axis=0,return_index=True,return_inverse=True)
    tri=index.reshape(-1,3)
    group=np.arange(len(xyz))
    while True:
        previous=group.copy()
        np.minimum.at(group,tri,group[tri].min(axis=1)[:,None])
        group=group[group]
        if np.array_equal(group,previous):
            break
    order=np.argsort(group)
    _,sizes=np.unique(group[order],return_counts=True)
    if not np.isin(sizes,list(SECTIONS)).all():
        raise ValueError('The F0 leaf topology has changed. Check blade profiles.')
    return faces.reshape(-1)[first[order]],sizes


def blades(path):
    triangles=mesh(path)
    # Short woody axes share kind 43, but their entire V range is < .003.
    mask=(triangles['k'][:,0]==43)&(triangles['uv'][:,:,1].max(axis=1)>.03)
    vertices,sizes=islands(triangles[mask])
    stops=sizes.cumsum()
    rows=[]
    for count,layout in SECTIONS.items():
        ends=stops[sizes==count]
        if not ends.size:continue
        group=vertices[ends[:,None]-np.arange(count,0,-1)]
        uv=group['uv']
        order=np.lexsort((uv[:,:,1],uv[:,:,0]),axis=1)
        u=np.take_along_axis(uv[:,:,0],order,axis=1)
        start=np.cumsum((0,)+layout[:-1])
        if not np.all(u==np.repeat(u[:,start],layout,axis=1)):
            raise ValueError(f'Unexpected {count}-point leaf cross-sections')
        xyz=np.take_along_axis(group['p'].astype(float),order[:,:,None],axis=1)
        base=xyz[:,:2].mean(axis=1)
        apex=xyz[:,-(2 if count==8 else 1):].mean(axis=1)
        # Compare the outermost ends of each full section. Omit the
        # narrow neck, the single vein and the blunt tip.
        other=start+np.array(layout)-1
        valid=(other>start)&(start>0)&(other<count-1)
        width=np.linalg.norm(xyz[:,start[valid]]-xyz[:,other[valid]],axis=2).max(axis=1)
        chord=np.linalg.norm(apex-base,axis=1)
        rows.append(np.column_stack((base,chord,width,group['part'][:,0])))
    return np.concatenate(rows)


def survey(root):
    leaf=blades(root/'studio'/'botany'/'qy-dawn-tips-0.wlm')
    _,_,scale,_,phase=LOCATIONS['qy-dawn']
    mm=scale*1000.
    autumn=(leaf[:,5]+.779*phase)%1.<.868
    # First and last sockets of the exposed opposite shoot, in E,U,S metres.
    a=np.array([-.236083,2.644638,-2.265021])
    b=np.array([-.273078,2.650251,-2.290808])
    axis=(b-a)/np.linalg.norm(b-a)
    offset=(leaf[:,:3]-a)*mm
    along=offset@axis
    distance=np.linalg.norm(offset-along[:,None]*axis,axis=1)
    sample=(along>-.5)&(along<np.linalg.norm(b-a)*mm+.5)&(distance<4.)
    for name,selected in [('all',np.ones(len(leaf),bool)),('autumn',autumn),('outer',sample)]:
        n=int(selected.sum())
        if n==0:
            raise ValueError('Empty sample. Recheck the branch survey endpoints.')
        print(name,n,'leaves')
        for attribute,j,lo,hi in [('chord',3,8,15),('width',4,1.2,2)]:
            values=leaf[selected,j]*mm
            quantiles=np.percentile(values,[0,5,50,95,100]).round(3)
            inside=100.*np.mean((values>=lo)&(values<=hi))
            print(f'  {attribute} mm [min, p05, median, p95, max] {quantiles}   {inside:.2f}% in [{lo}, {hi}]')
    # The paired base edges can differ by a few hundredths of a millimetre.
    x=np.sort(along[sample])
    nodes=np.split(x,np.where(np.diff(x)>.2)[0]+1)
    if max(map(len,nodes))>2:
        raise ValueError('Multiple shoots in the sampled volume')
    print('outer nodes',len(nodes),'pairs',sum(len(node)==2 for node in nodes))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root',type=Path,help='Parent of studio/botany')
    survey(parser.parse_args().root)
