"""Editable opposing sprays at the upper and lower edges of the lake crown."""
from functools import lru_cache
from math import sin,cos
from atelier import X,Y,Z,V,unit,ip,smooth
from sprig import draft

# These tips are seen from both banks or in profile under the main bough.
# Their source is the same 3D drawing as the corresponding flattened shoot.
LAKE=(165354,165513,165687,160727)
REAR=(146876,151822,193526,236744,201317,227521,227894)
RIDGE=(416979,417032,417085,264019,272722,237257)
LEE=(1948836,1912646,1912792,1923748,1947847)
ASCENT=(146422,146475,146528,146634)
# Lower branchlets, including the two short shoots seen side-on
# through the landing. Preserve the exact sockets and their seasonal age.
UNDER=(143159,143212,143265,138092,138145,138198,138251,138304,
       140739,140845,129134,129187,129240,129293,134294,134347,140618,140724,128854,128960,
       134748,134801,138760,143668,141326,146514,143615)
# These exposed distal shoots frame a gap beneath the lower limb.
# Two older tips have lost a secondary fork.
EXPOSED=(138760,143668,141326,146514,143615)
FULL=(155433,155486,155539,155592,263565,263618,263792,227667,227720,164590,164696,164802,181252)+LAKE+REAR+RIDGE+ASCENT+UNDER
MIDDLE=(155433,164590,164696,164802,263565,146876,151822,193526,416979,264019,237257)+LAKE+UNDER
OLDER=(164537,164391)
BUDS=(167237,169884,167091,169738,164590,164444,196854,199501,194207)
ELBOWS=(194154,155753,155607)

class Branch:
    def __init__(self):
        self.axes=[]

    def bearing(self,line,base,tip,value,heat,rachis):
        if not rachis:
            self.axes.append((line,base,tip,[]))
        else:
            self.axes[-1][3].append((line,value,heat))

    def leaf(self,*args):
        # Foliage is already present in the two single-shoot templates.
        pass

@lru_cache(None)
def source(slot):
    form=Branch()
    draft(form,slot)
    return form.axes

def socket(twig,sample,bud):
    """Interpolate the original bud on a reduced, curved wood mesh."""
    i=min(range(len(twig)-1),
          key=lambda j:(bud-(twig[j]+twig[j+1])*.5).length_squared)
    d=twig[i+1]-twig[i]
    u=min(1.,max(0.,(bud-twig[i]).dot(d)/d.length_squared))
    return ip(sample,(i+u)/(len(twig)-1))

