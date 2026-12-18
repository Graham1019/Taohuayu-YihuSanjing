"""YH-04. A prostrate tree at the south apron of Kuahong.

The trunk stretches toward local X. Depth increases to its right in the
engine transform. The root and the first stem remain at the existing
location. Use both 1601 and 1604 before changing the overall arch opening.
"""
from random import Random
from math import sin,cos
from atelier import V,X,Y,Z,orient,unit,gold,ip,resample,smooth
from arbor import Tree,xyz,setup

LABELS={'prostrate':'横卧 · 托水长枝'}
EVIDENCE='YH-04, K1A1601 and 1604. Relative silhouette, not a measured azimuth or canopy radius. The bridge axis and original stem registration remain fixed.'
# Local cross-water, depth, height. The main timber sags below root level,
# clears the water and turns up into the furthest ragged branch. Its offset
# from the navigable axis is 9.5753 - .52333*x - .85213*depth metres.
LINE=[(-.158,.01,-.527),(.002,0,-.083),(.413,.07,.139),(1.086,.012,.064),
      (1.947,-.213,-.065),(2.741,-.147,-.129),(3.689,-.197,-.234),
      (4.781,-.386,-.294),(5.893,-.571,-.193),(6.821,-.694,-.153),
      (7.471,-.837,.005),(8.357,-1.204,.116),(9.118,-1.305,.291),
      (9.703,-1.52,.479),(10.441,-1.739,.674),(10.814,-2.138,1.109)]
WIDTH=[.349,.377,.338,.306,.274,.239,.203,.183,.171,.151,.116,.098,.078,.057,.037,.021]
# The rough side of each elbow, then its opening into the crown.
ARMS=[
 (3,.147,[(1.746,.369,.452),(2.091,.227,.739),(2.635,.627,1.621),(2.946,.357,2.688),(3.721,.171,3.677),(4.379,.743,4.773)]),
 (3,.136,[(1.937,-.326,.584),(2.711,-.914,1.289),(3.606,-1.741,2.184),(4.624,-2.427,2.718),(5.325,-2.944,3.613)]),
 (4,.163,[(2.619,-.142,.411),(3.358,.056,1.147),(3.673,.384,1.714),(4.455,.255,2.373),(4.813,.549,3.327),(5.446,.182,4.894),(6.256,.217,5.567)]),
 (5,.107,[(3.729,-.328,.601),(4.533,-.489,.948),(5.647,-1.113,1.972),(6.373,-1.026,2.621),(6.837,-1.964,3.441)]),
 (6,.092,[(4.624,.169,.373),(4.993,.612,1.245),(5.66,.918,1.678),(6.109,1.036,2.748),(6.761,.611,3.687),(7.691,.317,4.442)]),
 (8,.117,[(6.836,-.631,.369),(7.412,-.467,1.437),(7.64,-.586,2.279),(8.36,-.931,3.591),(8.421,-1.127,4.777),(8.893,-1.163,5.647)]),
 (9,.089,[(7.412,-1.403,.513),(7.663,-2.186,1.527),(8.458,-2.396,2.088),(8.922,-2.737,3.341),(9.612,-3.032,4.184)]),
 (10,.068,[(8.183,-.483,.445),(8.916,-.341,.938),(9.278,-.326,1.857),(9.816,-.674,2.808),(10.047,-1.177,4.067)]),
 (11,.076,[(8.774,-1.268,1.317),(9.173,-1.728,2.618),(9.624,-1.713,3.606),(9.378,-1.018,4.613),(10.141,-1.413,5.427)]),
 (12,.059,[(9.665,-2.013,.799),(10.265,-2.677,1.843),(10.242,-3.027,2.998),(10.987,-3.486,4.169)]),
 (13,.058,[(10.254,-1.421,.972),(10.899,-1.932,1.414),(11.33,-2.181,2.083),(11.987,-2.689,3.187),(12.449,-2.611,4.647)]),
 (15,.034,[(11.552,-2.591,1.332),(12.16,-3.117,1.836),(12.831,-3.471,2.497),(13.628,-3.538,2.973)]),
 # Two final forks break the rim above open water. The further one is
 # almost parallel to the channel. The landward one sits over the exposed
 # root, rising towards the limewashed trunk in the second view.
 (14,.044,[(11.314,-2.109,1.583),(12.762,-3.249,2.274),(13.751,-3.708,3.172),(14.1,-3.927,3.991),(14.793,-4.065,4.641),(15.413,-4.178,5.113)]),
 (4,.093,[(2.381,.349,.646),(2.554,1.241,1.613),(2.784,1.829,2.634),(3.024,2.188,3.121),(3.127,2.387,3.869),(3.921,2.435,4.961)])]

def edge(p,extra=.0):
    # Draw back young tips growing into the 8.10 m boat passage. Avoid
    # a planar cut through the canopy by turning the branches on approach.
    q=p.copy()
    cross=.52333*p.x-.85213*p.y
    end=4.73-extra+.228*sin(1.76*p.x+.664*p.z)
    bend=max(0.,cross-(end-.68))
    q.y+=(bend-bend/(1.+bend/.68))/.85213
    return q

