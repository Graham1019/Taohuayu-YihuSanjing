"""Re-export all eleven editable masters and compare the installed payloads."""
import argparse,csv,hashlib,json,subprocess,sys
import numpy as np
from pathlib import Path
from verify import FINAL,read


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check_seams(file):
    """Three clipped corner facets are horizontal within a sloping quad.

    Blender unwraps the entire quad using its averaged normal. The engine
    cuts it into two triangles, of which the horizontal one gets its own
    top-down metre projection. Check source and material before accepting.
    """
    with np.load(file) as src:
        obj=json.loads(str(src['meta']))['objects']
        a=src['loops'].reshape(-1,3,17)
    d=a[:,1:,6:8]-a[:,:1,6:8]
    zero=abs(d[:,0,0]*d[:,1,1]-d[:,1,0]*d[:,0,1])<1.e-12
    i=0
    for o in obj:
        n=i+o['triangles']
        if zero[i:n].any():
            rows=a[i:n][zero[i:n]]
            assert '插土压石' in o['name'] and 'BEVEL' not in o['modifiers']
            assert np.max(abs(rows[:,:,2]-.859))<1.e-6
            assert np.all(rows[:,:,11]==4) and np.all(rows[:,:,12]==-1)
        i=n
    return int(zero.sum())


def replay(out,binpath):
    masters=sorted(Path(__file__).resolve().parent.glob('*.blend'))
    out.mkdir(parents=True,exist_ok=False)
    tool=FINAL/'tools/studio'
    assets=out/'assets'
    def invoke(name,cmd):
        with (out/(name+'.log')).open('wb') as f:
            subprocess.run(cmd,stderr=subprocess.STDOUT,stdout=f,check=True)
    for path in masters:
        invoke(path.stem,[binpath,'-t','1','-b',path,'--python-exit-code','1','-P',
                          tool/'export.py','--',out/'wlx'])
    invoke('cook',[sys.executable,tool/'cook.py',out/'wlx',assets,out/'audit'])
    graph=[path for path in masters if path.stem not in ('east','west')]
    invoke('contact',[binpath,'-t','1','-b','--python-exit-code','1','-P',
                      Path(__file__).with_name('contacts.py'),'--',out/'graph',*graph])
    previous=FINAL/'assets/studio/bridges'
    payloads=sorted((assets/'bridges').glob('*.wlm'))
    assert {p.name for p in payloads}=={p.name for p in previous.glob('*.wlm')}
    with (out/'verified.csv').open('w',encoding='utf-8') as f:
        report=csv.writer(f,lineterminator='\n')
        report.writerow(('key','master','master_sha256','triangles','bytes','sha256','uv_repaired'))
        for path in payloads:
            p=json.loads((out/'audit/bridges'/(path.stem+'.json')).read_text())
            src=Path(__file__).with_name(p['source'])
            assert p['source_sha256']==digest(src)
            assert p['sha256']==digest(path)==digest(previous/path.name),path.name
            for issue in ('coincident_triangles','degenerate_rejected','opposed_normals','uv_flat'):
                assert p[issue]==0,(path.name,issue,p[issue])
            if p['uv_repaired']:
                assert path.stem in ('suolan-d','wangshan-d','yingbo-d')
                assert p['uv_repaired']==check_seams(out/'wlx/bridges'/(path.stem+'.wlx'))==1
            assert len(read(assets,p['id']))==p['triangles']
            report.writerow([p[k] for k in ('id','source','source_sha256','triangles','bytes','sha256',
                                            'uv_repaired')])
    print(len(masters),'masters ·',len(payloads),'payloads identical')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out',type=Path,help='New scratch directory')
    cli.add_argument('--blender',default='/Applications/Blender.app/Contents/MacOS/Blender')
    args=cli.parse_args()
    replay(args.out.resolve(),args.blender)
