"""Jingci forecourt. The main fork grows off the existing registered trunk.

+X is east in the entrance court's local frame. From the street the long bough
crosses the right gate toward screen left, then branches over the east court.
Only the surviving root and its clearance are taken as constraints. The side
elevation, bud directions, crown depth and individual scars are interpretations.
"""
from random import Random
from math import sin,cos,pi,tau
from atelier import Sheet,V,X,Y,Z,gold,unit,orient,ip,resample,smooth
from arbor import Tree,setup,xyz
LABELS={'elder':'净慈寺门前古樟'}
EVIDENCE='O09, NP-path and NP-oblique. Tree identity is descriptive, not a botanical or age survey.'
# E, S, height. The first division is above the whitewash. The strong limb
# reaches horizontally above the lintel, then drops at its outer twig.
CROWN=[
 (3.09,.172,[(-.76,.125,3.266),(-1.183,.319,3.624),(-1.764,.45,3.983),(-2.948,.419,4.119),(-4.141,.864,4.89),(-6.122,.944,5.61)]),
 (3.36,.189,[(.521,.129,3.662),(1.162,.236,3.922),(1.892,.507,3.497),(2.958,.442,3.826),(3.463,.276,4.502),(3.984,.137,4.492)]),
 (3.861,.188,[(-.332,-.654,4.113),(-.721,-1.246,4.96),(-1.22,-2.422,5.684),(-1.671,-3.718,5.59)]),
 (4.612,.246,[(.457,.033,4.804),(.979,.072,4.865),(1.521,.023,5.014),(2.11,-.014,5.047),(3.11,-.114,4.978),(4.728,-.253,5.25),(6.43,.236,5.26),(7.843,.643,5.571),(9.271,.945,5.498)]),
 (4.723,.235,[(-.593,-.25,5.079),(-.812,-.296,5.796),(-1.517,-.62,6.683),(-2.618,-.78,7.014),(-3.76,-1.23,7.863),(-5.423,-2.441,8.442)]),
 (5.04,.226,[(.063,.838,5.583),(.129,1.352,5.612),(.731,2.412,6.779),(1.036,3.312,7.193),(1.44,4.201,7.022),(2.758,5.517,7.161)]),
 (5.336,.25,[(.071,-.283,5.962),(.231,-.906,6.988),(-.283,-1.136,7.928),(-1.735,-1.672,9.173),(-1.997,-2.527,9.338),(-3.518,-4.143,9.822)]),
 (5.714,.214,[(.571,-.769,6.049),(1.153,-1.63,6.93),(1.957,-2.493,7.269),(3.266,-3.262,7.698),(3.996,-4.614,8.523)]),
 (6.561,.159,[(.759,.471,7.173),(1.263,.987,7.542),(1.181,2.469,8.41),(2.916,3.69,8.917),(3.671,4.764,9.301)]),
 (6.987,.184,[(-.318,.429,7.586),(-1.237,.844,8.026),(-2.234,.856,9.517),(-4.015,.568,9.821),(-5.931,.912,10.337)]),
 (8.184,.163,[(1.33,-.314,8.666),(2.155,-.461,8.894),(3.554,-.591,9.324),(4.782,-1.283,9.27),(6.627,-1.474,9.717),(8.567,-1.668,10.213)]),
 (8.621,.218,[(1.88,.496,8.879),(2.311,.703,9.716),(3.585,.793,10.478),(5.111,.492,11.043),(6.236,.783,11.239)]),
 (9.448,.197,[(1.113,.583,9.921),(.212,1.658,10.759),(.336,2.23,11.659),(-.524,2.975,12.187),(-2.64,4.521,12.248)]),
 (10.265,.129,[(1.15,-.067,10.862),(.619,-1.269,11.317),(-1.227,-2.815,12.133),(-3.532,-2.868,12.699)]),
 (11.252,.126,[(2.317,1.17,11.924),(3.011,1.596,12.658),(4.217,2.163,12.527),(4.799,2.638,13.629)]),
 (11.483,.111,[(2.11,-.371,11.931),(2.773,-1.471,12.991),(3.691,-2.102,13.437),(3.781,-3.717,13.949)]),
 (11.669,.097,[(1.422,.811,12.42),(.778,.328,13.261),(-.387,.111,13.418),(-1.061,.212,14.042)])]
