"""Reproducible additional, player-space inspection samples. Keep photo plate inputs unchanged."""
import sys
from pathlib import Path
from math import sin,cos,pi
from itertools import product
from collections import OrderedDict
class Survey:
    def __init__(self,group,season=1,time=4.52):
        self.group=group
        self.time=time
        self.season=season
        self.rows=OrderedDict()
    def add(self,name,eye,aim,fov,*,season=None,weather=0,hour=0,seconds=None,clay=True,options=''):
        for k in (0,1) if clay else (0,):
            label=self.group+'-'+name+('-clay' if k else '')
            if label in self.rows:raise ValueError(label)
            fields=[label,'@',self.season if season is None else season,weather,hour,k,
                    self.time if seconds is None else seconds,*eye,*aim,fov]
            self.rows[label]=' '.join(map(str,fields))+' '+(options+' ' if options else '')+'empty'
    def states(self,name,hours=(0,1,2),weather=(0,1,2,3)):
        key=self.group+'-'+name
        r=self.rows[key].split()
        for w,h in product(weather,hours):
            if w==int(r[3]) and h==int(r[4]):continue
            a=r.copy()
            a[0]+=f'-w{w}h{h}';a[3]=str(w);a[4]=str(h)
            self.rows[a[0]]=' '.join(a)
    def save(self,output=None):
        dst=Path(output) if output else Path(__file__).resolve().parent/(self.group+'.txt')
        dst.write_text('\n'.join(self.rows.values())+'\n')
        print(dst,len(self.rows))
def huagang():
    t=Survey('carp')
    t.add('corner',(-878.7,.76,1357.75),(-874.811,.855,1356.47),31)
    t.add('joint',(-876.18,.325,1356.034),(-874.885,.438,1355.763),39)
    t.add('bowl',(-876.42,1.37,1357.565),(-874.806,1.39,1356.976),36)
    t.add('stem',(-874.953,2.041,1356.069),(-874.662,1.37,1356.838),44)
    t.add('run',(-871.1,.44,1361.6),(-865.145,.571,1365.953),33)
    t.add('reverse',(-862.74,1.86,1379.04),(-874.5,1.15,1354.57),41)
    t.add('along',(-875.467,1.278,1359.73),(-867.1,1.61,1367.115),31)
    t.add('apron',(-873.378,1.989,1354.72),(-874.833,.77,1355.33),52)
    t.add('over',(-872.95,25,1357.28),(-871.12,.6,1356.55),46)
    t.add('shoal',(-878.46,1.545,1356.49),(-877.84,-.14,1356.52),48,seconds=5)
    t.add('bright',(-879.2,2.38,1356.2),(-877.7,-.13,1356.8),26,seconds=2.7)
    t.add('suspend',(-877.5,1.515,1356.9),(-877.85,-.18,1356.95),25,seconds=5.6)
    t.add('bank',(-872.675,1.476,1360.106),(-867.279,1.927,1364.406),34)
    for p in ['corner','shoal']:t.states(p)
    return t
def evening():
    t=Survey('evening',season=2)
    def p(x,y,h):
        l=(.992**2+.126**2)**.5
        return tuple(round(a,6) for a in (-100.894+(.992*x+.126*y)/l,11.48+h,1504.284+(-.126*x+.992*y)/l))
    def view(n,A,B,F):t.add(n,p(*A),p(*B),F)
    view('front',(0,-4.141,.115),(0,0,1.421),52)
    view('inside',(-.187,-.031,-.82),(0,.135,1.534),83)
    view('raised',(.59,-1.87,2.11),(0,-.923,2.072),32)
    view('tangential',(-1.824,1.605,1.948),(-.89,.37,1.79),48)
    view('wear',(.483,-1.66,-.043),(.174,-1.027,.169),31)
    view('shoulder',(-2.031,1.995,2.913),(0,0,2.957),23)
    view('back',(.28,3.734,.614),(0,0,1.292),52)
    view('side',(-3.513,.318,1.58),(0,0,1.581),58)
    view('contact',(1.412,-.793,.487),(1.13,-.051,.438),27)
    view('mallet',(3.73,1.14,.484),(1.4,.064,.373),38)
    view('pins',(3.31,.684,2.82),(2.89,.005,3.512),32)
    view('high',(2.478,2.36,3.251),(1.455,0,.331),56)
    for n in ['front','contact']:t.states(n)
    return t
