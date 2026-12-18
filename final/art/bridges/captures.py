"""Compare survey frame manifests and detail submissions. Reads only the GL results.

Usage: python3 captures.py --before pre refs_pre --after v06/gl --control v06/distance
All hashes refer to original PNGs. The two input binaries must be kept separately.
The projection control must come from the *same* binary as --after.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import sys


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def rows(path):
    return list(csv.DictReader(path.read_text(encoding='utf-8-sig').splitlines()))


def traces(root, layers):
    """One diagnostic block at startup and one per slate entry."""
    out = {}
    for batch in root.glob('*x*-*'):
        if not batch.is_dir():
            continue
        log = (batch/'survey.log').read_text()
        assert 'GL_errors=0' in log, batch
        if not layers:
            continue
        frames = rows(batch/'stations.csv')
        for span,n in [('east',4),('west',3)]:
            data = [dict(s.split('=',1) for s in line.split()[2:]) for line in log.splitlines()
                    if line.startswith('detail qy.'+span+' ')]
            assert len(data)==(len(frames)+1)*n, (batch,span,len(data))
            for index,row in enumerate(frames,1):
                run = data[index*n:(index+1)*n]
                assert all(float(a['far'])>float(b['far']) for a,b in zip(run,run[1:]))
                out[row['frame'],span]=run
    return out


def manifest(roots):
    frames = {}
    for path in roots:
        for row in rows(path/'stations.csv'):
            key = row['frame']
            assert digest(path/(key+'.png'))==row['sha256'],key
            assert row['bridge_visitors']=='0'
            assert key not in frames,key
            frames[key]=row
    assert len({r['binary'] for r in frames.values()})==1
    return frames


MATCH = '''slate seed spring summer autumn winter weather hour study sim_s width height
    msaa quality eye_x eye_y eye_z dir_x dir_y dir_z fov_y near far hour_from light_elapsed_s
    light_noon light_sunset light_night light_dawn focus_m aperture bridge_visitors
    evening_target snow_clearing extinction_scale sun_x sun_y sun_z'''.split()


def report(args):
    before, after = manifest(args.before), manifest([args.after])
    reference = manifest([args.control])
    full, old = traces(args.after,True), traces(args.control,True)
    for d in args.before:
        traces(d,False)
    assert set(reference) <= set(after) == set(before)
    assert {'K1A1575','K1A1558','K1A1566','T02','O02'}<=set(reference)
    for key, post in after.items():
        pre=before[key]
        ctrl=reference.get(key)
        assert post['binary']!=pre['binary']
        if ctrl:
            assert ctrl['binary']==post['binary']
        for col in MATCH:
            assert pre[col]==post[col], (key,col,pre[col],post[col])
            if ctrl:
                assert ctrl[col]==post[col], (key,col,ctrl[col],post[col])
        def mask(layers):
            return ''.join(item['submitted'] for item in layers)
        entry={'view':key, 'resolution':post['width']+'x'+post['height'],
               'draws_before':pre['draws'],'draws_after':post['draws'],
               'triangles_before':pre['triangles'],'triangles_after':post['triangles']}
        for span in ('east','west'):
            live=full[key,span]
            entry[span+'_only_distance']=mask(old[key,span]) if ctrl else ''
            entry[span+'_lens']=mask(live)
            entry[span+'_triangles']=sum(int(t['triangles']) for t in live if int(t['submitted']))
        if key=='K1A1575':
            assert entry['east_lens']=='1111' and entry['east_only_distance']=='1100'
        if key=='K1A1558':
            assert entry['west_lens']=='111' and entry['east_lens'][:3]=='111'
        entry.update(before_sha256=pre['sha256'],after_sha256=post['sha256'],
                     control_sha256=ctrl['sha256'] if ctrl else '')
        yield entry


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--before',nargs='+',type=Path,required=True)
    p.add_argument('--after',type=Path,required=True)
    p.add_argument('--control',type=Path,required=True)
    data=list(report(p.parse_args()))
    out=csv.DictWriter(sys.stdout,fieldnames=list(data[0]),lineterminator='\n')
    out.writeheader()
    out.writerows(data)
