"""West inlet, summer and late autumn. Real petioles, ribs, folds and tears."""
from atelier import V, X,Y,Z, Sheet, orient, unit, ip, smooth, gold
from math import cos, sin, pi, tau, exp
from random import Random

# Each disc has its own posture and margins, not a differently tinted copy.
# Centre, radii, cup, eccentric tilt, two-lobed wave, phase, gravity return.
BLADES={
  'float': (( .028,-.024,.025),.242,.224,.062,.042,.029,.84,.019),
  'wave':  (( .108,-.150,.512),.305,.289,.324,.306,.139,.31,.223),
  'twist': ((-.134,-.114,.501),.291,.274,.276,.361,.224,2.4,.229),
  'bowl':  (( .121,-.123,1.272),.314,.293,.415,.261,.121,1.4,.204),
  'lean':  ((-.168, .062,1.263),.351,.296,.317,.459,.137,3.7,.247),
  'shield':(( .162,-.115,1.282),.324,.324,.367,.357,.215,5.8,.276)
}
# Crack length, two angular shoulders in radians, and the missing angular interval.
TEARS={
  'twist':[(.64,2.72,.039),(.84,1.18,.044)],
  'lean':[(.74,5.66,.031)],
  'shield':[(.82,.87,.071),(.58,3.13,.055),(.77,3.37,.041)],
  'float':[(.87,4.83,.081)]
}
DRY={
    'parasol': ((-.025,-.031,.694),(.118,-.027,.732),(.207,-.011,.707),.157,.132,.091,1.07,.089),
    'rags':    (( .069,-.075,.613),(.135,-.137,.673),(.161,-.153,.626),.107,.073,.202,3.62,.094),
    'husk':    (( .033, .079,.693),(.009, .146,.726),(-.037,.173,.679),.071,.103,.181,5.77,.181)
}
LABELS = {'float':'浮钱','wave':'新荷 · 展叶','twist':'新荷 · 折痕','bowl':'立荷 · 盛雨',
          'lean':'立荷 · 偏心','shield':'立荷 · 风剪','parasol':'残荷 · 翻伞','rags':'残荷 · 裂边',
          'husk':'残荷 · 合拢','crook':'荷梗 · 挂丝','snap':'荷梗 · 断节','bud':'卷叶','pink':'荷花'}
KEYS=tuple(LABELS)

def stem(sheet,path,radius,lod,brown=False):
    bottom=V((.227,.203,.111) if brown else (.21,.275,.148))
    upper=V((.609,.449,.267) if brown else (.322,.456,.184))
    def color(t,p):
        return bottom.lerp(upper,smooth(-.074,.493,p.z))*(.886+.138*smooth(.29,1.,t))
    sides=(7,4,1,1,1)[lod]
    if lod>=2:
        if len(path)==4:
            path=[path[0],path[2],path[3]] if lod==2 else [path[0],path[-1]]
        elif len(path)==5:
            path=[path[0],path[2],path[3],path[4]] if lod==2 else [path[0],path[3],path[4]]
        radius*= (1.,1.,1.13,1.35,1.47)[lod]
    radii=[radius*(1.-.249*(i/(len(path)-1))**1.26) for i in range(len(path))]
    sheet.strand(path,radii,sides,color,steps=2 if lod==0 else 1,tip=lod==0)

def revolved(sheet,at,sides,bands,part,cut=None):
    """One centre UV per radial sector, plus an actual seam at the outer ring."""
    old=None
    for j in range(sides+1):
        angle=tau*j/sides
        row=[]
        for t in bands:
            p,col=at(angle,t)
            row.append(sheet.v(p,col,(t,j/sides),part))
        if old:
            a=tau*(j-.5)/sides
            p,col=at(a,0.)
            center=sheet.v(p,col,(0.,a/tau),part,Z if part<.6 else None)
            sheet.face(center,old[0],row[0])
            for k in range(1,len(bands)):
                if cut and cut(a,bands[k-1],j,k):
                    continue
                if part<.6:
                    sheet.face(old[k-1],old[k],row[k],row[k-1])
                else:
                    sheet.face(old[k-1],old[k],row[k])
                    sheet.face(old[k-1],row[k],row[k-1])
        old=row

def delta(a,b):
    return (a-b+pi)%tau-pi