def santan():
    t=Survey('impressions',season=1)
    anchors=[(-524.604,580.720,-.31,.95),(-519.847,646.367,.743,-.669),(-469.465,609.122,.984,.173)]
    def local(x,s,h,which=0):
        a,b,u,v=anchors[which]
        l=(u*u+v*v)**.5
        return tuple(round(q,6) for q in (a+(u*x-v*s)/l,h,b+(v*x+u*s)/l))
    def view(n,A,B,F,which=0,**options):t.add(n,local(*A,which),local(*B,which),F,**options)
    for k,label in enumerate(['west','third','east']):
        view(label,(0,4.808,1.07),(0,0,1.14),32,k)
        view('foot'+str(k),(.545,1.67,.315),(.045,.411,.17),23,k)
        view('high'+str(k),(1.782,-1.812,3.601),(0,0,1.271),38,k)
        view('low'+str(k),(-1.194,2.381,.108),(0,0,.87),53,k)
    view('window',(0,1.018,1.474),(0,0,1.48),27)
    view('gourd',(-.611,1.085,1.725),(0,0,1.977),33)
    view('inside',(0,1.01,.84),(0,0,.84),39)
    view('glance',(.336,1.01,.84),(0,.423,.84),39,hour=2)
    view('opposite',(.194,-3.96,.85),(0,0,1.173),42,hour=2)
    for k in range(5):
        w=k*2*pi/5
        view('port'+str(k),(1.4*sin(w),1.4*cos(w),.84),(0,0,.84),23,hour=2,clay=False)
    t.states('west')
    return t
def frames():
    t=Survey('roundel',season=2)
    def local(x,s,h):
        u=.836;v=.5487;l=(u*u+v*v)**.5
        return tuple(round(q,6) for q in (-463.463+(u*x-v*s)/l,1.155+h,548.53+(v*x+u*s)/l))
    def view(n,A,B,F,**options):t.add(n,local(*A),local(*B),F,**options)
    view('tablet',(0,-6.381,3.88),(0,-2.913,3.904),28)
    view('front',(0,-8.31,1.59),(0,-2.711,1.941),49)
    view('frame',(-.068,-5.808,1.62),(-.068,1.532,1.79),62)
    view('back',(-.383,2.106,1.472),(.338,-2.994,2.142),56)
    view('jamb',(1.621,-4.106,.639),(.801,-2.919,.547),51)
    view('step',(-.246,-3.956,.39),(.212,-2.516,.081),36)
    view('toward',(.021,-2.341,1.49),(-.078,4.534,1.51),46)
    view('low',(.875,-.045,.182),(.311,2.541,1.925),73)
    view('negative',(-1.327,.877,1.325),(-1.811,3.739,2.716),68)
    view('pier',(1.115,3.371,.753),(.918,4.257,.629),37)
    view('throat',(.715,-3.781,1.841),(.314,-2.97,3.399),61)
    view('shore',(2.513,9.296,.813),(-1.513,1.668,2.652),39)
    view('away',(-7.472,-8.362,8.851),(.312,.763,2.831),43)
    t.states('frame');t.states('toward')
    return t
def doublePeak():
    t=Survey('passes',season=0,time=2.)
    eye=(-526.7832531,2.535,-352.2124754)
    south=(-2638.482,249.5,2325.555)
    north=(-5092.905,305.5,-324.768)
    # Bisect the two horizontal bearings, never the raw ranges.
    unit=lambda q:[(c-b)/sum((i-j)**2 for i,j in zip(q[::2],eye[::2]))**.5 for c,b in zip(q,eye)]
    a,b=unit(south),unit(north)
    mid=tuple(e+1710*(x+y) for e,x,y in zip(eye,a,b))
    for n,p,f in [('north',north,8.),('south',south,8.),('horizon',(mid[0],91,mid[2]),33.12)]:
        t.add(n,eye,p,f,weather=2,hour=3)
        t.add(n+'-clear',eye,p,f,clay=False)
        t.add(n+'-noon',eye,p,f,weather=2,hour=0,clay=False)
        t.add(n+'-sunup',eye,p,f,weather=0,hour=3,clay=False)
    t.states('horizon')
    return t
