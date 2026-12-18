"""Rebuild the local architecture comparison index from archived GL retakes.

Run from any working directory with the repository's build-studio captures in
place. This index refers to isolated B4 and B5 review runs. The final combined
release has a separate regression log. No resizing or postprocessing.
"""
import argparse
import csv
from hashlib import sha256
from pathlib import Path

ROOT=Path(__file__).resolve().parents[3]
STUDIO=ROOT/'build-studio'
B5=STUDIO/'arch/b5'
BEFORE=('moon hills jyroom tower lfcorner lf-end landing approach '
        'threshold_lights registered lanterns channel').split()
META=('seed spring summer autumn winter weather hour study sim_s width height msaa '
      'eye_x eye_y eye_z dir_x dir_y dir_z fov_y near far hour_from light_elapsed_s '
      'light_noon light_sunset light_night light_dawn focus_m aperture bridge_visitors '
      'evening_target snow_clearing extinction_scale sun_x sun_y sun_z').split()
RECORD=('width height weather hour study quality eye_x eye_y eye_z dir_x dir_y dir_z '
        'fov_y near far slate').split()


def captures(*folders,root=ROOT):
    frames={}
    for base in folders:
        with (base/'stations.csv').open(encoding='utf-8-sig') as f:
            for row in csv.DictReader(f):
                key=row['frame']
                if key in frames:
                    raise ValueError(f'Repeated station {key} in {base}')
                row['path']=(base/(key+'.png')).relative_to(root).as_posix()
                frames[key]=row
    return frames


def rows(stage,before,after,root=ROOT):
    if before.keys()!=after.keys():
        raise ValueError(sorted(before.keys() ^ after.keys()))
    for name in sorted(before):
        a,b=before[name],after[name]
        for key in ['quality','slate','bookmark']:
            if a[key]!=b[key]:
                raise ValueError((name,key,a[key],b[key]))
        for key in META:
            if not abs(float(a[key])-float(b[key]))<=1e-5:
                raise ValueError((name,key,a[key],b[key]))
        out={'stage':stage,'frame':name,**{k:b[k] for k in RECORD}}
        for prefix,station in (('before',a),('after',b)):
            path=root/station['path']
            if sha256(path.read_bytes()).hexdigest()!=station['sha256']:
                raise ValueError(f'Capture digest differs at {path}')
            out.update({prefix+'_'+k:station[k] for k in ('path','sha256','draws','triangles')})
        yield out


def index():
    yield from rows('B4',captures(STUDIO/'B4/before'),captures(STUDIO/'B4/after'))
    baseline=captures(*(B5/'prior'/name for name in BEFORE))
    revised=captures(*(p.parent for p in sorted((B5/'lf08/matrix/after').glob('B5-*/stations.csv'))))
    yield from rows('B5',baseline,revised)


def write(path,data):
    with path.open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=data[0],lineterminator='\n')
        writer.writeheader()
        writer.writerows(data)
    print(len(data),'verified GL pairs')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output_csv',type=Path)
    write(parser.parse_args().output_csv,list(index()))
