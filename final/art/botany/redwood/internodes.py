"""Pressure wood, branch shoulders and last year's short shoots.

The younger upward limb and the heavier, older bough on its opposite side
are independent. Their ends and separation are retained. Angles here are
in the local growth frame, with gravity along minus Z.
"""
from math import sin,cos,tau
from atelier import V,Z,X,Y,ip,unit,resample
from sprouts import bezier,late_growth,feather

LIMBS=(148140,166845)
SHELTERED=(1768822,1885965,1912998)
FORKS=(175222,175368,194300,194073,193927)
GROWTH={
    # Local shoulder and final tangent offsets relative to each end.
    146369:((.086,-.124,.085),(.042,.133,-.148),.567,.00276),
    146823:((.098,-.207,.039),(.017,.178,-.153),.918,.00253),
    263512:((.087,.059,.124),(-.154,-.013,-.068),.861,.00241),
    263739:((.212,-.083,-.062),(-.168,-.041,-.146),.749,.00281),
    416926:((.123,.087,.039),(-.164,.002,-.011),.831,.00218),
    263966:((.211,-.033,-.069),(-.133,.015,-.082),.758,.00263),
    # Low, weight-bearing laterals and a high fork on the sheltered tree.
    1796050:((.114,-.018,-.096),(-.145,.038,.019),.753,.00263),
    1795904:((.084,-.176,-.048),(-.021,.18,.031),.751,.00264),
    1796277:((.161,-.042,-.015),(-.166,.018,.064),.681,.00248),
    1912739:((.123,-.014,.064),(-.113,.012,-.109),.854,.00242),
    1912593:((.094,-.079,.057),(-.126,.077,-.055),.745,.00232),
    1912966:((.143,.051,.068),(-.174,-.086,-.107),.809,.00263),
    1912820:((.161,-.141,-.042),(-.137,.075,-.019),.732,.00252),
    1948783:((-.115,.057,.108),(.082,-.079,-.093),1.,.0032),
    1940453:((.144,-.019,.054),(-.124,.031,-.023),.76,.00286),
    1940307:((.049,-.173,.041),(-.039,.134,.064),.673,.00261),
    1939772:((.131,-.029,.063),(-.172,.058,-.088),.926,.00251),
    1939999:((.131,.028,-.034),(-.103,-.019,-.093),.688,.00258),
    1940226:((.136,.063,.063),(-.118,-.063,.126),.741,.00246),
}
ENDS={
    # The two ranks on the low arm share a node. A separate leader grows
    # from the tip with its narrowest section no larger than the bearing.
    146422:((-.042,-.133,.148),.00252,.012),
    146876:((-.017,-.178,.153),.00237,.009),
    149069:((.021,-.156,.16),.00269,.019),
    151716:((.021,-.156,.16),.00286,.027),
    193526:((.003,-.208,.199),.00237,.036),
    236532:((.232,-.102,.13),.00258,.022),
    416979:((.164,-.002,.011),.0022,.021),
    264019:((.133,-.015,.082),.00261,.029),
    263565:((.154,.013,.068),.00233,.019),
    263792:((.168,.041,.146),.00278,.024),
    271733:((.151,.011,.104),.00241,.033),
    1912792:((.113,-.012,.109),.00241,.014),
    1912646:((.126,-.077,.055),.00229,.013),
    1948836:((-.082,.079,.093),.00319,.033),
    1940506:((.124,-.031,.023),.00271,.029),
    1939825:((.172,-.058,.088),.00231,.033),
}