def green(mesh,stalk,key,lod):
    ctr,rx,ry,cup,tilt,wave,phase,flop=BLADES[key]
    c=V(ctr)
    flat=key=='float'
    minor=flat or key in ('wave','twist')
    if not flat or lod<2:
        mid=c*.29-V((.034,.013,.014)) if not flat else V((.017,.009,-.079))
        stem(stalk,[-.14*Z,mid,c*.784+orient(phase)*.032,c-.0067*Z],.0067,lod)
    sides=(64,28,12,10,7)[lod] if minor else (80,32,18,11,7)[lod]
    bands=((.075,.241,.48,.737,.907,1.),(.208,.552,.841,1.),(.68,1.),(1.,),(1.,))[lod]
    if flat:
        bands=((.154,.447,.703,.913,1.),(.49,.82,1.),(1.,),(1.,),(1.,))[lod]
    tears=TEARS.get(key,[])
    def at(a,t):
        # Radial pleats match the branch points of the real-time material.
        ribs=cos(16*a+.19*t*sin(5*a)+.16*sin(a*3+phase))
        detail=.015*sin(8*a-.61*phase)+.009*cos(13*a+phase)+.007*ribs
        undulation=.039*sin(3*a+.41*phase)+.042*sin(5*a+phase)
        distress=max([0.]+[(1-start)*exp(-.68*(delta(a,pos)/(.056+span))**2)
                            for start,pos,span in tears])
        r=t*(1.+t*(undulation+t*detail)-distress*t**3*.76)
        # Tangential roll turns the rim back under. Keep new leaves flatter.
        lean=tilt*cos(a-phase)+wave*sin(2*a+.491*phase)*t
        sag=(.074*sin(3*a+phase)+.033*cos(7*a+phase)+detail*.67)
        twist=.102*sin(2*a+phase)*t*t-.041*cos(3*a+.383)*t
        buoy=.124 if flat else 1.
        h=rx*(r*(cup+lean)+t*t*(sag+.006*ribs)*buoy-flop*t**6*(.85+.29*cos(5*a+phase)))
        if flat:
            h=max(-.008,h)
        h-=.0048*(1.-smooth(0.,.158,t))
        q=c+V((rx*r*cos(a+twist),ry*r*sin(a+twist),h))
        value=.929+.113*cos(2*a+.41*phase)*t+.044*ribs*t+.022*sin(21*a+phase)*t*t
        hub=V((.251,.424,.234))
        margin=V((.241,.431,.163) if flat else (.168,.427,.209))
        if key in ('wave','bowl'):
            margin=V((.115,.352,.264))
        if key=='lean':
            margin=V((.166,.334,.246))
        pigment=.83+.135*sin(3.*a+phase+1.117*t)+.221*cos(2.*a-.67*phase+2.*t)
        dye=hub.lerp(margin,t**.41)*value*(1.+(pigment-.916)*t*.41)
        age=smooth(.854,1.12,t+distress*.86+.036*cos(7*a-phase))
        dye=dye.lerp(V((.447,.516,.207)),age*.49)
        if t<.075:
            dye=dye.lerp(V((.419,.538,.242)),.28*(1-t/.075))
        return q,dye
    def split(a,t,j,k):
        return any(t>=start-.027 and abs(delta(a,pos))<=width for start,pos,width in tears)
    revolved(mesh,at,sides,bands,.15 if flat else phase*.042,split)
    # At hand distance the midribs are a raised taper on the underside.
    # Their UV-radii and form 44 let the wind deform them with the lamina.
    if lod==0:
        for j in range(16):
            a=tau*j/16
            prev=None
            for t in bands[:-(2 if j%3==0 else 1)]:
                v=at(a,t)[0]
                tangent=unit(at(a+.004,t)[0]-at(a-.004,t)[0])
                outward=unit(at(a,t+.004)[0]-at(a,t-.004)[0])
                underside=unit(tangent.cross(outward),-Z)
                span=tangent*(.0026-.0018*t)
                sight=V((.203,.394,.223))
                row=[]
                for s in (-1,0,1):
                    p=v+span*s+underside*(.0017+(.0012-.00071*t)*(1-abs(s)))
                    row.append(mesh.v(p,sight*(.91+.123*abs(s)),(t,j/16+s*.0011),.23))
                if prev:
                    for k in range(2):
                        mesh.face(prev[k],prev[k+1],row[k+1],row[k])
                prev=row

