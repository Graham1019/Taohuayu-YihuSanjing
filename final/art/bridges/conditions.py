"""Supplementary bridge controls. Scripted, fixed world cameras.

Write lens.txt and states.txt under the requested working folder. Use the
same .txt with retake.py --trace --size 1920x1080. For the control use the
same build, same lens.txt and add --old. This is not the previous build.
"""
from pathlib import Path
import sys
import csv
from survey_routes import bridges,KEYS,FINAL


def lens():
    spans=bridges()
    for key in KEYS[:6]:
        s=spans[key]
        z=s.w-.035
        for metres,fov in ((69.,3.85),(136.,2.97)):
            # The northern centre post is unchanged. Resolve a fine curl at
            # the nearer lens and the large lobes of the relief at the other.
            eye=s.world(.94+.15*metres,s.crown+1.23+.022*metres,z-metres)
            target=s.world(.94,s.crown+1.109,z)
            args=' '.join('%.8f'%a for a in (*eye,*target))
            yield f'lens-{key}-{int(metres)} @ 2 0 0 0 5 {args} {fov} empty'


def weather():
    catalog={r['frame']:r['input'] for r in csv.DictReader((FINAL/'art/survey/baseline.csv')
                 .read_text(encoding='utf-8-sig').splitlines())}
    for key in KEYS[:6]:
        for name,season,sky,hour,t in (('snow',3,3,0,''),('rain',1,1,0,''),
                                      ('sunset',2,0,1,'evening .54 ')):
            args=catalog['side-'+key].split()
            assert args[-1]=='empty' and args[1]=='@'
            args[0]=key+'-'+name
            args[2:5]=str(season),str(sky),str(hour)
            yield ' '.join(args[:-1])+' '+t+'empty'


if __name__=='__main__':
    out=Path(sys.argv[1])
    out.mkdir(parents=True,exist_ok=True)
    for title,gen in [('lens',lens),('states',weather)]:
        (out/(title+'.txt')).write_text('\n'.join(gen())+'\n')
