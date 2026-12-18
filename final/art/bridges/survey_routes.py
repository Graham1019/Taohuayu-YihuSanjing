"""Camera and terrain audit for the long bridges. No mesh creation.

Read the engine's fixed span frames and generate extra, explicitly named views.
Run python3 survey_routes.py --bank bank.csv --out DEST.
"""
from dataclasses import dataclass
from pathlib import Path
from collections import defaultdict
import argparse
import csv
import json
import math
import re

FINAL=Path(__file__).resolve().parents[2]
OPENINGS=(3.42,3.48,3.85,3.54,3.87,3.97,3.43,3.50)
KEYS=('yingbo','suolan','wangshan','yadi','dongpu','kuahong','jindai','duan')


@dataclass(frozen=True)
class Span:
    key:str
    center:tuple
    axis:tuple
    length:float
    width:float
    aperture:float
    grade:float
    height:float

    @property
    def r(self):
        return self.aperture*.5

    @property
    def w(self):
        return self.width*.5

    @property
    def half(self):
        return self.length*.5+(8.55 if self.key in KEYS[:6] else 0.)

    @property
    def crown(self):
        if self.key=='yudai':return 4.475
        return self.height+(.49 if self.key=='changqiao' else .815)

    @property
    def spring(self):
        return self.height-self.r

    @property
    def unit(self):
        n=math.hypot(*self.axis)
        return tuple(x/n for x in self.axis)

    def deck(self,x):
        """Height of the mathematical profile, before slab subdivision."""
        if self.key=='yudai':
            return self.crown-(self.crown-self.grade)*max(0.,min(1.,(abs(x)-4.45)/(self.half-4.45)))
        flat=.97*(.76 if self.key=='changqiao' else 1.)
        t=max(0.,min(1.,(abs(x)-flat)/(self.half-flat)))
        return self.crown-(self.crown-self.grade)*t*(1.21-.21*t)

    def world(self,x,y,z):
        a,b=self.unit
        e,s=self.center
        return e+a*x-b*z,y,s+b*x+a*z


def bridges():
    anchors=(FINAL/'westlake/geo/Anchors.inl').read_text()
    out={}
    for line in anchors.splitlines():
        if '// ' not in line:
            continue
        key=line.rsplit('// ',1)[1].strip()
        if key not in KEYS:
            continue
        vals=[float(x) for x in re.findall(r'(-?\d+\.\d+)f',line)]
        assert len(vals)==8
        out[key]=Span(key,tuple(vals[:2]),tuple(vals[2:4]),*vals[4:],OPENINGS[KEYS.index(key)])
    assert tuple(out)==KEYS
    cx=tuple(map(float,re.findall(r'(-?\d+\.\d+)f',next(line for line in anchors.splitlines()
                                                      if '{"yudai"' in line))))
    out['yudai']=Span('yudai',cx,(.955,-.298),32,9.4,4.6,1.205,3.758)
    start=(499.64,1070.51)
    d=(512.9-start[0],1100.95-start[1])
    c=tuple(s+14.02*t/math.hypot(*d) for s,t in zip(start,d))
    out['changqiao']=Span('changqiao',c,d,10.44,2.698,4.07,.942,1.892)
    return out


def first_cross(a,col=1,target=0):
    for p,q in zip(a,a[1:]):
        if p[col]<target<=q[col]:
            return round(p[0]+(q[0]-p[0])*(target-p[col])/(q[col]-p[col]),3)
    return None


def read_bank(path):
    data=defaultdict(list)
    with path.open() as f:
        for row in csv.DictReader(f):
            k=(row['bridge'],int(row['direction']),int(row['side']),float(row['margin']))
            data[k].append((abs(float(row['x'])),float(row['ground']),float(row['bank'])))
    return data


def summarize(path,bank):
    data=read_bank(bank)
    with path.open('w',encoding='utf-8') as f:
        writer=csv.writer(f,lineterminator='\n')
        writer.writerow('bridge,along,side,z0_ground,z54_ground,z144_ground,z300_ground,z800_ground,z0_bank,z0_half,z0_road'.split(','))
        for (key,di,si,m),a in data.items():
            if m:
                continue
            profiles=[data[(key,di,si,t)] for t in (0.,.54,1.44,3.,8.)]
            writer.writerow([key,di,si,*[first_cross(p) for p in profiles],
                             first_cross(a,2),first_cross(a,1,.5),first_cross(a,1,.95)])