def winter(mesh,stalk,key,lod):
    joint,neck,centre,rx,ry,drop,phase,lean=DRY[key]
    c=V(centre)
    # A weak joint on the old flower stem curves into the drier neck.
    # The two bends below it counterbalance the weight of the torn lamina.
    drift=orient(phase)
    path=[-.13*Z,.109*Z-.037*drift,.326*Z-.058*drift,.512*Z+.33*V((joint[0],joint[1],0.))-.041*drift,
          V(joint),V(neck),c]
    if lod>=2:
        path=[path[0],path[2],*path[-3:]] if lod==2 else [path[0],path[2],path[-2],path[-1]]
    stem(stalk,path,.00525 if key=='parasol' else .0047,lod,True)
    sides=(88,40,18,12,8)[lod]
    rings=((.064,.145,.271,.38,.535,.681,.805,.913,1.),(.165,.41,.586,.82,1.),
           (.49,.768,1.),(.71,1.),(1.,))[lod]
    broad=key=='parasol'
    curled=key=='husk'
    # The blade has gaps between the last remaining ribs. Distortion and
    # the angular order survive reduction, including the crooked central rib.
    cuts=([(.11,.658,.082),(1.26,.813,.063),(2.96,.416,.105),(4.18,.728,.06),(5.13,.744,.1)]
          if broad else [(.18,.453,.106),(1.17,.263,.172),(2.16,.491,.116),(3.62,.227,.217),
                         (4.66,.381,.156),(5.35,.412,.183)])
    if curled:
        cuts=cuts[1:5]
    def at(a,t):
        edge=max([(1.-start)*exp(-(delta(a,pos)/(width+.091))**2) for pos,start,width in cuts])
        pleat=.119*sin(5*a+phase)+.071*cos(7*a+.144)+.069*sin(13*a+.137)
        ruche=.057*cos(16*a+.74)+.063*cos(3*a+phase)
        turn=a+(.344*sin(a+phase)-.039*cos(7*a))*t**1.7
        curl=(.35+.66*abs(sin(2*a-phase))) if curled else 1.
        fissure=max([(1.-start)*exp(-(delta(a,pos)/(width*.65))**2) for pos,start,width in cuts])
        r=t*(1.+pleat*t+ruche*t-edge*t*t*.586-.463*fissure*t**4)
        x=rx*r*cos(turn)
        y=ry*r*sin(turn)*curl
        if not broad:
            x+=.044*t*t*sin(phase)
            y-=.037*t*t*cos(phase)
        sag=drop*(.31*r+.67*t*t*(1.-.72*edge))*(1.+.193*cos(3*a+phase))
        sag+=.031*t**2.5*sin(12.*a+phase+.94*t)
        h=.017*r+.033*t*sin(4*a+phase)+.021*t*cos(9*a+1.319)+.023*t*t*sin(14*a+phase)
        if broad:
            h+=.036*abs(y)/ry-.012*t*t
        if curled:
            h-=.036*abs(y)/ry
        p=c+V((x,y,lean*r*cos(a-phase)+h-sag))
        pale=V((.871,.729,.464) if broad else (.767,.582,.344))
        shade=V((.421,.312,.177) if not curled else (.351,.245,.131))
        burn=smooth(.423,1.,t+.161*sin(7*a+phase)+edge*.417)
        dye=pale.lerp(shade,burn)*(.838+.107*cos(9*a+phase)+.099*cos(4*a)+.069*sin(17*a-4.57*t))
        return p,dye
    def scar(a,t,j,k):
        return any(t>=limit-.034 and abs(delta(a,pos))<width for pos,limit,width in cuts)
    revolved(mesh,at,sides,rings,.712,scar)
    if lod<3:
        n=(11,5,2)[lod]
        for j in range(n):
            a=j*gold+phase
            p=at(a,.686)[0]
            q=at(a,1.)[0]
            r=q-.029*Z+.014*orient(a)
            stalk.strand([c,p,q,r] if lod==0 else [p,r],
                         [.0016,.0013,.0011,.00061] if lod==0 else [.0014,.0009],1,
                         V((.573,.409,.233)))

