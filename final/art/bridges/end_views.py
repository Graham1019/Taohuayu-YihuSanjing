"""Extra local views where the 120 m roadbed meets the two banks."""
"""Supplemental abutment cameras. Run with no arguments to print the slate."""
from pathlib import Path
import sys

import captures
from extra_pairs import save
from survey_routes import bridges


def views():
    s=bridges()['duan']
    for end,k in [('sw',-1),('ne',1)]:
        def at(x,y,z):
            return s.world(k*(s.half+x),s.grade+y,z)
        def pair(name,eye,target,fov,weather=0,study=0):
            coordinates=' '.join(f'{v:.8f}' for v in (*at(*eye),*at(*target)))
            return f'duan-{end}-{name} @ 3 {weather} 0 {study} 5 {coordinates} {fov} empty'
        yield pair('top',(1.43,6.61,.43),(.27,0.,.36),75)
        for side,t in [('nw',-1),('se',1)]:
            for key,weather in [('dry',0),('wet',1),('snow',3)]:
                yield pair(side+'-'+key,(2.47,1.57,t*3.75),(.15,0,t*3.72),56,weather)
            eye=(1.97,.25,t*6.07)
            aim=(.10,-.39,t*4.02)
            yield pair(side+'-edge',eye,aim,40)
            yield pair(side+'-clay',eye,aim,40,study=1)
        yield pair('walk',(-2.28,1.69,-.51),(.57,.03,.32),74)
        yield pair('rise',(3.115,1.57,.32),(-.09,.23,-.33),65)


def validate(old, new, out, previous=None):
    out.mkdir(exist_ok=True, parents=True)
    submitted = {}
    sources = [old, new] + ([previous] if previous else [])
    for folder in sources:
        captures.traces(folder, False)
    for folder in sorted(new.glob('*x*-*')):
        if not folder.is_dir():
            continue
        log = (folder/'survey.log').read_text().splitlines()
        hit, = (s for s in log if s.startswith('West Lake daylight blocks '))
        _, _, _, _, blocks, _, total, _, samples = hit.split()
        assert blocks == total+'/'+total and int(samples) > 0, hit
        data = captures.rows(folder/'stations.csv')
        trace = [dict(token.split('=',1) for token in line.split()[2:])
                 for line in log if line.startswith('detail bank.duan ')]
        assert len(trace)==len(data)+1, folder
        for row, batch in zip(data, trace[1:]):
            assert batch['submitted']=='1', row['frame']
            submitted[row['frame']] = dict(triangles=batch['triangles'], blocks=blocks,
                                           samples=samples, GL_errors=0)
    groups = [captures.manifest([d]) for d in sources]
    before, after = groups[:2]
    lines = {line.split()[0]:line for line in views()}
    assert all(set(g)==set(lines) for g in groups+[submitted])
    checks, slates = [], []
    for name,line in lines.items():
        b = after[name]
        assert b['slate']==line, name
        for g in groups:
            assert all(g[name][k]==b[k] for k in captures.MATCH), name
        assert b['binary']!=before[name]['binary']
        size = b['width']+'x'+b['height']
        checks.append(dict(frame=name, size=size, **submitted[name],
                           before_sha256=before[name]['sha256'],
                           prior_landing_sha256=groups[2][name]['sha256'] if previous else '',
                           after_sha256=b['sha256'], binary=b['binary']))
        slates.append(dict(group='end-final', frame=name, size=size, input=line))
    save(out/'landings.csv', checks)
    save(out/'endpoints.csv', slates)
    print(len(checks),'endpoint pairs with abutment submitted')


if __name__=='__main__':
    if len(sys.argv)==1:
        print('\n'.join(views()))
    elif len(sys.argv) in (4,5):
        validate(*(Path(a) for a in sys.argv[1:]))
    else:
        sys.exit('end_views.py [before after out [prior_landing]]')