def viewpoints():
    B=bridges()
    def view(span,key,eye,aim,fov=43,season=2,weather=0,hour=0,cue='',both=True):
        coords=' '.join(f'{x:.8f}' for x in (*span.world(*eye),*span.world(*aim)))
        for study in ([0,1] if both else [0]):
            name=span.key+'-'+key+('-clay' if study else '')
            tail=(' '+cue) if cue else ''
            yield f'{name} @ {season} {weather} {hour} {study} 5 {coords} {fov}{tail} empty'

    for key in KEYS[:6]:
        s=B[key]
        # View the same northern post from outside, the end of the bridge, and
        # above the deck. Existing post-KEY is the matching interior view.
        z=s.w-.035
        aim=(.94,s.crown+1.071,z)
        yield from view(s,'front',(.883,s.crown+1.203,z+.898),aim,37)
        yield from view(s,'side',(1.734,s.crown+1.181,z+.333),aim,37)
        yield from view(s,'back',(1.057,s.crown+1.209,z-.875),aim,37)
        yield from view(s,'water',(-.12,.57,s.w+4.87),(-s.r,1.06,s.w-.052),51)
        yield from view(s,'bank',(.272,.61,-s.w-4.37),(s.r,1.01,-s.w-.05),48)
        yield from view(s,'throat',(.315,.474,-s.w+.21),(-.51,2.359,s.w-.52),68)
        yield from view(s,'slope',(-s.half+2.48,s.deck(-s.half+2.48)+1.69,.159),
                        (2.,s.crown+.57,-.21),47,both=False)
    s=B['suolan']
    yield from view(s,'relief',(1.211,s.crown+.61,s.w-.93),(1.861,s.deck(1.861)+.485,s.w-.113),39)
    s=B['yadi']
    yield from view(s,'glyph',(-.58,s.crown+.591,s.w-1.387),(.095,s.crown+.461,s.w-.116),47)
    yield from view(s,'glyph-grazing',(-.81,s.crown+.597,s.w-.438),(-.14,s.crown+.464,s.w-.118),34)
    for key in ('wangshan','dongpu','kuahong'):
        s=B[key]
        yield from view(s,'cut',(-.072,.41,-s.w-2.171),(-s.r-.45,.588,-s.w-.131),39)
        yield from view(s,'soil',(-s.r+.44,.951,s.w+2.971),(-s.r-.71,.64,s.w+.721),49)
    s=B['kuahong']
    yield from view(s,'wash',(-.52,1.14,-s.w-8.535),(.56,3.173,-s.w+.21),46,hour=1,cue='evening .40')
    s=B['duan']
    yield from view(s,'intrados',(.87,.81,-s.w-.615),(2.11,2.641,.71),51,3,3,cue='clearing')
    yield from view(s,'key',(-1.821,1.981,-s.w-2.964),(.133,3.696,-s.w),38,3,0)
    for edge,z in (('middle',.16),('left',-s.w+.791),('right',s.w-.791)):
        for style,weather,cue in (('snow',3,''),('thaw',3,'clearing'),('wet',1,'')):
            yield from view(s,edge+'-'+style,(-13.435,s.deck(-13.435)+1.64,z),
                            (-9.341,s.deck(-9.341)+.24,z),55,3,weather,cue=cue,both=False)
    s=B['changqiao']
    yield from view(s,'aperture',(-1.27,.77,-8.307),(0,1.387,0),35,1,0,1,'evening .37')
    yield from view(s,'light',(-6.66,1.465,-3.64),(-7.96,1.196,-1.21),34,1,0,1,'evening .37')
    yield from view(s,'recess',(-7.68,1.101,-2.10),(-7.57,1.361,-1.301),28,1,0,2)
    yield from view(s,'reflection',(4.83,.45,8.68),(.4,1.048,0),36,1,1,1,'evening .55',False)
    yield from view(s,'bend',(7.85,2.52,.413),(1.031,2.353,-.214),48,1,2,0,both=False)
    s=B['yudai']
    yield from view(s,'three',(-.311,1.196,-19.28),(0,2.81,.12),46,hour=1,cue='evening .137')
    yield from view(s,'water',(.11,.631,-6.173),(.021,1.561,4.741),58)
    yield from view(s,'soffit',(-1.94,.616,-3.712),(1.876,2.38,4.40),62)
    yield from view(s,'pier',(4.531,.68,7.643),(3.258,1.527,3.813),46)
    yield from view(s,'holes',(-.381,4.962,-6.832),(.072,4.954,-4.518),32)
    yield from view(s,'incline',(-9.52,4.71,-3.611),(-7.87,4.299,-4.529),52)


