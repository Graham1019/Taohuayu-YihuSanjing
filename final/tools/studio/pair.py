"""Check same-capture conditions and SHA-preserving lossless station pairs."""
from pathlib import Path
from retake import read,save,sha
import argparse

# All listed fields are exported by the running application. Leave geometry
# totals, allocation sizes and resulting pixel colours free to change.
flags='frame bookmark quality seed weather hour study width height msaa shadow_size reflection_width reflection_height hour_from bridge_visitors'.split()
scalars=('spring summer autumn winter sim_s eye_x eye_y eye_z longitude latitude dir_x dir_y dir_z '
         'fov_y near far light_elapsed_s light_noon light_sunset light_night light_dawn focus_m aperture '
         'evening_target snow_clearing extinction_scale sun_x sun_y sun_z').split()
def index(folder):
    rows=read(folder/'stations.csv')
    d={x['frame']:x for x in rows}
    assert len(d)==len(rows)
    return d
def audit(a,b,contents=True):
    left,right=index(a),index(b)
    assert left.keys()==right.keys(),set(left)^set(right)
    result=[]
    for label,l in left.items():
        r=right[label]
        assert all(l[k]==r[k] for k in flags),(label,[(k,l[k],r[k]) for k in flags if l[k]!=r[k]])
        errors={k:abs(float(l[k])-float(r[k])) for k in scalars}
        assert all(e<=1e-5 for e in errors.values()),(label,errors)
        if 'slate' in l:assert l['slate']==r['slate'],label
        if contents:
            for folder,s in [(a,l),(b,r)]:
                assert s['sha256']==sha(folder/(label+'.png')),(folder,label)
        result.append(dict(frame=label,width=l['width'],height=l['height'],seed=l['seed'],
            hour=l['hour'],weather=l['weather'],study=l['study'],sim_s=l['sim_s'],
            fov_y=l['fov_y'],max_parameter_delta=max(errors.values()),
            before_sha256=l['sha256'],after_sha256=r['sha256'],
            before_triangles=l['triangles'],after_triangles=r['triangles'],
            before_draws=l['draws'],after_draws=r['draws']))
    return result
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('before',type=Path);p.add_argument('after',type=Path);p.add_argument('table',type=Path)
    a=p.parse_args()
    data=audit(a.before,a.after)
    a.table.parent.mkdir(parents=True,exist_ok=True)
    save(a.table,data)
    print('verified',len(data),'pairs',len(flags)+len(scalars),'fields, max numeric delta',
          max(x['max_parameter_delta'] for x in data))
