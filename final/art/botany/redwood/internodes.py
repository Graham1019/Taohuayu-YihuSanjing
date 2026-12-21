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
    if seed in LIGHT and tree.lod<2 and tree.name=='qy-dawn':
        older_wood(tree,seed,path,radius)
    elif seed in (146369,146823):
        # In the lower arm, only the wood before the fork carries both ranks.
        radius[n//2]*=1.076
        if seed==146369 and tree.lod<2:
            arching_rear(tree,path,radius)
        else:
            tree.forks.strand(path,radius,(5,3,2)[tree.lod],tree.bark*.953)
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
        if seed==146422 and tree.lod<2:
            dry_bud(tree,path)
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

# On the windward tree the exposed wood flexes between fixed scaffold
# junctions and leaf insertions. Proximal forks move with the bearing wood.
# No leaf transforms, growth decisions or colour draws change.
# Each limb's inclination offsets are measured in its own growth frame.
SHORE={
    227873:(0., .035, -.123, .186, -.094, .091),
    236884:(0.,-.046,  .143,-.141,  .132,-.171),
    246578:(0., .032, -.172, .148, -.007,-.095),
    247261:(0.,-.029,  .164,-.102,  .136,-.088),
    390071:(0., .016, -.156, .125, -.146, .103),
}
# Per-fork shoulder lift and sweep at the first opposed pair.
LATERALS={
    254501:( .32,-.47),254647:(-.29, .53),254874:( .71, .21),
    254728:(-.17,-.41),255101:( .58,-.37),254955:(-.21, .28),
    263658:( .27, .48),263885:( .71,-.28),264112:(-.21, .51),
    264339:( .54, .37),264193:(-.15,-.46),
    274033:( .51,-.52),273889:(-.12, .19),274262:( .64,-.55),
    274116:( .37, .49),274570:(-.29, .34),291372:( .46, .27),
    417072:( .49,-.27),417153:( .39, .46),417526:( .48,-.31),
    417380:(-.32, .56),417299:( .47,-.39),416845:( .76, .28),
}
HANGERS={seed+i for seed in SHORE for i in (373,376,379)}

def sweep(sheet,nodes,directions,radii,steps,sides,paint,tree=None,seed=None):
    """Interpolate the existing sockets with a shared tangent at each joint."""
    line=[nodes[0]]
    sizes=[radii[0]]
    for i,n in enumerate(steps):
        a,b=nodes[i:i+2]
        length=(b-a).length
        u=a+directions[i]*(length*.394)
        v=b-directions[i+1]*(length*.363)
        sockets={t:extra for segment,t,*extra in GROWING.get(seed,()) if segment==i}
        ticks=[j/n for j in range(1,n+1)]
        if i==0 and n>2:ticks=[t*(.538+.462*t) for t in ticks]
        ticks=[t for t in ticks if t==1. or all(abs(t-a)>.102 for a in sockets)]
        for t in sorted(set(ticks)|set(sockets)):
            p=bezier(a,u,v,b,t) if t<1. else b
            if t in sockets:
                axis=unit(bezier(a,u,v,b,t+.01)-bezier(a,u,v,b,t-.01))
                renewal(tree,p,axis,*sockets[t])
            line.append(p)
            sizes.append(radii[i]*(1.-t)+radii[i+1]*t)
    sheet.strand(line,sizes,sides,paint)

def bearer(tree,seed,nodes,width):
    # Retain the collar, release the crown's weight after each pair.
    tangents=[]
    for i,p in enumerate(nodes):
        v=unit(nodes[min(i+1,5)]-nodes[max(i-1,0)])
        tangent=unit(v+Z*SHORE[seed][i])
        tangents.append(tangent)
        if i:tree.bearings[tuple(p)]=tangent
    radii=[width*f for f in (1.23,.931,.675,.407,.244,.139)]
    n=(2,3,4,3,3) if tree.lod==0 else (1,2,2,2,2)
    sweep(tree.limbs,nodes,tangents,radii,n,(8,5)[tree.lod],tree.bark,tree,seed)

# Local offsets in metres for the first bearing node and the end of the
# previous season's wood. Opposite buds share one node. Avoid modifying
# the younger leader above its first occupied leaf socket.
PRESSURE={
    254501:((-.031, .018, .026),(.012,.008,-.014)),
    254647:((-.044, .023,-.083),(.011,.013, .015)),
    254874:(( .026,-.019, .024),(.018,.013,-.012)),
    254728:((-.022, .015,-.036),(.000,.018,-.007)),
    255101:(( .033, .021, .031),(.003,.006, .013)),
    254955:((-.026, .026,-.031),(.016,.004, .011)),
    263658:(( .019, .021, .039),(.004,.013,-.009)),
    263885:(( .025,-.029, .063),(.010,.003, .014)),
    264112:(( .021, .007,-.058),(.019,.008,-.012)),
    274033:(( .027, .018, .052),(.016,.005,-.007)),
    274116:((-.016, .012, .046),(.011,.012, .014)),
    274262:(( .029, .024, .017),(.010,.007,-.007)),
    274570:(( .032, .025,-.064),(.018,.009, .011)),
    417072:(( .032, .027,-.007),(.017,.014, .014)),
    417153:((-.048,-.022, .051),(.018,.008,-.011)),
    417299:((-.036, .026, .013),(.008,.011, .003)),
    417380:((-.023, .021, .057),(.011,.018, .006)),
}

def lateral(tree,seed,base,mid,end,radial,thick,extra):
    lift,twist=LATERALS[seed]
    parent=tree.bearings.get(tuple(base),radial)
    if seed in PRESSURE:
        elbow,tip=PRESSURE[seed]
        mid=mid+V(elbow)
        end=end+V(tip)
    a,b=unit(mid-base),unit(end-mid)
    lateral=unit(Z.cross(b),X)
    # Grow along the supporting axis, then turn out into the light. At the
    # end the leader bends under its own short shoots before subdividing.
    v=unit(a*.47+parent*1.39+Z*lift)
    w=unit(a+b+lateral*twist*1.31-Z*lift*.713)
    u=unit(b+radial*.493-Z*(.519+.32*lift)-lateral*twist*.48)
    if seed==254501:
        v=unit(a+radial*.126+Z*.275)
        w=unit(a+b+Z*.063)
        u=unit(b+radial*.292-Z*.212)
    elif seed==254647:
        w=unit(a+b*1.23-Z*.066)
        u=unit(b+radial*.342-Z*.269)
    z=unit(b+lateral*twist*.23-Z*lift*.27)
    nodes=[base,mid,end]
    tangent=[v,w,u]
    tip=.00227 if tree.lod==0 else .00389
    r=max(tip*1.03,thick*.464)
    start=thick*(.781 if thick<.0075 else .846)
    radii=[max(r*1.12,start),r,tip]
    steps=(4,4) if tree.lod==0 else (2,2)
    if extra:
        nodes.insert(2,mid.lerp(end,.624)+lateral*twist*.034+Z*.017)
        tangent.insert(2,z)
        radii.insert(2,r*.376+tip*.624)
        steps=(4,2,2) if tree.lod==0 else (2,1,1)
    sides=(4 if thick>.009 else 3) if tree.lod==0 else 2
    sweep(tree.forks,nodes,tangent,radii,steps,sides,tree.bark*.912,tree,seed)
    for k,(p,t) in enumerate(((end,u),(mid,w),(mid,w),(nodes[2],z))):
        tree.spurs[seed+53+k*2647]=(p,t,(tip,r,r,r*.376+tip*.624)[k],k)

def spur(tree,seed,start,tip,thick,strong):
    socket,parent,r,k=tree.spurs[seed]
    first=start.lerp(tip,.32 if strong else .692)
    axis=unit(tip-start)
    initial=unit(first-socket)
    forward=(.77,1.14,.324,.94)[k]
    lift=(.125,.443,-.117,.198)[k]
    if seed==257201:forward,lift=.85,.497
    elif seed==257347:forward,lift=.115,-.491
    elif seed==419626:forward,lift=.39,-.137
    elif seed==422273:forward,lift=1.173,.42
    elif seed==259994:forward,lift=.135,-.702
    elif seed==419853:forward,lift=.149,-.161
    elif seed==422500:forward,lift=1.35,.268
    departure=unit(initial*.811+parent*forward+Z*lift)
    transition=unit(initial+axis-Z*.172)
    nodes=[socket,first,tip]
    tangents=[departure,transition,unit(axis-Z*.267)]
    base=min(thick*.937,r*(.949 if not k else .804))
    end=.00159 if tree.lod==0 else .00268
    base=max(base,end*1.21)
    radii=[base,end+(base-end)*.314,end]
    steps=(4 if k==1 else 3,1) if tree.lod==0 else (2,1)
    if strong:
        nodes.insert(2,start.lerp(tip,.692))
        tangents.insert(2,axis)
        radii.insert(1,end+(base-end)*.651)
        steps=(3 if k else 2,2,1) if tree.lod==0 else (1,1,1)
    if seed in (257347,259994,422500):
        tangents[1]=unit(axis*1.58+initial*.36)
        if tree.lod==0:steps=(4,2)
    sweep(tree.twig,nodes,tangents,radii,steps,2,tree.bark*.868,tree,seed)

def hanger(tree,base,elbow,shoulder,tip,r):
    heading=unit(elbow-base)
    parent=tree.bearings.get(tuple(base),heading)
    tangent=[unit(heading+parent*.56+Z*.21),unit(tip-base),unit(tip-shoulder-Z*.135)]
    radii=[r*.856,r*.456,.00164 if tree.lod==0 else .00271]
    sweep(tree.twig,[base,shoulder,tip],tangent,radii,
          (4,3) if tree.lod==0 else (2,2),3 if tree.lod==0 else 2,tree.bark*.929)

# The older near-horizontal lateral keeps its distal bend and the entire
# terminal spray. Only the internodes below it and their paired side shoots
# follow the added eccentricity. Vectors are in the same E/N/Z local frame.
LIGHT={
    416926:(( .031, .018,-.036), .35, -.21),
    263512:((-.036, .015, .044), .13,  .28),
    263739:(( .022,-.044, .047), .35, -.32),
    263966:((-.024,-.009,-.033),-.34,  .52),
}

def older_wood(tree,seed,path,radii):
    displacement,bow,turn=LIGHT[seed]
    base,end=path[0],path[-1]
    mid=ip(path,.51)+V(displacement)
    outer=ip(path,.824)
    side=unit(Z.cross(end-base),X)
    a=unit(path[1]-base)
    b=unit(end-path[-2])
    directions=[unit(a+Z*bow+side*turn),unit(outer-base-Z*bow*.49),
                unit(end-mid+b*.226),b]
    thick=radii[0]
    waist=thick*.54
    taper=(waist+radii[-1]*1.48)/2.48
    nodes=[base,mid,outer,end]
    sweep(tree.forks,nodes,directions,[thick*.852,waist,taper,radii[-1]],
          (5,3,2) if not tree.lod else (3,2,1),4 if not tree.lod else 2,
          tree.bark*.93,tree,seed)
    for k in (1,2,3):
        key=seed+53+k*2647
        if key in ENDS:continue
        j=1 if k<3 else 2
        tree.spurs[key]=(nodes[j],directions[j],waist if k<3 else taper,k)

# Few persistent opposite short shoots and slender winter spurs. One socket
# is inserted into its host section in both levels, at the same parameter.
# Each entry gives section, fraction, free end, lift, phase and paired rows.
GROWING={
    237257:((2,.492,(-.093,.045,-.088),.019,.084,2),),
    390071:((2,.556,( .064, .037, .084), .017,.067,2),),
    417153:((0,.657,( .041, .038, .133), .014,.158,3),
            (1,.466,( .066,-.026,-.056), .025,.428,0)),
    417072:((1,.361,( .038, .095,-.073), .022,.861,2),),
    416926:((1,.350,( .046,-.037,-.089), .029,.641,3),),
    263512:((0,.661,( .057,-.047, .113), .022,.542,2),),
    263739:((1,.346,( .035, .053,-.114), .024,.191,3),),
    263966:((0,.698,(-.067, .032, .048), .012,.823,0),),
    254501:((0,.606,(-.052, .068, .087), .019,.866,0),
            (1,.377,( .094, .046, .038), .028,.681,3)),
    254647:((1,.559,( .071,-.013,-.116), .028,.495,3),),
    257201:((0,.561,( .026,-.014, .078), .017,.917,2),),
    259994:((0,.698,( .068, .018,-.049), .009,.105,0),),
}

def renewal(tree,base,parent,reach,lift,phase,count):
    """First-year wood with a curved bare base and a free bud beyond the pair."""
    delta=V(reach)
    d=unit(delta)
    n=4 if count else 3
    start=base+unit(parent*.96+d*.718+Z*.193)*(.336*delta.length)
    end=base+delta
    shoulder=end-delta*.27+Z*lift
    axis=[bezier(base,start,shoulder,end,j/n) for j in range(n+1)]
    gauge=.00221 if count else .00194
    r=[gauge*(1.-.721*(j/n)**.86) for j in range(n+1)]
    tree.twig.strand(axis,r,2,tree.bark*V((1.04,.957,.924)))
    if not count:
        p=axis[2]
        tip=p+unit(d*.24+unit(d.cross(Z),X)*.62+Z*.397)*.055
        tree.twig.strand([p,p.lerp(tip,.536)+Z*.009,tip],
                         [.00113,.00084,.00046],2,tree.bark*.911)
        return
    split={.158:(-.046,-.032,.054),.681:(.031,.016,.078),.495:(.059,.034,-.034)}
    if phase in split:
        late_growth(tree,axis,.49,split[phase],phase,1)
    shade=unit(Z*.941+parent*.314+Y*.286)
    for j in range(count):
        a=axis[4-count+j]
        axis_at=unit(axis[5-count+j]-axis[3-count+j])
        across=unit(axis_at.cross(shade),X)
        for sign in (-1,1):
            if count>1 and j==0 and sign<0:continue
            uplift=.291*cos(phase*11.+j)-.12-.26*j
            direct=unit(axis_at*(.564+.382*j)+across*sign+Z*(uplift+sign*.273))
            length=(.127-.017*j+.013*sin(11.17*phase+sign))/tree.metre
            pitch=.388*cos(19.*phase-j)+sign*.571
            colour=V((.734,.663,.586))*(.956+.116*sin(phase*22.+j+sign*.537))
            cell=9 if sign==1 and j<2 else 11
            feather(tree,a,a+direct*length,shade,pitch,phase,colour,cell,1.047)

def pendent_leader(tree,base,elbow,shoulder,tip,r):
    """A flexible lakeward shoot has passed its first pair. Its weight is
    carried by one descending arc, with a lighter opposing twig below it."""
    upper=unit(elbow-base)
    parent=tree.bearings.get(tuple(base),upper)
    knee=shoulder.lerp(tip,.48)+V((.063,.053,.013))
    pendant=unit(tip-shoulder)
    nodes=[base,shoulder,knee,tip]
    tangents=[unit(upper+parent*.56+Z*.21),unit(knee-base),
              unit(pendant+V((-.148,.081,.0))),unit(V((.113,-.026,-1.)))]
    radii=[r*.856,r*.504,r*.386,.00172 if tree.lod==0 else .00239]
    sweep(tree.twig,nodes,tangents,radii,(4,4,5) if not tree.lod else (2,3,3),
          3 if not tree.lod else 2,tree.bark*.929,tree,237257)
    # Shielded tip with a surviving outward pair opposite a smaller dry twig.
    renewal(tree,knee,tangents[2],(.127,.043,-.079),.038,.593,3)
    renewal(tree,knee,tangents[2],(-.026,-.045,-.053),.01,.646,0)

# Upper limbs visible at the water's edge. Only free, unoccupied internodes
# bend here. The end and every occupied daughter node retain their positions.
APICAL={
    # Free shoulder and next internode offsets, then a spur's socket,
    # lateral reach in local metres, phase, number of opposing rows.
    328360:(( .034,-.023, .044),( .043,-.024, .016),3,(-.114, .068, .065),.624,3),
    336688:((-.021, .055, .038),(-.022, .027, .035),2,( .051,-.073,-.094),.127,0),
    345016:(( .053, .018,-.032),(0,0,0),2,( .093,-.042, .148),.793,3),
    354027:((-.025, .014, .032),(0,0,0),0,None,0,0),
    354710:(( .039,-.022,-.017),( .031,-.017, .003),3,(-.116,-.021,-.053),.202,2),
    363721:(( .022, .044, .011),( .026, .031, .006),0,None,0,0),
    364404:((-.023, .015, .018),(-.039, .026, .016),2,( .034,-.045, .106),.532,2),
    426115:((-.036,-.032, .008),(0,0,0),0,None,0,0),
}
# One lateral from each end of the tapering waterside branch is exposed
# obliquely. Reopen the original axes, retaining their tips and season.
OPENED={
    'qy-dawn':{371843:.31,371924:.382,399559:-.513,371697:-.362,383501:-.334,393878:.359,453008:-.43,366389:.31,164749:-.087},
    'qy-reed':{569908:.687,570188:-.612},
}

def crown_axis(tree,seed,line,width):
    first,second,node,offset,phase,pairs=APICAL[seed]
    knots=list(line)
    knots[1]=line[1]+V(first)*.509
    knots[2]=line[2]+V(first)
    knots[3]=line[3]+V(second)
    direct=[unit(knots[min(5,j+1)]-knots[max(0,j-1)]) for j in range(6)]
    direct[0]=unit(direct[0]+Z*.194)
    direct[-1]=unit(direct[-1]-Z*.192)
    sizes=[width*k for k in (1.23,.913,.656,.435,.252,.134)]
    sweep(tree.limbs,knots,direct,sizes,(2,3,3,3,2) if tree.lod==0 else (2,2,2,2,1),
          7 if tree.lod==0 else 4,tree.bark)
    if node:
        renewal(tree,knots[node],direct[node],offset,.021,phase,pairs)
    if seed==364404:
        # The central leader is unchanged. A paired bud grows out from its
        # centreline just above the last whorl, below the exposed tip.
        root,_=tree.stem(17.478)
        renewal(tree,root,Z,(-.047,.015,.079),.012,.843,2)

def reed_fork(tree,seed,base,mid,tip,thick):
    """Two inclined lateral branches reaching through the gap between trees."""
    if seed==569749:
        shoulder=mid+V((-.019,.017,.029))
        nodes=[base,shoulder,tip]
        turns=[unit(shoulder-base+Z*.118),unit(tip-base-Z*.036),unit(tip-shoulder+Z*.134)]
        sizes=[thick*.88,thick*.515,.00315]
        steps=(5,4)
        for j in (1,2):
            tree.spurs[seed+j*2647+53]=(shoulder,turns[1],sizes[1],j)
        renewal(tree,shoulder,turns[1],(.054,-.064,.105),.029,.711,2)
    else:
        outer=mid.lerp(tip,.624)
        nodes=[base,mid,outer,tip]
        turns=[unit(mid-base),unit(tip-base-Z*.132),unit(tip-mid+Z*.134),unit(tip-mid)]
        sizes=[thick*.903,thick*.513,.00642,.00337]
        steps=(3,4,3)
        tree.spurs[seed+3*2647+53]=(outer,turns[2],sizes[2],3)
    sweep(tree.forks,nodes,turns,sizes,steps,5 if tree.lod==0 else 3,tree.bark*.912)

def reed_spray_axis(tree,seed,base,tip,curve):
    # The original two pairs have different curvatures in their folded span.
    # Retain both sockets and the terminal growth rather than shifting sprays.
    nodes=[base,base.lerp(tip,.32)+curve*.64,base.lerp(tip,.692)+curve*.616,tip]
    turns=[unit(nodes[min(3,j+1)]-nodes[max(0,j-1)]) for j in range(4)]
    turns[0]=unit(turns[0]+Z*(.43 if seed==569802 else -.32))
    sweep(tree.twig,nodes,turns,[.00326,.00254,.00201,.00131],
          (3,2,2) if not tree.lod else (2,2,1),3 if not tree.lod else 2,
          tree.bark*.868)

def old_petiole(tree,root,tip):
    """The dormant tip is visible through the autumn gap. Keep the same
    endpoints, taper the wood, and leave a small dry bud at the bend."""
    axis=tip-root
    turn=root.lerp(tip,.473)+V((.001,-.004,.009))
    nodes=[root,turn,tip]
    tangents=[unit(axis+Z*.021),unit(tip-root),unit(axis+Y*.016-Z*.045)]
    sweep(tree.twig,nodes,tangents,[.00222,.00134,.00043],
          (3,3) if not tree.lod else (2,2),3 if not tree.lod else 2,tree.bark*.914)
    end=turn+V((-.014,.006,.036))
    bud=[turn,turn.lerp(end,.46)+V((-.003,-.002,-.002)),end]
    tree.twig.strand(bud,[.00118,.00081,.00041],2,tree.bark*.896)

def arching_rear(tree,path,radii):
    # Keep the lower fork and the previous year's hanging pair. The newly
    # exposed side of the bend carries one weak lateral and a dry spur.
    link=ip(path,.817)
    joint=ip(path,.913)+V((.004,.005,.004))
    j=int((len(path)-1)*.817)
    line=path[:j+1]+[link,joint,path[-1]]
    sizes=radii[:j+1]+[ip(radii,.817),ip(radii,.913),radii[-1]]
    tree.forks.strand(line,sizes,5 if not tree.lod else 3,tree.bark*.953)
    extension(tree,link,((-.017,.001,.051),(-.082,-.02,.097),
              (-.146,-.038,.078)),.00218,.626,(-.043,.029,-.031))
    renewal(tree,joint,unit(path[-1]-link),(.065,.017,.048),.021,.784,2)


def reed_spur(tree,seed,start,tip,thick):
    # Opposite branches of last year's pair have different departure angles.
    # Preserve the original distal socket and all attached leaves in both LODs.
    base,parent,r,_=tree.spurs[seed]
    offset,amount={
        572449:(( .013,-.039, .024), .447),
        575096:(( .002, .008,-.004), .228),
        577970:((-.004, .017, .019), .358),
    }[seed]
    axis=unit(tip-start)
    node=start.lerp(tip,.692)
    knee=base.lerp(node,.446)+V(offset)
    line=[base,knee,node,tip]
    turns=[unit(unit(knee-base)+parent*amount),unit(node-base),
           unit(unit(node-knee)+axis),unit(axis-Z*.259)]
    sizes=[min(thick*.935,r*.784),.00316,.00203,.00134]
    sweep(tree.twig,line,turns,sizes,(3,3,2),3 if not tree.lod else 2,tree.bark*.868)
    if seed==575096:
        # The lighter pendant retains one side twig and its last pair.
        renewal(tree,knee,turns[1],(.024,.079,-.074),.021,.821,1)

def dry_bud(tree,path):
    # A short dormant lateral bends from the leader and narrows to a dry tip.
    root=ip(path,1./9.)
    line=[root,root+V((-.014,.003,.034)),root+V((-.041,.009,.056))]
    turns=[unit(V((-.17,-.11,.74))),unit(line[-1]-root),unit(V((-.72,.21,.279)))]
    sweep(tree.twig,line,turns,[.00167,.00112,.00042],(2,2),2,tree.bark*.886)