def beishan():
    t=Survey('northbench',season=3,time=3.6)
    def local(x,s,h):
        u=.994;v=-.112;l=(u*u+v*v)**.5
        return tuple(round(q,6) for q in (103.396+(u*x-v*s)/l,1.09+h,-1863.891+(v*x+u*s)/l))
    def view(n,A,B,F,**opts):t.add(n,local(*A),local(*B),F,**opts)
    view('front',(.015,1.957,.576),(0,0,.416),39)
    view('behind',(-.773,-2.379,1.204),(.152,-.076,.491),34)
    view('arm',(-1.432,.314,.829),(-.75,.005,.529),39)
    view('fastener',(-1.152,-.486,.227),(-.775,-.111,.276),26)
    view('joint',(-1.946,.187,.035),(-.711,.19,.039),23)
    view('drift',(.212,1.174,1.193),(-.18,.071,.455),41)
    view('swept',(-4.3,-.532,1.613),(1.3,.507,.17),41,weather=3,options='clearing')
    view('lip',(.657,2.183,.268),(.153,1.83,.031),47,weather=3,options='clearing')
    view('flow',(-2.093,1.347,.243),(1.318,1.722,-.08),34,weather=3,options='clearing')
    view('thaw',(-.46,-.93,.26),(-.56,.232,.0),31,weather=3,options='clearing')
    view('bird',(-.613,-.953,5.82),(0,.109,0),46,weather=3,options='clearing')
    for key in ['arm','front','drift']:t.states(key)
    return t
def snowCycle():
    t=Survey('thaw',season=3)
    master=beishan()
    for name in ('arm','front','bird'):
        for a,b,times in [(3,1,[0,1,3,5,8,11,14,18,26,40]),(0,3,[1,2,3,8]),(3,0,[0,12,28,70,150])]:
            for i in times:
                row=master.rows['northbench-'+name].split()
                row[0]=f'thaw-{name}-{a}{b}-{i:03d}'
                row[3]=str(a)
                row[6]=str(i+2)
                row[14:]=['weather-to',str(b),str(i),'empty']
                t.rows[row[0]]=' '.join(row)
    return t
def berths():
    t=Survey('ferries',season=0,time=2.)
    for arch in (0,1):
        cx,cz=((-474.5981,-123.8056),(-538.40243,-346.43125))[arch]
        a,span=((.162,3.67),(-.4852,4.15*.872*6.55/7.03))[arch]
        def q(offset,h,across):
            return tuple(round(u,6) for u in (cx+cos(a)*offset-sin(a)*across,h,cz+sin(a)*offset+cos(a)*across))
        def look(name,start,end,f,**kw):
            t.add(('isle' if arch else 'open')+'-'+name,q(*start),q(*end),f,**kw)
        look('top',(.05,14,-.28),(0,0,0),55)
        look('line',(span+1.5,.946,.83),(span+1.15,.158,.44),49)
        look('pin',(-.24,1.583,-.08),(.565,.289,.06),42)
        look('post',(1.486,.931,.483),(span*.261,.411,0),37)
        look('bow',(span+4.12,.382,.64),(span+1.991,.302,.101),41)
        look('inside',(span+1.941,.786,.04),(span,.218,-.008),40)
        look('level',(span+5.87,.606,-1.36),(span-.19,.172,0),27,hour=1)
        look('dry',(span+.42,1.036,-1.1),(span+.65,.17,-.47),33,hour=0)
        look('reverse',(-10.22,1.86,-5.77),(.02,.18,.03),42,hour=3,weather=2)
        look('span',(8.27,5.734,-5.46),(.04,.12,0),53)
        if arch:t.states('isle-level')
    return t
def ascent():
    t=Survey('trails',season=0,time=5.)
    def q(x,h,s):
        return round(-792.946+.64433294*x+.7647451*s,5),h,round(2472.59793-.7647451*x+.64433294*s,5)
    def look(name,eye,end,f=42,**kw):t.add(name,q(*eye),q(*end),f,**kw)
    look('lower',(-6.48,184.091,-.698),(-3.55,183.83,-.29),43)
    look('corner',(-4.612,184.046,-1.878),(-3.88,183.714,-1.17),43)
    look('inlet',(-4.61,184.047,.98),(-3.936,183.716,.65),46)
    look('drain',(-4.16,183.345,1.828),(-3.25,183.629,.698),40)
    look('mortar',(-4.91,183.557,.775),(-4.23,183.445,.55),36)
    look('south',(1.09,184.63,7.81),(-1.602,183.81,-.112),48)
    look('top',(-5.716,197.89,-3.462),(-6.23,183.41,-3.249),50)
    look('edge',(-8.786,183.847,-4.157),(-5.729,183.401,-1.97),39)
    look('rain',(-8.81,184.924,-3.61),(-3.246,183.973,-.459),42,season=2,hour=1,weather=1)
    look('approach',(-11.92,184.881,-5.16),(-3.264,184.61,-.553),46)
    look('bend',(-14.141,185.013,-13.952),(-11.645,183.704,-4.93),45)
    look('ridge',(-11.827,185.067,-16.414),(-4.54,183.166,-24.288),44)
    look('out',(-.33,184.817,-27.436),(1.002,181.83,-36.133),42)
    look('riser',(6.772,181.878,-41.848),(.551,181.796,-34.219),45)
    look('first',(7.63,180.565,-47.341),(7.283,180.002,-42.063),46)
    look('landing',(8.315,180.65,-49.341),(7.87,179.,-47.647),42)
    look('cornice',(-.47,184.84,-27.42),(-.08,183.137,-27.041),48)
    t.states('approach')
    t.states('lower')
    for line in Path(__file__).resolve().with_name('pavilion-turn.txt').read_text().splitlines():
        t.rows[line.split()[0]]=line
    return t