def snapped(stalk,key,lod):
    hooked=key=='crook'
    path=([-.13*Z,V((-.043,-.014,.117)),V((-.033,.001,.258)),V((.009,.037,.386)),
           V((.085,.052,.57)),V((.137,.054,.679)),V((.181,.067,.699)),V((.215,.074,.681)),
           V((.245,.082,.605)),V((.264,.089,.443))] if hooked else
          [-.13*Z,V((.022,.035,.11)),V((.019,.054,.245)),V((-.013,.026,.419)),
           V((-.073,-.034,.564)),V((-.119,-.064,.639)),V((-.211,-.119,.714))])
    if lod>=2:
        path=[path[k] for k in ((0,2,4,6,8,9) if hooked else (0,2,4,6))]
    if lod>=3:
        path=[path[k] for k in ((0,1,3,5) if hooked else (0,1,3))]
    radii=[.0046-.0023*(i/(len(path)-1))**1.67 for i in range(len(path))]
    stalk.strand(path,radii,(6,3,1,1,1)[lod],V((.588,.434,.263)),
                  steps=2 if not lod else 1,tip=lod==0)
    if lod<3:
        w=path[-1]
        for j in range((6,3,1)[lod]):
            g=orient(j*gold)
            tip=w+.0091*g+(.035+.026*cos(j*gold))*Z*(-1 if hooked else 1)
            stalk.strand([w+.0027*g,tip],[.00121,.00049],1,V((.702,.578,.326)))
    if hooked:
        end=V((-.171,.007,.387))
        stalk.strand([V((-.024,.031,-.127)),end,end+V((-.079,.017,-.123))],
                      [.0039,.0029,.0018],(4,2,1,1,1)[lod],V((.459,.323,.186)))

def rolled(mesh,stalk,lod):
    ctr=V((.032,.083,.634))
    stem(stalk,[-.13*Z,V((-.023,.04,.146)),V((-.047,.061,.495)),ctr],.008,lod)
    axis=unit(Z+.43*X-.166*Y)
    normal=unit(axis.cross(Y));binormal=axis.cross(normal)
    rows=(11,7,4,3,2)[lod];cols=(18,11,6,4,3)[lod]
    prev=None
    for j in range(rows+1):
        t=j/rows
        width=.13+.87*max(0.,sin(t*pi))**.617
        row=[]
        for i in range(cols+1):
            u=i/cols
            a=7.37*u-.471*t+.164*sin(t*pi)
            pos=ctr+axis*((t-.466)*.362)+V((.031*t*t,.012*t,0.))
            pos+=(normal*cos(a)+binormal*sin(a))*width*(.016+.044*u)
            dye=V((.251,.423,.197)).lerp(V((.548,.687,.266)),u)*(.774+.226*t)
            row.append(mesh.v(pos,dye,(u,t),.418))
            if i and j:
                mesh.face(prev[i-1],prev[i],row[i],row[i-1])
        prev=row

