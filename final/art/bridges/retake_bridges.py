"""Regenerate paired slates, rerun the original GL app, then verify the files.

Provide each binary in its own runtime directory with matching assets.
--plans-only checks every requested camera against the evidence without GL.
--select NAME ... replays named views at their recorded aspect and resolution.
"""
import argparse
import contextlib
import csv
import io
import os
from pathlib import Path
import subprocess
import sys

import captures
import conditions
import end_views
import extra_pairs
import landings
import pairs
import survey_routes as routes
import yudai_views


HERE = Path(__file__).resolve().parent
RETAKE = routes.FINAL/'tools/studio/retake.py'


def console(func):
    f = io.StringIO()
    with contextlib.redirect_stdout(f):
        func()
    return f.getvalue().splitlines()


def views():
    qy = [k+t for k in ('K1A1575','K1A1558','K1A1566','O02','T02')
          for t in ('','-clay')]
    catalog = {r['frame']: r for r in captures.rows(routes.FINAL/'art/survey/baseline.csv')}
    def make(name, wh, data, keys=()):
        for row in data:
            if row and not row.startswith('#'):
                yield dict(group=name, frame=row.split()[0], size=wh, input=row)
        for key in keys:
            c = catalog[key]
            yield dict(group=name, frame=key, size=c['width']+'x'+c['height'], input=c['input'])
    yield from make('B5-final','1440x900',routes.viewpoints(),routes.keys())
    for wh, data in routes.state_views().items():
        yield from make('B5-final-'+wh,wh,data)
    yield from make('qy-final','1440x900',(HERE/'stations.txt').read_text().splitlines(),qy)
    yield from make('roof-final','1440x900',console(yudai_views.write))
    yield from make('land-final','1440x900',console(landings.captures))
    yield from make('states-final','1920x1080',conditions.weather())
    yield from make('lens-final','1920x1080',conditions.lens())
    yield from make('end-final','1440x900',end_views.views())


def previous(name):
    old = name.replace('B5-final','B5-prior').replace('states-final','states-baseline')
    return old.replace('lens-final','lens-control').replace('qy-final','pre').replace('-final','-before')


def compare_selection(out, target):
    results, report = {}, []
    def read(group):
        if group not in results:
            folder = out/group
            captures.traces(folder,False)
            results[group] = captures.manifest([folder])
        return results[group]
    for entry in target:
        group, frame = entry['group'], entry['frame']
        after = read(group)[frame]
        assert after['width']+'x'+after['height']==entry['size']
        assert entry['input']==after['slate']
        others = [previous(group)]
        if group=='qy-final' and not frame.startswith('qy-'):
            others.append('qy-distance')
        for old in others:
            before = read(old)[frame]
            control = old in ('qy-distance','lens-control')
            assert (before['binary']==after['binary'])==control, (frame,old)
            for col in captures.MATCH:
                assert before[col]==after[col], (frame,col)
            report.append(dict(frame=frame,before=old,after=group,size=entry['size'],
                               before_sha256=before['sha256'],after_sha256=after['sha256']))
    extra_pairs.save(out/'selection.csv',report)
    print(len(report),'matched pairs, including any same-build controls')


def run(out, base, app, names, plan):
    target = list(views())
    if names:
        missing = set(names)-{r['frame'] for r in target}
        if missing:
            raise ValueError('Unknown frame '+str(sorted(missing)))
        target = [r for r in target if r['frame'] in names]
    recorded = {r['frame']:r for file in ['views.csv','endpoints.csv']
                for r in captures.rows(HERE/'evidence'/file)}
    assert len(recorded)==424 and (names or len(target)==424)
    for r in target:
        key = r['frame']
        assert r == recorded[key], (r,recorded[key])
    out.mkdir(exist_ok=False, parents=True)
    slate = out/'slates'
    slate.mkdir()
    jobs = {}
    for r in target:
        name, wh = r['group'], r['size']
        for k in [name,previous(name)]:
            jobs.setdefault((k,wh),[]).append(r['input'])
        if name=='qy-final' and not r['frame'].startswith('qy-'):
            jobs.setdefault(('qy-distance',wh),[]).append(r['input'])
    print(len(target),'distinct views,',sum(len(v) for v in jobs.values()),'frames')
    args = {}
    for (name,wh), lines in jobs.items():
        path = slate/(name+'-'+wh+'.txt')
        path.write_text('\n'.join(lines)+'\n', encoding='utf-8')
        ctrl = name in ('qy-distance','lens-control')
        after = ctrl or '-final' in name
        args.setdefault(name,[]).append((wh,path,after,ctrl))
    if plan:
        return
    # Keep all batches of a set in one run so retake.py creates one full
    # manifest. For mixed dimensions, supply the extra catalog names.
    env = os.environ.copy()
    for k in ('WL_INSPECT','WL_DISTANCE_ONLY','WL_TRACE_DETAILS'):
        env.pop(k,None)
    for name,batches in args.items():
        wh, path, after, ctrl = batches[0]
        keys = [line.split()[0] for _,p,_,_ in batches[1:] for line in p.read_text().splitlines()]
        cmd = [sys.executable,RETAKE,app if after else base,out/name,*keys,'--size',wh,'--slate',path]
        if after:
            cmd.append('--trace')
        if ctrl:
            cmd.append('--old')
        subprocess.run(cmd, env=env, check=True)
    if names:
        compare_selection(out,target)
        return
    evidence = out/'checks'
    pairs.make(out/'B5-prior',out/'B5-final',evidence)
    qy = captures.report(argparse.Namespace(before=[out/'pre'], after=out/'qy-final',
                                            control=out/'qy-distance'))
    extra_pairs.save(evidence/'qy-proof.csv',list(qy))
    extra_pairs.validate(out,evidence)
    end_views.validate(out/'end-before',out/'end-final',evidence)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('out', type=Path)
    p.add_argument('--base', type=Path)
    p.add_argument('--app', type=Path)
    p.add_argument('--select', nargs='+')
    p.add_argument('--plans-only', action='store_true')
    a=p.parse_args()
    if not a.plans_only and (not a.app or not a.base):
        p.error('Supply --base and --app for live captures.')
    run(a.out,a.base,a.app,a.select,a.plans_only)
