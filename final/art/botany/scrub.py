"""Understorey shrubs for the reachable banks and low slopes.

Only the outer branchlets use explicit leaves. The lower shaded layers reuse
small bent clusters in Geometry Nodes and can be edited on their own.
"""
from random import Random
from math import sin,cos
from atelier import V,X,Y,Z,orient,unit,gold
import arbor

LABELS={'hedge-wide':'疏展 · 曲枝','hedge-round':'密叶 · 株丛'}
KEYS=list(LABELS)
EVIDENCE='T06 edge shrubs, T05 gaps, O01 undergrowth. Interpretation of pruning and density only.'

def setup(root,materials):
    arbor.setup(root,materials)

def create(name,lod,root,materials):
    wide=name=='hedge-wide'
    seed=651173 if wide else 209797
    bush=arbor.Tree('laurel',lod)
    bush.family=bush.leaves.family=39
    wood=bush.wood
    branch=V((.264,.218,.181))
    # The oldest crossing twigs sit under the fresh spring growth.
    n=16 if wide else 18
    for j in range(n):
        r=Random(seed+17*j)
        t=j/(n-1)
        radial=orient(gold*j+r.uniform(-.372,.319))
        side=radial.cross(Z)
        span=(.548 if wide else .43)*(1.-.783*t)**.56
        depth=.19+(.341 if wide else .434)*t+r.uniform(-.051,.074)
        tip=span*radial+Z*depth+(.078 if wide else -.037)*X
        rootp=.056*radial-Z*.118
        fork=rootp.lerp(tip,.369)+side*r.uniform(-.072,.055)+Z*.052
        shoulder=fork.lerp(tip,.414)+side*r.uniform(-.064,.06)+Z*r.uniform(-.037,.051)
        if lod<2:
            curve=[rootp,fork,shoulder,tip] if lod==0 else [rootp,shoulder,tip]
            radii=[.017,.011,.007,.004] if lod==0 else [.014,.009,.004]
            wood.strand(curve,radii,[5,1][lod],branch)
        if lod<=1:
            # Cover the inner mass in short angled lobes. Leaf geometry on
            # the envelope breaks up the silhouette at walking distance.
            for i in range(6 if lod==0 else 4):
                q=Random(seed+2017*j+23*i)
                growth=unit(radial*q.uniform(.235,.71)+side*q.uniform(-.83,.82)+Z*q.uniform(.173,.792))
                arm=shoulder.lerp(tip,(.032,.32,.671,.916,.54,.709)[i])
                reach=q.uniform(.171,.265)*(.917 if lod==0 else 1.261)
                up=unit(Z+radial*q.uniform(.12,.83))
                lit=q.uniform(.61,.932)*(.861+.222*t)
                color=V((lit,.949*lit,.913*lit))
                tile=q.choice([0,1,8,9])
                bush.cluster(tile,'round',arm,growth*reach,reach*q.uniform(.736,1.42),
                             up,color,q.random(),side+Z*q.uniform(-.74,.75))
                if lod==0 and i in (0,2,3,5):
                    last=arm+growth*reach
                    wood.strand([arm,last],[.0037,.0012],3,branch*1.238)
                    bush.simple_leaves(arm,last-arm,q.uniform(.046,.097),color*1.061,seed+137*i+j)
                if lod==1 and i==3 and j%2==0:
                    bush.simple_leaves(arm,growth*reach,q.uniform(.079,.127),color,seed+137*i+j)
        elif lod==2:
            # At 13-32 m a few split stems still show through the
            # undergrowth, especially below the crown on the downhill side.
            if j%2==0:wood.strand([rootp,shoulder],[.017,.006],1,branch)
            u=r.uniform(.621,.913)
            for i in (-1,1):
                arm=shoulder+side*(.061*i)
                bush.cluster(r.choice([8,9]),'round',arm,tip-arm+Z*.174+side*(.136*i),
                             r.uniform(.314,.45),unit(Z+radial),V((u,.957*u,.864*u)),r.random())
        elif j<(8 if lod==3 else 5):
            u=r.uniform(.731,.886)
            tangent=radial+side*.184
            start=.21*tangent+Z*.028
            height=(.63 if wide else .769)+r.uniform(-.187,.114)
            bush.cluster(r.choice([8,9]),'tuft' if lod==3 else 'flat',start,
                         tangent*.264+Z*height,1.021 if lod==3 else 1.284,unit(radial+Z),
                         V((u,.951*u,.892*u)),r.random())
    bush.finish(root,f'{name}-{lod}',materials)
