"""Check the camera, timing, actual draw submission, and PNG hashes of bridge passes.

python3 pairs.py --before .../B5-prior --after .../B5-after --out .../checks
Paths name the root of a survey set, without the three resolution suffixes.
"""
import argparse
import csv
from pathlib import Path
from collections import defaultdict
from captures import manifest,rows,MATCH
from survey_routes import keys,viewpoints,state_views


def folders(root):
    return [root,*[root.with_name(root.name+'-'+key) for key in state_views()]]


def details(roots,expected,instances=None):
    submitted=defaultdict(dict)
    for folder in roots:
        for batch in folder.glob('*x*-*'):
            if not batch.is_dir():
                continue
            log=(batch/'survey.log').read_text()
            assert 'GL_errors=0' in log, batch
            if not expected:
                continue
            local=rows(batch/'stations.csv')
            parsed=defaultdict(list)
            repeated=defaultdict(list)
            for line in log.splitlines():
                if line.startswith('instance-detail bridge.'):
                    _,label,*values=line.split()
                    x=dict(pair.split('=',1) for pair in values)
                    repeated[label,x['pass']].append(x)
                    continue
                if not line.startswith('detail bridge.'):
                    continue
                _,label,*values=line.split()
                parsed[label].append(dict(pair.split('=',1) for pair in values))
            assert parsed,batch
            for label,all_layers in parsed.items():
                count,rem=divmod(len(all_layers),len(local)+1)
                assert rem==0 and count>=1,(label,count,rem)
                for i,row in enumerate(local,start=1):
                    group=all_layers[count*i:count*(i+1)]
                    assert all(float(a['far'])>float(b['far']) for a,b in zip(group,group[1:]))
                    submitted[row['frame']][label]=group
            for (label,render_pass),all_layers in repeated.items():
                count,rem=divmod(len(all_layers),len(local)+1)
                assert rem==0 and count>=1,(label,render_pass,count,rem)
                for i,row in enumerate(local,start=1):
                    group=all_layers[count*i:count*(i+1)]
                    assert all(float(a['far'])>float(b['far']) for a,b in zip(group,group[1:]))
                    for x in group:
                        assert 0<=int(x['submitted'])<=int(x['selected'])<=int(x['total'])
                        assert (int(x['submitted'])==0)==(int(x['triangles'])==0)
                        if instances is not None:
                            instances.append(dict(frame=row['frame'],bridge=label,**x))
                    if render_pass=='2':
                        submitted[row['frame']][label]=[
                            dict(x,submitted=str(int(int(x['submitted'])>0))) for x in group]
    return submitted


def records(pre,post,views):
    assert set(pre)==set(post)==set(views)
    assert len(post)==len(keys())+len(list(viewpoints()))+sum(map(len,state_views().values()))
    for key,b in post.items():
        a=pre[key]
        assert a['binary']!=b['binary']
        for col in MATCH:
            assert a[col]==b[col],(key,col,a[col],b[col])
        view=views[key]
        selected=[]
        triangles=0
        for label,group in sorted(view.items()):
            mask=''.join(p['submitted'] for p in group)
            if '1' not in mask:
                continue
            selected.append(label.removeprefix('bridge.')+'='+mask)
            triangles+=sum(int(p['triangles']) for p in group if int(p['submitted']))
        yield dict(frame=key,width=b['width'],height=b['height'],
                   draws_before=a['draws'],draws_after=b['draws'],
                   triangles_before=a['triangles'],triangles_after=b['triangles'],
                   bridge_main_triangles=triangles,submitted=' '.join(selected),
                   before_sha256=a['sha256'],after_sha256=b['sha256'])


def make(before,after,out):
    pre,post=folders(before),folders(after)
    details(pre,False)
    instances=[]
    trace=details(post,True,instances)
    data=list(records(manifest(pre),manifest(post),trace))
    out.mkdir(parents=True,exist_ok=True)
    if instances:
        with (out/'instances.csv').open('w',encoding='utf-8') as f:
            w=csv.DictWriter(f,fieldnames=list(instances[0]),lineterminator='\n')
            w.writeheader()
            w.writerows(instances)
    with (out/'pairs.csv').open('w',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=list(data[0].keys()),lineterminator='\n')
        w.writeheader()
        w.writerows(data)
    with (out/'layers.csv').open('w',encoding='utf-8') as f:
        w=csv.writer(f,lineterminator='\n')
        cols='far depth px selected submitted triangles coverage'.split()
        w.writerow(['frame','bridge','batch',*cols])
        for key,by_bridge in trace.items():
            for bridge,group in sorted(by_bridge.items()):
                if not any(int(p['submitted']) for p in group):
                    continue
                for i,layer in enumerate(group):
                    w.writerow([key,bridge,i,*[layer.get(c,'') for c in cols]])
    print(len(data),'registered pairs')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('before','after','out'):
        p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args()
    make(a.before,a.after,a.out)