def chang():
    t=Survey('facade',season=2,time=5.)
    def m(x,z,d):
        n=(.22**2+.9755**2)**.5
        return (round(-1346.018+(.22*(x+1.8)-.9755*(d+5.247))/n,6),z,
                round(-906.991+(.9755*(x+1.8)+.22*(d+5.247))/n,6))
    def look(label,eye,aim,fov,**kw):t.add(label,m(*eye),m(*aim),fov,**kw)
    look('parallel',(.5,7.62,15.228),(.45,7.694,.65),34)
    look('portrait',(-7.76,7.27,12.473),(.365,7.748,.3),32)
    look('morning',(-6.33,6.94,8.93),(.389,7.31,.35),39,hour=1,options='evening 0.137')
    look('plaster',(-4.93,4.356,3.336),(-3.272,5.836,.649),51)
    look('scroll',(-.82,6.771,2.337),(-.058,6.433,.891),39)
    look('slats',(-2.056,7.572,1.612),(-2.68,7.282,.09),51)
    look('return',(-.50,7.21,.413),(-2.61,6.879,1.233),52)
    look('soffit',(3.657,7.592,2.588),(3.991,8.957,.695),39)
    look('slope',(3.72,11.39,2.781),(3.662,9.81,.534),45)
    look('side',(6.716,9.696,3.276),(3.5,9.166,.492),39)
    look('atLake',(-6.913,2.913,4.374),(1.213,7.223,1.029),56)
    look('courtyard',(-8.11,9.423,-26.613),(-4.89,7.88,-7.),39)
    look('above',(-.104,28.613,3.377),(.39,7.817,-1.01),48)
    look('reflection',(-26.226,2.217,36.683),(-1.2,1.594,.612),45)
    look('both',(-63.572,2.67,117.34),(4.2,4.46,1.052),12.6)
    t.states('portrait');t.states('reflection');t.states('slope')
    return t
def windowCover():
    from math import hypot
    t=Survey('verge',season=2,time=5.)
    def m(x,z,d):
        n=hypot(.22,.9755)
        return (round(-1346.018+(.22*(x+1.8)-.9755*(d+5.247))/n,6),z,
                round(-906.991+(.9755*(x+1.8)+.22*(d+5.247))/n,6))
    def look(label,eye,aim,fov,**kw):t.add(label,m(*eye),m(*aim),fov,**kw)
    look('back',(.55,9.36,-19.384),(0.,8.33,-10.32),63)
    look('gable',(-.332,10.504,15.49),(.614,9.524,.058),59)
    look('light',(4.66,3.13,1.923),(2.99,3.684,.061),57)
    look('hinge',(3.427,3.734,1.161),(2.394,3.441,.264),41)
    look('pan',(-1.14,18.93,2.21),(-.65,16.59,-.23),42)
    look('ribs',(3.65,18.849,-2.916),(1.71,14.2,-3.709),49)
    look('sight',(-13.78,3.852,41.766),(.84,4.225,.712),42)
    look('open',(-116.371,3.992,63.537),(-2.063,5.742,.384),18.881)
    t.states('light');t.states('sight')
    return t