# Extra branches off the long left-reaching and lower right-reaching arms.
FORKS=[
 (0,4,.112,[(-4.91,1.428,4.974),(-5.191,1.521,5.731),(-5.942,2.13,5.882)]),
 (3,5,.134,[(3.834,-1.157,5.481),(4.837,-1.927,5.553),(5.165,-2.615,6.182),(6.181,-2.897,6.682),(7.826,-3.28,7.249)]),
 (3,6,.101,[(5.417,.253,4.872),(6.433,.732,4.845),(7.891,1.316,4.216),(9.143,1.682,3.838)]),
 (3,7,.083,[(6.616,.784,5.862),(7.457,1.859,6.174),(8.846,2.414,6.357)]),
 (6,3,.123,[(-.671,-2.181,8.491),(-.68,-3.17,8.977),(-.317,-4.474,9.199)]),
 (9,3,.096,[(-2.712,2.193,10.281),(-3.163,3.683,10.39),(-4.327,4.19,10.93)]),
 (10,4,.116,[(5.429,-1.753,8.87),(6.561,-2.017,8.419),(7.663,-2.033,8.662),(8.557,-2.763,8.289),(9.913,-2.614,7.748)]),
 (10,4,.087,[(5.089,-2.941,9.538),(6.233,-3.127,10.52),(7.995,-3.671,10.46)]),
 (13,2,.092,[(.654,-2.447,11.968),(.997,-3.376,12.083),(1.247,-4.56,12.473)])]


