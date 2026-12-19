"""A tapered bole with a continuous radial mantle following surveyed bank heights."""
import csv
from math import tau, sin, cos, exp, pi
from pathlib import Path
from random import Random
from atelier import Sheet, smooth, orient, ip, unit, V, Z, X
from habit import HABITS, stem_at, STEMS

def slope(plot):
    with Path(__file__).with_name('footprint.csv').open() as stream:
        rows=[list(map(float,r[2:])) for r in list(csv.reader(stream))[1:] if int(r[0])==plot]
    assert len(rows)==48
    def at(angle,radius):
        u=(angle%tau)/tau*48
        j=int(u)
        a=ip(rows[j%48],radius/.85)
        b=ip(rows[(j+1)%48],radius/.85)
        return a+(b-a)*(u-j)
    return at

# Radii and fluting measured in local metres, angle measured around local Z.
# A bridge post starts 0.476 m from tree 0, between -25 and -1 degrees.
FLUTES=((.338,.113,.206),(.983,.244,.185),(1.379,.117,.126),(1.921,.242,.194),
        (2.698,.203,.165),(3.183,.173,.132),(3.572,.287,.197),(4.102,.132,.143),(4.793,.217,.171),
        (5.473,.161,.174))
RIBS=(FLUTES,
      ((.133,.184,.157),(.934,.165,.212),(1.703,.162,.156),(2.166,.102,.132),
       (3.031,.221,.171),(3.676,.172,.184),(4.424,.226,.194),(5.328,.167,.184)),
      ((.273,.193,.173),(.741,.141,.129),(1.061,.097,.121),(1.821,.217,.189),
       (2.464,.218,.127),(2.682,.169,.153),(3.272,.231,.215),(4.047,.184,.193),
       (4.719,.183,.189),(5.329,.193,.159),(5.953,.151,.173)),
      ((.123,.169,.154),(.639,.192,.176),(1.352,.144,.158),(1.867,.083,.129),
       (2.578,.101,.163),(3.035,.151,.141),(3.832,.167,.189),(4.116,.121,.131),
       (4.714,.174,.177),(5.296,.101,.176),(5.938,.087,.135)))

def spread(theta,height):
    """Broaden the mantle itself where its low roots turn into the soil."""
    value=0.
    for a,length,offset,band in ((4.793,.159,.165,.252),(5.473,.092,-.121,.263),
                                  (1.921,.113,-.151,.281),(3.572,.064,.074,.216)):
        turn=offset*(1.-smooth(-.053,.192,height))
        w=band*(1.-.233*smooth(-.084,.204,height))
        x=((theta-a-turn+pi)%tau-pi)/w
        profile=.47*(1.-smooth(.054,.25,height))+.53*(1.-smooth(-.043,.103,height))
        value+=length*profile*exp(-.5*x*x)
    return value

def path_root(theta,level,radius):
    """Separate toes follow the path margin, with soil visible in the clefts."""
    trail=max(0.,cos(theta-2.29))
    if not trail:return radius
    above=smooth(.085,.741,level)
    toe=.142+.004*cos(9.*theta+level*2.74)
    for bearing,turn,amount,half in ((1.253,.102,.092,.167),(1.812,-.119,.079,.187),
             (2.132,-.106,.034,.114),(2.448,.076,.082,.163),
             (2.927,.144,.061,.191),(3.355,-.118,.088,.142)):
        d=(theta-bearing+turn*above)/half
        toe+=amount*exp(-.5*d*d)
    limit=(1.-above)*min(.235,toe)+above*.304
    return radius/(1.+(radius*trail/limit)**8)**.125

def pavement(plot,theta,level,radius):
    """Flatten only the pavement-facing flare. Preserve gaps between toes."""
    heading=3.517 if plot==1 else 4.842
    side=cos(theta-heading)
    if side<=0.:return radius
    fade=smooth(.016,.717,level)
    # Ground-plane clearance to the path edge is 0.687 / 0.425 m.
    if plot==1:
        foot=.342
        taps=((2.74,.1,.106),(3.11,.123,.077),(3.61,.145,.083),(4.27,.173,.113))
    else:
        foot=.164
        taps=((3.64,.164,.084),(4.12,.134,.067),(4.52,.087,.083),
              (4.81,.149,.069),(5.22,.118,.086),(5.72,.178,.061),(6.12,.147,.087))
    for i,(azimuth,width,gain) in enumerate(taps):
        turn=.101*sin(i*9.72+plot)*fade
        d=((theta-azimuth+turn+pi)%tau-pi)/width
        foot+=gain*exp(-.5*d*d)
    edge=foot+(.371-foot)*fade
    if plot==2:
        # Lengthen the shallow ribs over the arched foot on the slope.
        # The path bends towards the trunk here. Keep room for soil.
        edge=foot+(.302-foot)*smooth(.254,1.192,level)
    return radius/(1.+(radius*side/edge)**9)**(1./9.)