def leaf_tip(tree,spot,arm,dye,index):
    lod=tree.lod
    rng=Random(index*651+5187)
    tipshape=('whorl','round','round','tuft','flat')[lod]
    count=(6,5,4,4,2)[lod]
    if index%8==3:count=max(1,count-2)
    for i in range(count):
        a=gold*i+index*.937
        ray=unit(orient(a)*.81+arm*.626+Z*rng.uniform(-.561,.727))
        tilt=unit(Z.cross(ray),X)
        tilt=unit(tilt+ray.cross(tilt)*rng.uniform(-1.11,.68))
        length=rng.uniform(.348,.936)*(1.,1.05,1.218,1.37,1.68)[lod]
        width=length*rng.uniform(.583,.974)
        ray=edge(spot+length*ray,.551)-spot
        if ray.length<.098:continue
        tint=V((1.146,1.102,1.327))*dye*rng.uniform(.729,1.13)
        normal=unit(ray*.457+Z*.786+arm*.28)
        tree.cluster(rng.choice((0,1,8,9,9,8)),tipshape,spot,ray,width,normal,tint,rng.random(),tilt)
        if not lod and i==0 and index%4==1:
            tree.wood.strand([spot,spot+ray*.741],[.0067,.0017],3,tree.bark)
            tree.simple_leaves(spot,ray*.84,.121,tint,index*317)

def create(name,lod,root,materials):
    tree=Tree('laurel',lod)
    tree.bark=V((.502,.421,.279))
    bark=tree.bark
    main=[xyz(*q) for q in LINE]
    tree.wood.strand(main,WIDTH,(23,15,9,7,5)[lod],bark,part=.38,grain=.785,
                     steps=(4,3,2,2,1)[lod],tip=True)
    # Exposed wood under a break in the root. Gnarled toes dive through
    # the soil independently, closing the silhouette from across the shore.
    for j in range((7,6,5,4,3)[lod]):
        ray=orient(gold*j+.571)
        rootp=main[1]+ray*.156
        tree.wood.strand([rootp,rootp+ray*.365+Z*.179,rootp+ray*.516,
                          rootp+ray*.903-Z*.213,rootp+ray*.914-Z*.691],
                         [.137,.159,.116,.057,.018],(9,6,4,3,1)[lod],bark*.866,
                         steps=2 if lod<2 else 1,part=.439,grain=.647)
    if lod<3:
        for j in (2,4,5,7,8,11):
            out=unit((main[j+1]-main[j]).cross(Z))
            ray=unit(out*((-1)**j)+Z*.817)
            x=main[j]
            size=WIDTH[j]
            tree.wood.strand([x,x+size*ray*.847,x+size*ray*1.414,x+size*ray*1.641],
                             [size*.456,size*.387,size*.273,size*.183],(9,6,4)[lod],
                             bark*1.182,grain=.973,part=.268,tip=True,scar=.71)
    for j,(k,r,pts) in enumerate(ARMS):
        limb=[main[k]]+[xyz(*p) for p in pts]
        path=resample(limb,(3,2,2,1,1)[lod])
        radii=[.012+(r-.012)*(1.-s/(len(path)-1))**.947 for s in range(len(path))]
        tree.wood.strand(path,radii,(8,6,4,3,1)[lod],bark*.769,grain=.296,part=.293)
        old=unit(limb[-1]-limb[1])
        for h in range((18,16,13,12,7)[lod]):
            seed=j*12397+h*79
            rng=Random(seed+9973)
            growth=(h*.618034+.245)%1.
            base=ip(path,.542+.442*growth if j>=12 else .193+.791*growth)
            ray=unit(orient(h*gold+j*.9)+old*.413+Z*rng.uniform(-.294,.873))
            span=rng.uniform(.611,1.841)
            end=edge(base+ray*span,.716)
            joint=base.lerp(end,.471)+Z*rng.uniform(-.139,.418)+Y*rng.uniform(-.09,.213)
            span=[base,joint,end]
            if lod<3:
                tree.wood.strand(span,[.031,.018,.0051],(5,3,1)[lod],bark*.73,
                                 steps=2 if lod==0 else 1,part=.157)
            else:
                tree.pencil(base,end,.024)
            strength=rng.uniform(.773,1.391)
            leaf_tip(tree,end,ray,strength,seed)
            # A loose net of seasonally bare secondary twigs is visible
            # through the ochre leaves in 1601. Start every branchlet at
            # its actual support, including the reduced models.
            if lod<4 and (lod<2 or h%2==0):
                detail=Random(seed+34373)
                turn=unit(ray.cross(Z),X)
                for k in range((4,3,2,1)[lod]):
                    toe=ip([joint,end] if lod<3 else [base,end],.521+.451*detail.random())
                    tilt=unit(ray*.714+turn*(1. if k%2 else -1.)+Z*detail.uniform(-.4,.911))
                    tip=edge(toe+tilt*detail.uniform(.27,.782),.683)
                    tree.pencil(toe,tip,.0147 if lod<2 else .0224)
                    if lod<2:
                        shoot=edge(tip+.241*unit(tilt+Z*.974-ray*.811),.673)
                        tree.pencil(tip,shoot,.0073)
                    if k==0 and j>3 and h%3:
                        t=V((1.372,1.112,1.412))*strength
                        tree.cluster(9,'round' if lod<3 else 'flat',tip,
                                     edge(tip+.403*tilt,.653)-tip,.317,Z,t,detail.random())
            if lod<3 or h%2==0:
                ray=unit(ray*.571+orient(h*gold+j*.9+1.521)+Z*rng.uniform(-.494,.394))
                start=joint if lod<3 else base.lerp(end,.512)
                tip=edge(start+ray*rng.uniform(.446,1.069),.67)
                if lod==0:tree.wood.strand([start,tip],[.017,.004],3,bark*.791)
                else:tree.pencil(start,tip,.016)
                leaf_tip(tree,tip,ray,strength*.86,seed+35711)
    key='prostrate-'+str(lod)
    branch=tree.wood.finish('倒木与横出枝 · L'+str(lod),root,key,materials)
    tree.leaves.finish('散叶 · L'+str(lod),root,key,materials)
    tree.tips.finish(root,key)
    branch['joint']='Local X follows the existing shoreward fork. Check branches against both Kuahong cameras.'
    return branch