def footlights():
    t=Survey('lamps',season=2,time=5.)
    def transform(x,z,dx,dz):
        r=(dx*dx+dz*dz)**.5
        def pos(u,v,h):
            return round(x+(u*dx-v*dz)/r,6),h,round(z+(u*dz+v*dx)/r,6)
        return pos
    w=transform(-1449.63,-748.97,12.87,27.65)
    n=transform(-1408.69,-726.57,-28.07,5.25)
    d=2.304+12.5*.968
    t.add('yoke',w(d+.43,.42,.972),w(d,-.56,.517),54)
    t.add('lead',w(d-.038,.27,.383),w(d+.206,-.42,.167),36)
    t.add('joint',w(d+.256,.417,.219),w(d+.333,-.406,.175),31)
    t.add('edge',w(d-.27,.316,1.632),w(d,-.52,.119),52)
    t.add('under',w(d,1.41,.03),w(d+.223,-.46,.07),34)
    t.add('low',w(d+.42,4.13,.189),w(d,-.561,.382),29)
    t.add('back',w(d+.27,-2.27,.87),w(d,-.56,.353),45)
    t.add('rear',w(d+1.43,-5.72,1.713),w(d,-.56,.39),32)
    t.add('grazing',w(3,.282,1.756),w(13,.28,.72),42)
    t.add('return',w(27,-.036,1.756),w(16,-.036,.72),37)
    t.add('start',w(-.739,-1.751,5.182),w(1.91,-.1,.1),46)
    t.add('mitre',w(28,1.201,5.711),w(30.5,0,.1),63)
    t.add('cross',n(1.31,-4.3,6.66),n(.5,0,.1),61)
    t.add('walk',n(24,-.167,1.756),n(15,-.167,.207),47)
    t.add('rack',n(13.012,-.411,.821),n(13.204,.571,.396),49)
    t.add('extension',n(-3.11,.71,2.34),n(-12,.63,.396),44)
    t.add('pile',n(-13,2.241,.119),n(-12,.51,.208),36)
    t.add('gap',n(-7.21,3.61,2.86),n(-7.13,.75,.207),32)
    t.add('layout',w(-4,-22,59),w(20,-22,0),72)
    t.add('field',w(d,11.7,2.47),w(d,-.562,.483),14)
    t.add('long',w(d,24,2.47),w(d,-.562,.483),6.95)
    t.add('stage',(-1439,5.3,-803.1),(-1402.1,-.44,-812),47)
    t.add('at-rest',(-1401.417,1.55,-814.824),(-1402.4,-.44,-811),52)
    t.add('lift',(-1401.417,1.55,-814.824),(-1402.4,-.44,-811),52,hour=2)
    for key in ['field','low']:t.states(key)
    return t

def riser():
    t=Survey('truss',season=2,time=5.)
    def w(x,v,h):
        dx,dz=12.87,27.65
        r=(dx*dx+dz*dz)**.5
        u=2.37+(12.5+x)*.968*.912
        return round(-1449.63+(u*dx-v*dz)/r,6),h,round(-748.97+(u*dz+v*dx)/r,6)
    t.add('yoke',w(.53,1.618,1.176),w(0,.636,.784),54)
    t.add('cable',w(-.128,1.446,.616),w(.259,.749,.397),36)
    t.add('toe',w(.179,1.391,.327),w(.396,.791,.388),37)
    t.add('gap',w(.264,1.64,.129),w(-.147,.696,.147),33)
    t.add('roll',w(.124,-.622,.84),w(-.081,.512,.571),45)
    t.add('grate',w(-1.16,-.75,1.756),w(.074,-.161,.095),39)
    t.add('spine',w(-9,-.646,1.756),w(6,-.16,.336),57)
    t.add('low',w(.43,4.88,.62),w(.156,.661,.462),27)
    t.add('right',w(1.96,5.048,1.714),w(.028,.662,.561),25)
    t.add('field',w(-.54,9.935,2.347),w(.34,.636,.491),15)
    t.add('tele',w(4.,-27.43,6.85),w(.34,.636,.491),5.9)
    t.add('gaze',w(-.04,-.292,1.756),w(-.14,.712,.619),54)
    t.add('perspective',w(-8.76,2.276,1.545),w(.576,.636,.653),24)
    t.add('reverse',w(9.4,2.316,1.711),w(2.142,.636,.534),26)
    t.add('air',w(0,.125,5.52),w(0,.198,.239),47)
    for key in ['low','right']:t.states(key)
    return t

if __name__=='__main__':riser().save();footlights().save();windowCover().save();chang().save();ascent().save();berths().save();snowCycle().save();beishan().save();doublePeak().save();frames().save();santan().save();evening().save();huagang().save()