def plant(name,lod,group,key,materials,legacy,tree=None):
    label,seed,scale,_,_=HABITS[name]
    plot=list(HABITS).index(name)
    trunk=STEMS[name]
    soil=slope(plot)
    bole=Sheet(32)
    scars=Sheet(32)
    hue=V((.395,.288,.223))
    count=(80,48,24,12,7)[lod]
    # The root skirt extends below the actual ground, including on the
    # steep flank above the lake. Additional controls are only near the toe.
    boot=[
        (.43,1.12,-.304),(.432,1.11,-.084),(.424,1.05,-.024),(.411,.97,.026),
        (.382,.768,.09),(.351,.515,.19),(.324,.399,.331),(.298,.324,.542),
        (.279,.237,.818),(.258,.151,1.122),(.244,.123,1.531),(.221,.082,2.09),
        (.201,.074,2.652),(.183,.048,3.141)]
    # A close eye can be over ten metres from the centre of this tree.
    # Keep the actual root skirt and its relief stable at those distances.
    if lod==3:boot=[boot[i] for i in (0,2,3,4,5,6,7,8,10,12)]
    if lod==4:boot=[boot[i] for i in (0,4,8,12)]
    gain=(1.,.894,1.031,.892)[plot]
    rows=[(r*gain,s,level) for r,s,level in boot]+[(r,0.,z) for x,y,z,r in trunk[5:]]
    if lod==4:rows=rows[:len(boot)]+rows[len(boot):-1:3]+[rows[-1]]
    # Share the exact same geometric vertices at the cylindrical seam.
    # UV duplicates carry the same normal after the seam weld below.
    def mantle(rows,count):
        frames=[]
        for j in range(count+1):
            theta=tau*(j%count)/count
            flute=lambda a: sum(reach*exp(-.5*(((a-turn+pi)%tau-pi)/spread)**2)
                                for turn,reach,spread in RIBS[plot])
            row=[]
            for k,(r,s,level) in enumerate(rows):
                turn=theta+.103*sin(2.7*theta+level*1.83)*smooth(-.217,1.42,level)
                stripe=flute(turn)
                vein=.019*sin(11.*turn+.63*level)+.013*cos(17.*turn+1.48*level)
                vein+=.024*sin(5.*turn+.35*level)
                radius=r*(1.+vein)+stripe*s
                if plot==0:
                    if not legacy:
                        radius+=spread(theta,level)
                    wall=1.-smooth(.247,.536,abs((theta+.223+pi)%tau-pi))
                    radius-=wall*max(0.,radius-.39)
                elif plot in (1,2) and not legacy:
                    radius=pavement(plot,theta,level,radius)
                elif plot==3:
                    # At the bend the water is 0.78 m away and a path starts
                    # 0.36 m inland. The flutes follow the two bankside tangents.
                    shore=1.-smooth(.26,.932,abs((theta-5.47+pi)%tau-pi))
                    radius=path_root(theta,level,radius)
                    radius-=shore*max(0.,radius-.421)
                foot=soil(theta,radius)
                z=level+foot*(1.-smooth(-.08,.79,level))
                centre=stem_at(z,trunk)[0]; centre.z=z
                pos=centre+orient(theta)*radius
                light=1.+1.37*vein+.256*stripe
                damp=1.-smooth(-.04,.374,z-foot)
                light*=1.-.247*damp
                pigment=hue*light
                if not legacy:
                    pigment*=V((.91+.07*stripe,.935,.951))
                # Match three full circumferential repeats around the lower
                # stem. Use physical height and a stable, non-sliding bark seam.
                u=z*scale
                v=2.88*j/count
                if not legacy:
                    v+=.061*sin(3.*theta+.48*u)+.016*sin(7.*theta+1.114*u)
                    v+=.008*sin(11.*theta-1.425*u)
                part=.221 if legacy else 2.221
                row.append(bole.v(pos,pigment,(u,v),part))
            if frames:
                prior=frames[-1]
                for k in range(len(row)-1):
                    bole.face(prior[k],row[k],row[k+1],prior[k+1])
            frames.append(row)
        return frames
    # Change the upper stem's ring count before reaching the lowest graft.
    # Both ends of the strip use the same angle, but distinct texture U/Vs.
    if lod==0:
        frames=mantle(rows,count)
        lower=frames
    else:
        cut=next(i for i,r in enumerate(rows) if r[2]>1.54)
        lower=mantle(rows[:cut],(80,80,80,40,16)[lod])
        rows=rows[cut:]
        frames=mantle(rows,count)
        a,b=len(lower)-1,len(frames)-1
        i=j=0
        while i<a or j<b:
            side=(2*i+1)*b-(2*j+1)*a
            if side==0:
                bole.face(lower[i][-1],lower[i+1][-1],frames[j+1][0],frames[j][0])
                i+=1
                j+=1
            elif side<0:
                bole.face(lower[i][-1],lower[i+1][-1],frames[j][0])
                i+=1
            else:
                bole.face(lower[i][-1],frames[j+1][0],frames[j][0])
                j+=1
    seam={}
    assembled=tree is not None and hasattr(tree,'union')
    if assembled:
        from junctions import stitch
        seam=stitch(tree,bole,frames,rows)
    if lod<=2:
        # Pruned branch collars. Give their exposed ends a secondary bevel,
        # irregular length and a copper-grey cut face rather than flat dots.
        for m,(z,angle,radius,extension) in enumerate(((1.682,1.147,.046,.051),
                (1.867,3.97,.029,.017),(2.244,-.103,.037,.038),(2.592,2.416,.049,.123),
                (2.903,5.13,.027,.057),(3.092,.327,.036,.22),(3.772,3.617,.031,.207))):
            if assembled and m==3:continue
            if plot:
                if (m+plot)%4==0:continue
                z+=.203*sin(m*2.831+plot)
                angle+=plot*1.726+.381*cos(m)
                extension*=.625+.273*cos(.812*m+plot)
                radius*=.81+.127*sin(1.613*m+plot)
            base,r=stem_at(z,trunk)
            turn=orient(angle)
            hop=unit(turn+Z*(.236+.416*sin(angle*1.71)))
            seat=base+turn*(r+.002)
            end=seat+hop*extension
            segment=[base+turn*r*.71,seat,seat.lerp(end,.727),end]
            radii=[radius*1.319,radius*1.13,radius*.912,radius*.761]
            scars.strand(segment,radii,(11,7,4)[lod],hue*.881,tip=True,scar=.383,grain=.223)
    ob=bole.finish('根颈与主干 · '+key,group,key,materials)
    if not legacy:
        from materials import cortex
        cortex(ob,materials)
    # Average split normals on both sides of the single UV seam.
    mesh=ob.data
    normals=[v.normal.copy() for v in mesh.vertices]
    for index,direction in seam.items():
        normals[index]=direction
    for strip in ([frames] if lower is frames else [frames,lower]):
        for a,b in zip(strip[0],strip[-1]):
            normals[a]=normals[b]=unit(normals[a]+normals[b])
    mesh.normals_split_custom_set_from_vertices(normals)
    mesh.update()
    if not legacy or lod==0:
        ob['root_samples']='footprint.csv. Authoring local metres.'
        ob.shape_key_add(name='岸坡')
        tip=ob.shape_key_add(name='根脊起伏')
        for j,indices in enumerate(lower):
            a=(j%(len(lower)-1))*tau/(len(lower)-1)
            for k in indices:
                p=V(bole.p[k])
                w=.065*(1.-smooth(.18,1.73,p.z))*smooth(-.22,.124,p.z)
                if plot==0:w*=smooth(.249,.42,abs((a+.21+pi)%tau-pi))
                if plot in (1,2):
                    angle=3.517 if plot==1 else 4.842
                    w*=smooth(1.194,1.612,abs((a-angle+pi)%tau-pi))
                if plot==3:
                    # Keep the editable flutes out of the paving at both
                    # extremes of the key while retaining the side buttresses.
                    edge=abs((a-2.29+pi)%tau-pi)
                    w*=smooth(1.047,1.561,edge)
                tip.data[k].co+=orient(a)*w*(.376+.66*cos(9.*a))
        tip.slider_min=-1.
        tip.value=1.
    scars.finish('修枝愈合 · '+key,group,key,materials)