def bloom(mesh,stalk,lod):
    """A low summer blossom among the tall leaves. Its stem stays on the old root."""
    c=V((.181,-.04,.954))
    axis=unit(Z+.052*X-.129*Y)
    x=unit(axis.cross(Y)); y=axis.cross(x)
    stem(stalk,[-.159*Z,V((.013,.009,.201)),V((.122,-.024,.712)),c],.0076,lod)
    def radial(a):
        return x*cos(a)+y*sin(a)
    rows=(11,6,3,2,2)[lod];cols=(7,4,2,2,1)[lod]
    whorls=((8,9,8,6),(8,9,7,5),(7,6,5),(6,5),(5,))[lod]
    # Outer tepals relax over the receptacle, inner tepals overlap and curl in.
    for ring,count in enumerate(whorls):
        for j in range(count):
            rng=Random(104729+ring*73+j)
            angle=tau*j/count+ring*gold+rng.uniform(-.109,.142)
            ray=radial(angle)
            side=axis.cross(ray)
            rise=(.067,.094,.124,.139)[ring]*rng.uniform(.846,1.161)
            run=(.113,.099,.078,.037)[ring]*rng.uniform(.878,1.106)
            width=(.053,.049,.047,.036)[ring]*rng.uniform(.79,1.167)
            skew=rng.uniform(-.203,.226)
            depth=rng.uniform(.18,.34)
            warm=V((.998,.811,.502)).lerp(V((1.,.866,.805)),ring*.31)
            cold=V((.908,.298,.476)).lerp(V((.772,.118,.419)),rng.random()*.79)
            prev=None
            for i in range(rows+1):
                t=i/rows
                w=.043+.957*max(0.,sin(pi*t))**.74*(.918+.188*t)
                row=[]
                for k in range(cols+1):
                    u=2*k/cols-1
                    crest=sin(pi*t)
                    p=c+ray*(.0147+run*(t+.158*crest)+.008*ring*crest-.019*w*u*u)
                    p+=axis*(rise*(.54*t+.46*t*t)+.0018*ring+width*w*(depth*u*u+skew*u*.091))
                    p+=side*(width*(w*u+skew*t*t))
                    p-=axis*t**4*((.024 if ring==0 else .0027)+.0097*sin(3.*angle+ring*.341))
                    p+=ray*(.006*w*sin(2.7*u+angle)+.0031*crest*sin(4.74*u+angle))
                    dye=warm.lerp(cold,smooth(.072,.94,t+.114*u*u)*(.887-.061*ring))
                    value=(.771+.289*smooth(.11,.81,t))*(.942+.097*u*u)
                    row.append(mesh.v(p,dye*value,(t,.5+.5*u),.572))
                    if i and k:
                        mesh.face(prev[k-1],row[k-1],row[k],prev[k])
                prev=row
    if lod>=3:
        return
    # Flattened torus lip over the central cone, with brown seed pits.
    head=c+.016*axis
    stalk.strand([head-.011*axis,head+.009*axis,head+.019*axis,head+.023*axis],
                  [.009,.023,.026,.024],(19,13,7)[lod],V((.918,.673,.16)),tip=True)
    if not lod:
        for i in range(17):
            p=head+.0232*axis+radial(i*gold)*(.0217*((i+.381)/17)**.5)
            stalk.strand([p,p+.00058*axis],[.00234,.00158],6,
                          V((.618,.427,.147)),tip=True)
    if lod<2:
        for j in range((75,19)[lod]):
            rng=Random(6571+j)
            ray=radial(j*gold)
            foot=c+.0184*ray
            tip=c+ray*rng.uniform(.027,.045)+axis*rng.uniform(.035,.052)
            stalk.strand([foot,tip],[.00083,.00124],1,V((.932,.689,.117)))
            stalk.strand([tip,tip+.0026*ray+.0037*axis],[.0021,.0011],
                         3 if not lod else 1,V((1.,.864,.211)),tip=lod==0)

def create(name,lod,root,materials):
    dry=name in DRY or name in ('crook','snap')
    body=Sheet(46 if dry else 45 if name=='pink' else 44)
    stalk=Sheet(46 if dry else 45 if name=='pink' else 50)
    if name in BLADES:
        green(body,stalk,name,lod)
    elif name in DRY:
        winter(body,stalk,name,lod)
    elif name in ('crook','snap'):
        snapped(stalk,name,lod)
    elif name=='pink':
        bloom(body,stalk,lod)
    elif name=='bud':
        rolled(body,stalk,lod)
    else:
        raise KeyError(name)
    key=f'{name}-{lod}'
    stem_ob=stalk.finish('茎 · '+key,root,key,materials)
    ob=body.finish(LABELS[name]+f' · {lod}',root,key,materials)
    # Non-destructive, restrained local corrections on the finest level.
    if ob and lod==0 and name in ('lean','twist','bowl','parasol','rags'):
        ob.shape_key_add(name='基础形')
        curl=ob.shape_key_add(name='叶缘下垂')
        crease=ob.shape_key_add(name='侧褶')
        for i,(r,u) in enumerate(body.uv):
            a=u*tau
            k=1 if not dry else .47
            dist=.034*k*r**3.7
            curl.data[i].co -= Z*dist*(.972+.391*cos(a*3+.29))
            curl.data[i].co -= orient(a)*.47*dist
            crease.data[i].co += Z*(.029*k*r*r*sin(2*a+.31))
        for shape in (curl,crease):
            shape.slider_min=-1.
        curl.value=.182 if name=='parasol' else .128
        crease.value=-.271 if name=='lean' else .174
    return ob or stem_ob