def backed_arc(tree,seed,origin,end,thickness):
    first,last,gain,r=GROWTH[seed]
    base=thickness*gain
    n=(8,6,3)[tree.lod]
    a=origin+V(first);b=end+V(last)
    path=[bezier(origin,a,b,end,i/n) for i in range(n+1)]
    radius=[r+(base-r)*(1.-i/n)**.822 for i in range(n+1)]
    if seed in (146369,146823):
        # In the lower arm, only the wood before the fork carries both ranks.
        radius[n//2]*=1.076
        tree.forks.strand(path,radius,(5,3,2)[tree.lod],tree.bark*.953)
        if seed==146369 and tree.lod==0:
            extension(tree,ip(path,.817),((-.017,.001,.051),(-.082,-.02,.097),
                      (-.146,-.038,.078)),.00218,.626,(-.043,.029,-.031))
    else:
        tree.span(tree.forks,path,radius,(4,2,1)[tree.lod],tree.bark*.93)
    return path

def backed_tip(tree,seed,start,axis):
    direction,base,bow=ENDS[seed]
    tangent=unit(V(direction))
    a=start+unit(tangent+unit(axis)*.552)*axis.length*.394
    end=start+axis
    b=end-axis*.279+Z*bow
    n=(5,3,2)[tree.lod]
    rising=seed==146422 and tree.lod==0
    if rising:
        a=start+V((-.027,-.059,.104))
        b=end+V((-.009,.058,-.04))
        n=9
    path=[bezier(start,a,b,end,i/n) for i in range(n+1)]
    last=.00158 if rising else .00112
    radius=[last+(base-last)*(1.-i/n)**.938 for i in range(n+1)]
    if start.z<5.5:
        tree.twig.strand(path,radius,(4,3,1)[tree.lod],tree.bark*.953)
    else:
        tree.span(tree.twig,path,radius,(3,2,1)[tree.lod],tree.bark*.937)
    return path

def shelter(tree,seed,control,width):
    """Keep the terminal nodes while distributing the bend across the fork."""
    start,a,b,c,d,end=control
    if seed==1768822:
        a+=V((.008,-.024,.019))
        b+=V((.014,.033,.024))
        c+=V((-.064,-.052,.017))
        d+=V((.024,-.039,-.023))
        weight=(1.27,.916,.711,.469,.267,.122)
    elif seed==1912998:
        a+=V((.016,.006,.049))
        b+=V((-.021,-.038,.023))
        c+=V((-.064,.041,-.074))
        d+=V((.04,-.037,.028))
        weight=(1.216,.873,.632,.487,.29,.149)
    else:
        a+=V((.013,-.028,.012))
        b+=V((-.017,.054,.045))
        c+=V((.028,-.018,-.047))
        d+=V((.012,-.036,-.017))
        weight=(1.189,.831,.631,.457,.267,.133)
    n=(4,3)[tree.lod]
    path=resample([start,a,b,c,d,end],n)
    radii=resample([width*x for x in weight],n)
    for j in (2,3,4):radii[n*j]*=1.085
    sleeve(tree,path,radii,(7,5)[tree.lod],tree.bark)
    return a,b,c,d

def pendant(tree,base,tip):
    """A long overhanging shoot with a soft elbow and a surviving short pair."""
    stop=tip+V((.031,.057,.035))
    a=base+V((.245,.183,.031))
    b=stop+V((.048,-.092,.214))
    n=(9,7)[tree.lod]
    line=[bezier(base,a,b,stop,i/n) for i in range(n+1)]
    radii=[.00214+.00376*(1.-i/n)**.82 for i in range(n+1)]
    tree.twig.strand(line,radii,(4,3)[tree.lod],tree.bark*.933)
    late_growth(tree,line,.738,(.108,.071,-.092),.552,1)
    return line

def sleeve(tree,line,widths,sides,colour):
    """Uneven, slightly flattened sections at successive growth nodes."""
    parent=tree.limbs
    tangent=unit(line[1]-line[0])
    side=unit(tangent.cross(Z),X)
    arc=0.
    for i,(p,width) in enumerate(zip(line,widths)):
        a=max(0,i-1);b=min(i+1,len(line)-1)
        tangent=unit(line[b]-line[a])
        side=unit(side-tangent*side.dot(tangent))
        up=tangent.cross(side)
        arc+=(p-line[a]).length
        slope=(widths[a]-widths[b])/(line[b]-line[a]).length
        flat=.943+.036*cos(arc*4.2)
        row=[]
        for j in range(sides+1):
            phi=tau*(j%sides)/sides
            relief=.042*cos(3.*phi+arc*1.79)+.023*sin(phi*4.-arc*2.12)
            grain=.047*sin(5.*phi+arc*.821)+.036*cos(7.*phi+arc)
            d=side*(flat*cos(phi))+up*(sin(phi)/flat)
            n=side*(cos(phi)/flat)+up*(sin(phi)*flat)
            tint=colour*(1.+grain+.057*cos(arc*12.+1.22))
            uv=(arc,tau*widths[0]*j/sides)
            row.append(parent.v(p+d*width*(1.+relief),tint,uv,widths[len(widths)//2],
                                unit(n+tangent*slope)))
            if i and j:parent.face(prior[j-1],prior[j],row[j],row[j-1])
        prior=row

def extension(tree,origin,offsets,root,phase,sprig):
    """One surviving extension has a short decurrent base and an old distal bud."""
    a,b,c=(origin+V(q) for q in offsets)
    n=(6,4,3)[tree.lod]
    line=[bezier(origin,a,b,c,j/n) for j in range(n+1)]
    radius=[.00114+(root-.00114)*(1.-j/n)**.946 for j in range(n+1)]
    tree.twig.strand(line,radius,(4,3,1)[tree.lod],tree.bark*V((1.087,1.059,1.03)))
    if tree.lod<2:late_growth(tree,line,.681,sprig,phase,0)

def last_pairs(tree,origin):
    """A small rising lateral carrying the last three pairs and one survivor."""
    a=origin+V((.019,.061,.052))
    b=origin+V((-.108,.137,.112))
    c=origin+V((-.196,.162,.081))
    n=(8,6,4)[tree.lod]
    line=[bezier(origin,a,b,c,j/n) for j in range(n+1)]
    widths=[.00087+.00511*(1.-j/n)**.91+.00428*max(0.,1.-3.6*j/n)**2 for j in range(n+1)]
    tree.twig.strand(line,widths,(5,3,1)[tree.lod],tree.bark*V((1.097,1.06,.964)))
    if tree.lod>=2:return
    # The older, lower pair has lost its shaded member. The two youngest
    # pairs follow the axis more closely, then sag toward their free ends.
    for node,(t,span) in enumerate(((.468,.092),(.659,.121),(.812,.104),(.937,.067))):
        start=ip(line,t)
        tangent=unit(ip(line,t+.058)-ip(line,t-.058))
        side=unit(tangent.cross(Z),X)
        for sign in (-1,1):
            if node==0 and sign==1:continue
            pitch=(.532,.712,.937,1.121)[node]
            down=(.677,.923,.859,.768)[node]
            axis=unit(tangent*pitch+side*sign-Z*(down+.326*sign))
            length=span*(1.+.119*cos(1.81*node+sign*1.13))/tree.metre
            pigment=V((.671,.537,.437))*(.921+.101*cos(2.*node+.73*sign))
            roll=.393*sin(2.22*node)+sign*.422
            feather(tree,start,start+axis*length,unit(Z+tangent*.366),roll,
                    .439,pigment,9 if node in (1,2) else 11,1.024)

def growth(tree,seed,line,width):
    # The upward limb rises off the bole, settles under a side branch and
    # turns upward again. The older bough descends farther before recovering.
    origin,a,b,c,d,end=line
    rising=seed==148140
    if rising:
        a+=V((.017,-.024,.048))
        b+=V((.036,-.009,-.031))
        c+=V((-.008,-.023,.013))
        knee=a.lerp(b,.5)+V((.0,-.014,.009))
        underside=b.lerp(c,.5)+V((.016,-.014,-.017))
        weights=(1.306,.896,.698,.643,.457,.419,.246,.141)
        colour=tree.bark*V((1.067,1.036,.977))
    else:
        a+=V((-.018,-.014,.014))
        b+=V((.013,.016,.022))
        c+=V((-.012,-.006,-.024))
        knee=a.lerp(b,.5)+V((-.022,.013,.061))
        underside=b.lerp(c,.5)+V((.037,-.019,-.043))
        weights=(1.239,.819,.682,.624,.458,.418,.257,.143)
        colour=tree.bark*V((.979,1.013,1.021))
    control=[origin,a,knee,b,underside,c,d,end]
    n=(3,2,1)[tree.lod]
    path=resample(control,n)
    radii=resample([width*k for k in weights],n)
    for j in (1,3,5):
        # A shallow shoulder where a secondary or an older scar emerges.
        radii[n*j]*=1.+(.068 if j==1 else .111)
    sleeve(tree,path,radii,(8,6,3)[tree.lod],colour)
    if rising:
        last_pairs(tree,b)
        if tree.lod<2:
            # Bare spur on the older side of the internode.
            twig=[a,a+V((.052,-.018,-.011)),a+V((.092,-.032,-.042)),
                  a+V((.117,-.036,-.048))]
            tree.twig.strand(twig,[.0093,.0057,.003,.00193],4,tree.bark*.893,
                             tip=True,scar=.23,grain=.22)
    else:
        extension(tree,knee,((.037,.001,-.062),(-.016,.073,-.14),(-.052,.104,-.152)),
                  .0073,.667,(.077,-.019,-.037))
    return a,b,c

def load(seed,k,thick):
    """Respect the smaller amount of wood left after each fork."""
    if seed==148140:
        return thick*(.631 if k==0 else .589)
    if seed==166845:
        return thick*(.487 if k==0 else .452 if k==1 else .544 if k==2 else .779)
    return thick

def flank(tree,seed,start,mid,tip,thick):
    # Unfold the lateral from its parent before curving under its own tips.
    if seed==194300:
        first=unit(V((.392,-.194,-.241)))
        shoulder=start+first*.112+V((.011,.074,-.057))
        bend=tip+V((-.289,.092,.019))
    elif seed in (175222,175368):
        first=unit(V((.193,.233,.235)))
        shoulder=start+first*.075+unit(mid-start)*.098
        bend=tip+(mid-tip)*.744-Z*.021
    else:
        first=unit(V((.39,-.333,.107)))
        shoulder=start+first*.114+unit(mid-start)*.151
        bend=tip+(mid-tip)*.592-Z*.019
    n=(6,4,2)[tree.lod]
    pts=[bezier(start,shoulder,bend,tip,i/n) for i in range(n+1)]
    radii=[.0021+(thick-.0021)*(1.-i/n)**.786 for i in range(n+1)]
    tree.forks.strand(pts,radii,(4,3,1)[tree.lod],tree.bark*.978)
    return pts