def keys():
    names=['sudi-arch', 'duanqiao-arch', 'duanqiao-walk', 'T04', 'O07', 'P1595', 'N1603',
           'N1601', 'P1604', 'under', 'yudai']
    names += [k+'-'+b for b in KEYS[:6] for k in ('side','post')]
    return [n+suffix for n in names for suffix in ('','-clay')]


def state_views():
    """Keep the source aspect, orientation and subsecond simulation phase."""
    lights={
        'O07': [('rain',1,1,'evening .37'),('mist',2,1,'evening .37'),
                ('night',0,2,''),('day',0,0,'')],
        'T04': [('snow',3,0,''),('dry',0,0,''),('wet',1,0,'')],
        'duanqiao-arch': [('snow',3,0,''),('dry',0,0,''),('wet',1,0,''),
                           ('thaw',3,0,'clearing'),('dawn',0,3,'')],
        'duanqiao-walk': [('dry',0,0,''),('wet',1,0,''),('thaw',3,0,'clearing')],
    }
    rows=defaultdict(list)
    views=json.loads((FINAL/'art/survey/cameras.json').read_text())['views']
    for key,variants in lights.items():
        ref=views[key]
        text=ref['original'].split()
        dims=str(ref['width'])+'x'+str(ref['height'])
        for name,weather,hour,cue in variants:
            source=text[:14 if text[1]=='@' else 7]
            source[0]=key+'-'+name
            if key=='duanqiao-arch':
                source[2]='3'
            source[3:5]=str(weather),str(hour)
            rows[dims].append(' '.join([*source,*cue.split(),'empty']))

    def extra(frame,key,eye,aim,seen,sky=0,light=0,season=2):
        p=frame.world(*eye)
        q=frame.world(*aim)
        v=' '.join(f'{x:.8f}' for x in (*p,*q))
        for study in (0,1):
            tag=key+('-clay' if study else '')
            rows['1920x1080'].append(f'{tag} @ {season} {sky} {light} {study} 5 {v} {seen} empty')
    spans=bridges()
    s=spans['duan']
    for name,weather in [('dry',0),('wet',1),('snow',3)]:
        extra(s,'duan-bore-'+name,(-.31,1.21,1.86),(1.31,2.69,-s.w-.93),61,weather,0,3)
        extra(s,'duan-turn-'+name,(-16.27,s.deck(-16.27)+1.63,s.w-1.42),
              (2.11,s.crown+.51,0),51,weather,0,3)
    s=spans['yingbo']
    z=s.w-.035
    for key,eye in [('outside',(.884,s.crown+1.245,z+.848)),
                    ('inside',(.961,s.crown+1.183,z-.864)),
                    ('profile',(1.695,s.crown+1.211,z+.101))]:
        extra(s,'lion-'+key,eye,(.94,s.crown+1.126,z),46)
    for s in (spans[k] for k in KEYS[:6]):
        z=s.w-.035
        for dist in (3.,11.,29.,48.):
            extra(s,'cap-'+s.key+'-'+str(int(dist)),(.94+.15*dist,s.crown+1.166+.054*dist,z-dist),
                  (.94,s.crown+1.104,z),38)
    return rows


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--bank',type=Path)
    args=p.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    lines=list(viewpoints())
    assert len({i.split()[0] for i in lines})==len(lines)
    (args.out/'routes.txt').write_text('\n'.join(lines)+'\n')
    (args.out/'reference_keys.txt').write_text(' '.join(keys())+'\n')
    for dims,rows in state_views().items():
        (args.out/('states-'+dims+'.txt')).write_text('\n'.join(rows)+'\n')
    if args.bank:
        summarize(args.out/'shore.csv',args.bank)