def feather(tree,a,b,face,roll,part,pigment,cell,gain):
    direction=unit(b-a)
    across=unit(direction.cross(face),direction.orthogonal().normalized())
    up=across.cross(direction)
    across=across*cos(roll)+up*sin(roll)
    up=across.cross(direction)
    target=tree.leaves
    width=tree.profiles[cell]['size'][0]*gain/tree.metre
    old=None
    for p,y,t in ((a,.022,0.),(b,.974,1.)):
        row=[]
        for u in (-.483,.483):
            uv=(2.+(cell%4+.5+u)*.25,(cell//4+y)*.25)
            normal=unit(up+across*(.416*u)+direction*(.267*t-.133))
            row.append(target.v(p+across*(width*u),pigment*(.89+.167*t+.052*u),uv,part,normal))
        if old:target.face(old[0],old[1],row[1],row[0])
        old=row
    tree.panels+=1

def unfold(tree,seed,slot,root,axis,width,across,normal,shade,colour,part):
    """Carry the actual minor axes, each with its own two ranks of feathers."""
    if seed==237257:
        # Roll the uppermost surviving feathers out of their parent's plane.
        a=-.716
        across,normal=across*cos(a)+normal*sin(a),normal*cos(a)-across*sin(a)
    dx,dy=tree.profiles[slot]['size']
    s=tree.metre
    length=axis.length
    bend=.052+.042*cos(.271*seed)
    torsion=.301*sin(.731*seed)
    # The small upright axis on the low branch carries two unequal pairs.
    # Each leaves at a different pitch before the soft tips bend down.
    lower=seed in UNDER
    skyward=seed in EXPOSED
    if skyward:
        # Slender twigs sag as the remaining terminal growth dries.
        shorten,weight=((.137,.046),(.171,.061),(.074,.037),(.103,.033),(.075,.041))[EXPOSED.index(seed)]

    thinned=seed==237257 or (lower and seed not in (134294,134347))
    shoot=seed in ASCENT
    if shoot:
        lift=V(((.022,-.019,.042),(.027,-.018,.061),(-.019,.006,.029),
                (.012,.028,.031))[ASCENT.index(seed)])
    def point(p):
        u,v,z=p
        t=v/(dy*.952)
        edge=u/dx
        pos=root+axis*t+across*(width*edge)+normal*(1.13*z/s+t*edge*width*torsion)+Z*(length*(.093*t-1.04*bend*t*t))
        if shoot:pos+=lift*(4.*t*(1.-t))
        if seed==237257:pos+=V((-.033,.024,-.006))*(4.*t*(1.-t))
        if thinned:
            # Lower wood arches before the trailing tip. The two pairs at
            # either end are still rooted in their original bud.
            reach=.017+.011*sin(seed*.735)
            pos+=(Z*reach+normal*(.023*cos(seed*.97)))*4.*t*(1.-t)
        if skyward:
            pos-=(axis*shorten+Z*weight)*(t*t)
        return pos
    # A first reduction drops one side of the bearing twig but preserves
    # the position, orientation and paired rows of every near-bank socket.
    short=tree.lod==1 and not lower
    template=source(slot)
    for order,(branch,r0,r1,leaves) in enumerate(template):
        n=(4 if short else 6) if order==0 else (2 if short else 3)
        if skyward and ((seed==146514 and order==3) or (seed==141326 and order==2)):continue
        if shoot:n=8 if order==0 else 4
        origin=root if order==0 else socket(template[0][0],leader,branch[0])
        curve=[origin+(point(ip(branch,i/n))-point(branch[0])) for i in range(n+1)]
        if order==0:leader=curve
        radii=[(r1+(r0-r1)*(1.-i/n)**.81)/s for i in range(n+1)]
        if seed==237257 and order==0:
            radii=[r+.000508*(1.-.59*i/n) for i,r in enumerate(radii)]
        if seed==134748 and order==0:
            # The exposed late-autumn rachis remains continuous between
            # surviving pairs even where the terminal section tapers.
            radii=[r+.000408*smooth(.36,.857,i/n) for i,r in enumerate(radii)]
        sides=2 if order==0 and tree.lod==0 else 1
        if shoot or seed in tree.taper:
            radii=[r*(.637 if order==0 else .58) for r in radii]
            sides=4 if order==0 else 3
        tree.twig.strand(curve,radii,sides,tree.bark*V((1.125,1.034,.958)))
        for j,(line,value,heat) in enumerate(leaves):
            if thinned:
                # Shed contiguous sets of old short shoots, retaining the
                # terminal pairs and one side of a broken pair by the bud.
                t=j/max(1,len(leaves)-1)
                gap=.284+.361*(.5+.5*sin(.1337*seed+3.542*order))
                if skyward and order and .057<t<.934 and abs(t-gap)<.196:continue
                if skyward and not order and .069<t<.881 and abs(t-gap)<.159:continue
                if order and .072<t<.879 and abs(t-gap)<.156:continue
                if not order and seed!=134748 and .167<t<.766 and abs(t-gap)<.104:continue
            socket_pos=socket(branch,curve,line[0])
            # Spread along the traced side branch, roll independently of
            # its mother, and draw down the freely hanging end of each pair.
            towards=point(line[-1])-point(line[0])
            roll=.393*sin(seed*1.675+order*4.33+j*.773)+.249*cos(53.*heat)
            drop=.124+.113*cos(order*4.33+j*.321+seed*.356)
            reach=(line[-1]-line[0]).length/s
            older=seed in (164590,164696,164749,164802,263565,263618,263792,227667,227720)+RIDGE+REAR[3:]+LEE+ASCENT
            span=(1.043 if short else 1.021)*(1.056 if older else 1.)
            if thinned:
                span=1.085+.054*cos(order*2.078+seed*.039)+.039*t
                drop+=.061+.079*cos(.21*seed+order)
                roll+=.126*cos(.936*seed+2.367*order)
            if seed==134748 and order==0:
                # Retain the terminal opposite pairs and let their ends
                # fan away from the central stem on slightly changing axes.
                roll+=.29*cos(2.49*j+.67)
                if t>.725:
                    towards+=across*(reach*(.17+.061*sin(3.11*j)))
                    drop+=.125
            if skyward:
                span*=.882
                drop+=.084
            tip=socket_pos+unit(towards-Z*drop*reach)*reach*span
            up=unit(normal*.58+Z*.67+shade*.29)
            unit_colour=colour*V((1.,.963+.067*heat,.945+.104*heat))
            factor=(.755+.263*value)*(.953+.049*cos(order*2.276))
            if tree.name=='qy-dawn' and seed==164749:
                # Keep the lower hanging rank in its original shade. Restore
                # the exposed upper leaflets' older pigment before lighting.
                pitch=unit(tip-socket_pos).z
                factor*=1.+.112*smooth(-.802,-.082,pitch)
            cell=9 if (j+order)%2==0 else 11
            gain=(1.061 if short else 1.024)*(1.174 if older else 1.)
            if thinned:
                # Keep the original seasonal hue. Let more of the original
                # shoot colour survive the individual needle template.
                factor*=1.086+.085*t
                gain=1.183+.069*cos(.275*seed-1.66*order)+.067*(1.-t)
            if seed==237257:gain*=.894
            if skyward:
                gain*=.904
                factor*=.94
            feather(tree,socket_pos,tip,up,roll,part,unit_colour*factor,cell,gain)

def bezier(a,b,c,d,t):
    u=1.-t
    return a*(u*u*u)+b*(3.*u*u*t)+c*(3.*u*t*t)+d*(t*t*t)

def late_growth(tree,line,t,offset,phase,age):
    """Small groups of paired short shoots persist near a lateral bud."""
    root=ip(line,t)
    leader=unit(ip(line,t+.06)-ip(line,t-.06))
    end=root+V(offset)
    mid=root.lerp(end,.49)+leader*.018+Z*.008
    axis=[root,mid,end]
    tree.twig.strand(axis,[.00187,.00124,.00067],2,tree.bark*.917)
    shade=unit(Z+leader*.731)
    for node,k in enumerate((.236,.526,.792)):
        origin=ip(axis,k)
        f=unit(ip(axis,k+.09)-ip(axis,k-.09))
        cross=unit(f.cross(shade),X)
        for sign in (-1,1):
            if age and node==0 and sign==-1:continue
            reach=(.119-.016*node-.018*age+.011*cos(8.54*phase+sign+node))/tree.metre
            direction=unit(f*(.483+.161*node)+cross*sign+Z*(.191*sign-.291*node))
            tone=V((.624,.558,.474))*(1.+.062*sin(13.*phase+node)-.117*age)
            angle=.364*cos(phase*36.-node)+sign*.471
            cell=9 if sign==1 and node<2 else 11
            feather(tree,origin,origin+direction*reach,shade,angle,phase,tone,cell,1.037)

def fork(tree,seed,start,tip,thick):
    """The two old shoots diminish across the tip of one rising lateral."""
    high=seed==164537
    end=tip-Z*(.052 if high else .157)
    first=unit(V((.684,.402,.648)))
    b=start+first*(.186 if high else .146)
    c=end+V((-.183,-.121,.01) if high else (-.173,.054,.274))
    if high:
        b+=V((-.039,.028,.059))
    else:
        b+=V((.023,-.023,-.033))
    n=(10,7,4,3)[tree.lod]
    ts=[i/n for i in range(n+1)]
    line=[bezier(start,b,c,end,t) for t in ts]
    start_width=thick*(.654 if high else .535)
    radii=[(.00273+(start_width-.00273)*(1.-t)**.917)
           *(1.+.086*cos(9.1*t+.78)) for t in ts]
    tree.forks.strand(line,radii,(5,3,2,1)[tree.lod],tree.bark*V((1.086,1.014,.914)))
    if tree.lod<2:
        if high:
            late_growth(tree,line,.679,(.067,.057,-.089),.583,0)
        else:
            late_growth(tree,line,.497,(.019,-.067,-.063),.902,1)
    return line

def elbow(tree,seed,start,mid,tip,thick):
    """Continue the adjoining internode into one soft, weight-bearing turn."""
    if seed==194154:
        # A sister pair grows together at a node of the upper lateral.
        first=unit(V((.521,-.27,-.106)))
        b=start+first*.223+V((-.008,-.083,-.009))
        c=tip+V((-.068,.235,.057))
        base=thick*.825
    else:
        first=unit(V((-.436,.291,.05)))
        b=start+first*.144+unit(mid-start)*.138
        c=tip+(mid-tip)*.593-Z*.016
        base=thick*(.642 if seed==155753 else .579)
    n=(8,5,3)[tree.lod]
    ts=[j/n for j in range(n+1)]
    path=[bezier(start,b,c,tip,t) for t in ts]
    radii=[.0021+(base-.0021)*(1.-t)**.878 for t in ts]
    tree.forks.strand(path,radii,(5,3,1)[tree.lod],tree.bark*.961)
    if seed==194154 and tree.lod<2:
        late_growth(tree,path,.593,(-.053,-.042,-.067),.149,1)
    return path

def bud(tree,seed,start,axis,thickness):
    """Weighted young wood sweeps away from the preceding internode."""
    end=start+axis
    first=V((.41,.298,.29)) if seed in (167237,169884) else V((.642,.008,-.158))
    b=start+unit(unit(first)+unit(axis)*.603)*axis.length*.35
    c=end-axis*.256+Z*(.024 if seed in (167237,169738) else .038)
    if seed in (164590,164444):
        first=V((.183,.121,-.01)) if seed==164590 else V((.173,-.054,-.274))
        b=start+unit(unit(first)+unit(axis)*.545)*axis.length*.273
        c=end-axis*.296+Z*.015
        thickness*=.819
    if seed in (196854,199501):
        first=unit(V((.114,-.354,-.124)))
        b=start+unit(first+unit(axis)*.683)*axis.length*.331
        c=end-axis*.427+Z*(.057 if seed==196854 else .018)
        thickness*=1.249
    if seed==194207:
        b=start+unit(V((.068,-.235,-.057)))*axis.length*.389
        c=end-axis*.291+Z*.009
        thickness*=.607
    n=(5,3,2)[tree.lod]
    line=[bezier(start,b,c,end,k/n) for k in range(n+1)]
    radii=[(.00107+(thickness*.611-.00107)*(1.-i/n)) for i in range(n+1)]
    tree.twig.strand(line,radii,(3,2,1)[tree.lod],tree.bark*V((1.09,1.023,.964)))
    return line