class Elder(Tree):
    def __init__(self,lod):
        super().__init__('laurel',lod)
        self.blanket=Sheet(55)
        self.bark=V((.397,.321,.246))
        self.frame=[]

    def snow(self,path,size,identity):
        if self.lod>1:return
        prev=[]
        for j,p in enumerate(path):
            a=path[max(0,j-1)];b=path[min(j+1,len(path)-1)]
            axis=unit(b-a)
            side=unit(axis.cross(Z),X)
            normal=unit(side.cross(axis))
            r=size[j]
            row=[]
            for k in range(5):
                theta=(k-2)*.625
                span=.017*(1.+.48*sin(p.x*4+.73*p.z))*cos(theta)
                ray=(normal*cos(theta)+side*sin(theta))
                q=p+r*(.99-.19*abs(theta))*ray
                row.append(self.blanket.v(q,V((.822,.846,.867)),(span,j/len(path)),identity,ray))
            if prev:
                for k in range(4):
                    self.blanket.face(prev[k],prev[k+1],row[k+1],row[k])
            prev=row

    def arm(self,path,rad,index):
        lod=self.lod
        mesh=self.wood
        line=resample(path,(4,3,2,1,1)[lod])
        profile=[.021+(rad-.021)*(1.-j/(len(line)-1))**.843 for j in range(len(line))]
        mesh.strand(line,profile,(13,9,5,3,1)[lod],self.bark*.97,
                    grain=(.943,.761,.212,0,0)[lod],tip=lod<2)
        if index<10 or index>=len(CROWN):
            self.snow(line,profile,(index*gold)%1.)
        # Keep the gate's upper and lower openings legible through the crown
        # from the walk as well as from the side. Old limbs are bare inside.
        count=5 if index==1 else 11 if index<4 else 9
        for j in range(count):
            if lod==4 and j%2:continue
            seed=27351+91329*index+1779*j
            rng=Random(seed)
            tilt=gold*j+index*1.827+rng.uniform(-.319,.393)
            if j<2:origin=path[-3]
            elif j<5:origin=path[-2]
            else:origin=path[-1]
            direction=unit(path[-1]-path[-2])
            radial=unit(V((origin.x,origin.y,0)))
            ray=unit(direction*.411+radial*.256+orient(tilt)+Z*rng.uniform(-.79,1.049))
            end=origin+ray*rng.uniform(.86,1.811)
            end.z=max(3.72,end.z)
            if index==1:end.z=max(4.473,end.z)
            if index in (3,18,19,20):
                end.x+=rng.uniform(.3,1.251)
                end.z+=rng.uniform(-.298,.126)
            # The distant lip of the opening splits into finer irregular
            # terminals in silhouette. A larger fork tips away from the wall.
            if index in (10,11,23,24):
                end.x+=1.62*abs(sin(.672*j+3.8*index))
            elbow=origin.lerp(end,.447)+Z*rng.uniform(.12,.467)+orient(tilt+1.618)*rng.uniform(-.36,.276)
            if lod<2:self.member([origin,elbow,end],.042,.011,2)
            else:self.pencil(origin,end,.033)
            front=index in (1,3,18,19,20)
            count_scale=.58 if index==1 else rng.uniform(.52,.796) if front else rng.uniform(.681,1.02)
            light=rng.uniform(1.18,1.52)
            self.clusterlet(end,ray,radial,tilt,seed,index<2,False,False,count_scale,light)
            if lod<2 and j%3==0:
                self.clusterlet(elbow,ray,radial,tilt+.217,seed+57119,False,False,True,.67,1.25)
            if lod<4 and (front or j%2==0 or index in (10,11,23,24)):
                for k in range(2 if (front or j%2==0) else 1):
                    v=unit(ray*.729+orient(tilt+(.96 if k==0 else -1.341))+
                           Z*rng.uniform(-.786,.893))
                    q=end+v*rng.uniform(.438,1.188)
                    mid=end.lerp(q,.513)+Z*.084
                    if lod<2:self.member([end,mid,q],.014,.003,3)
                    else:self.pencil(end,q,.011)
                    self.clusterlet(q,v,radial,tilt-1.31*k,seed+24957*(k+1),
                                    index<2,False,True,rng.uniform(.371,.868),1.586)

    def grow(self):
        self.trunk([(0.,0.,-.565),(0.,0.,.036),(-.072,.016,.639),(-.201,.097,1.382),
                    (-.087,.173,1.96),(.027,.06,2.378),(.217,.018,2.981),(.16,-.083,3.71),
                    (.146,.041,4.212),(.308,.157,5.114),(.229,.093,5.751),(.402,-.077,6.717),
                    (.436,-.312,7.271),(.847,-.231,7.673),(1.235,-.086,8.658),
                    (1.3,.218,9.336),(1.121,.413,9.873),(1.496,.566,10.371),
                    (1.748,.554,11.194),(1.672,.382,12.042),(1.961,.141,13.157)],
                   [.517,.547,.482,.413,.469,.442,.391,.362,.399,.373,.309,.281,.272,
                    .236,.214,.177,.156,.129,.101,.077,.036],713721)
        # Registration reserves 0.78 m for buttresses. The angle pattern is
        # intentionally asymmetric. Main contact is below the lime coat.
        for j,v in enumerate(self.bole.p):
            q=V(v)
            if 1.<q.z<7.:
                p=self.at(q.z)
                n=unit(q-p)
                offset=.029*sin(9.67*q.z+n.y*3.31)*cos(3.934*q.z+n.x*6.552)
                offset+=.025*cos(6.419*q.x+7.193*q.z)*cos(5.017*q.y-3.218*q.z)
                q+=n*offset
                self.bole.p[j]=tuple(q)
            if q.z<1.14 and q.xy.length>.664:
                factor=(.664+.066*(1.-.066/(q.xy.length-.598)))/q.xy.length
                q.x*=factor;q.y*=factor
                self.bole.p[j]=tuple(q)
        if self.lod<3:
            # Short pressure collars, separate wood seams and one sawn spur
            # facing the road, visible above the first bend.
            for k,(height,side,span,girth,tilt) in enumerate([
                (1.47,-.18,.452,.132,.44),(2.02,2.31,.497,.147,.617),
                (2.45,1.04,.459,.149,.49),(2.69,.872,.437,.139,.37),
                (3.76,2.43,.494,.134,.446),(4.349,1.617,.581,.146,.334),
                (6.129,-.61,.424,.115,.249)]):
                pivot=self.at(height)
                direction=unit(orient(side)+Z*tilt)
                bevel=[.37,.76,.921,1.]
                line=[pivot+direction*(span*u) for u in bevel]
                self.bole.strand(line,[girth*1.42,girth*1.09,girth*.783,girth*.55],
                                 13 if not self.lod else 8,self.bark*(.782+.017*k),
                                 tip=True,grain=.94,scar=.72 if k==5 else .16)
        for j,(h,r,coords) in enumerate(CROWN):
            path=[self.at(h)]+[xyz(*p) for p in coords]
            self.frame.append(path)
            self.arm(path,r,j)
        for j,(origin,k,r,coords) in enumerate(FORKS):
            self.arm([self.frame[origin][k]]+[xyz(*p) for p in coords],r,j+len(CROWN))

def create(name,lod,root,materials):
    tree=Elder(lod)
    tree.grow()
    key=f'elder-{lod}'
    master=tree.finish(root,key,materials)
    master['goal']='保留门前主根等距中心。长臂跨向东侧，次干上挑。树龄、瘤疤和背面走向为推定。'
    shell=tree.blanket.finish('落雪脊 · '+key,root,key,materials)
    if shell:
        shell.hide_set(True)
        shell.hide_render=True
