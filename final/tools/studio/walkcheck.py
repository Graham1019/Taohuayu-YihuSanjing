"""Validate physical travel using frame observations and the visitor's native replay log."""
import argparse,csv,hashlib,math
from pathlib import Path
from PIL import Image
from stroll import quay

def verify(folder):
    with (folder/'frames.csv').open() as f:
        frames=list(csv.DictReader(f))
    log=(folder/'run.log').read_text(encoding='utf-8')
    assert 'GL_errors=0' in log and 'Completed frames=' in log
    events=[s.split() for s in (folder/'frames.csv.events').read_text().splitlines()]
    t0=next(float(t[0]) for t in events if t[1:]==['first','loop'])
    marks={int(t[2]):float(t[0])-t0 for t in events if t[1]=='mark'}
    shots={int(t[2]):float(t[0])-t0 for t in events if t[1]=='still'}
    descriptions=quay().marks
    assert marks.keys()==shots.keys()==descriptions.keys()
    def near(t):
        return min(frames,key=lambda f:abs(float(f['start_s'])-t))
    def scalar(k,tag):return float(near(marks[tag])[k])
    def vector(k,tag):return tuple(scalar(k+'_'+j,tag) for j in 'xyz')
    assert {f['world'] for f in frames}=={'3'}
    assert all(scalar('camera_mode',tag)==2 for tag in range(202,208))
    assert .73<scalar('eye_y',206)-scalar('eye_y',202)<.84
    assert math.dist(vector('eye',206),vector('eye',202))>12
    assert math.dist(vector('dir',207),vector('dir',206))>1.
    assert all(near(marks[tag])['bookmark']=='quyuan-lotus' for tag in (208,209))
    assert all(scalar('aboard',tag)==1 for tag in (210,211))
    assert scalar('boat_m',211)-scalar('boat_m',210)>9
    assert scalar('aboard',212)==0 and near(marks[212])['bookmark']=='landing'
    # Check actual continuous walking from the first step up to the high floor.
    trail=[f for f in frames if marks[202]<=float(f['start_s'])<=marks[207]]
    def point(f):return tuple(float(f['eye_'+c]) for c in 'xyz')
    jumps=[math.dist(point(a),point(b)) for a,b in zip(trail,trail[1:])]
    assert jumps and max(jumps)<.30,max(jumps)
    rec=[]
    for tag,t in marks.items():
        row=near(t)
        src=folder/'shots'/f'{tag}.ppm'; dest=src.with_suffix('.png')
        with Image.open(src) as im:
            assert im.size==(int(row['width']),int(row['height']))
            im.save(dest,compress_level=2)
            with Image.open(dest) as q:assert im.tobytes()==q.tobytes()
        rec.append(dict(id=tag,action=descriptions[tag],event_s=round(t,5),
            exposure_end_s=round(shots[tag],5),nearest_frame=row['index'],
            **{k:row[k] for k in 'start_s eye_x eye_y eye_z dir_x dir_y dir_z camera_mode fov bookmark weather hour aboard boat_m vessel_m_s'.split()},
            png_sha256=hashlib.sha256(dest.read_bytes()).hexdigest()))
    with (folder/'walk.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,list(rec[0]));w.writeheader();w.writerows(rec)
    print(len(frames),'frames,',len(rec),'marks, distance on foot %.3f m, max step %.3f m, travelled on boat %.3f m'%(
        sum(jumps),max(jumps),scalar('boat_m',211)-scalar('boat_m',210)))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    verify(p.parse_args().folder)
