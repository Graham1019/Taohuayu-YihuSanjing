"""Validate one controlled second UV unwrap without changing any engine asset."""
import argparse,csv,json
from pathlib import Path
import numpy as np
from PIL import Image
from captures import MATCH,manifest
from verify import read


def compare_uv(before,after,out):
    def values(path):
        with np.load(path) as file:
            return json.loads(str(file['meta']))['objects'],file['loops'].astype('d')
    report=[]
    for file in sorted((after/'wlx/bridges').glob('*.wlx')):
        prev,a=values(before/'wlx/bridges'/file.name)
        now,b=values(file)
        # Expanded loops retain ordering even if seams share a different
        # number of vertices. Check positions, normals and material fields.
        assert np.array_equal(a[:,:6],b[:,:6]),file
        assert np.array_equal(a[:,8:13],b[:,8:13]),file
        assert len(prev)==len(now)
        read(after/'assets','bridges/'+file.stem)
        i=0
        for seed,current in zip(prev,now):
            assert seed['triangles']==current['triangles'] and seed['name']==current['name']
            n=i+3*current['triangles']
            diff=abs(a[i:n,6:8]-b[i:n,6:8]).reshape(-1,3,2).max(axis=(1,2))
            if seed['modifiers']!=current['modifiers']:
                assert current['modifiers']==seed['modifiers']+['NODES']
                facets=b[i:n,:3].reshape(-1,3,3)
                area=.5*np.linalg.norm(np.cross(facets[:,1]-facets[:,0],
                                                facets[:,2]-facets[:,0]),axis=1)
                # More than 5 mm of UV usually indicates an axis change
                # on the narrow bevel. Report the largest affected face.
                changed=area[diff>.005]
                assert changed.max(initial=0.)<.020,(file,seed['name'],changed.max())
                report.append(dict(asset=file.stem,object=seed['name'],triangles=len(area),
                    change_over_5mm=len(changed),total_area_m2=round(area.sum(),7),
                    changed_area_m2=round(changed.sum(),7),largest_changed_m2=round(changed.max(initial=0.),7)))
            else:
                assert diff.max()<5.e-6,(file,seed['name'],diff.max())
            i=n
    save(report,out/'uv-objects.csv')


def save(rows,file):
    with file.open('w',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
    print(file.name,len(rows))


def frames(before,after,out):
    pre,post=manifest([before]),manifest([after])
    assert set(pre)==set(post)
    report=[]
    for key in sorted(pre):
        for field in [*MATCH,'binary','draws','triangles']:
            assert pre[key][field]==post[key][field],(key,field)
        def pixels(root):
            with Image.open(root/(key+'.png')) as im:
                return np.asarray(im.convert('RGB'),dtype='i2')
        delta=abs(pixels(before)-pixels(after))
        peaks=delta.max(axis=2)
        report.append(dict(frame=key,pixels=peaks.size,count=int(np.sum(peaks!=0)),
             over8=int(np.sum(peaks>8)),max_rgb=int(peaks.max()),mean_rgb=round(delta.mean(),7),
             before=pre[key]['sha256'],after=post[key]['sha256']))
    save(report,out/'uv-frames.csv')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for option in ('prior','candidate','before','after','out'):
        p.add_argument('--'+option,required=True,type=Path)
    args=p.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    compare_uv(args.prior,args.candidate,args.out)
    frames(args.before,args.after,args.out)
