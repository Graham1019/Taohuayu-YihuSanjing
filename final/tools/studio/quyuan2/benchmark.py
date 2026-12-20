"""A/B the release viewers without compiling measurement code into either one.

Both processes restore the same photo profile and unpause the wind. Initial
reference postcards and measurement logs are separate processes. Timing
never uses --survey, movie recording, snapshots or query redraws.
"""
import argparse
import json
import math
from pathlib import Path
import subprocess
import sys
import time

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
import retake
sys.path.insert(0,str(here.parents[1]/'westlake'))
from sample import digest,track
from measurements import read,collect,table


def write_json(path,values):
    # The native photographic negative reader takes one property per line.
    path.write_text('{\n'+',\n'.join('  '+json.dumps(k)+': '+json.dumps(v,ensure_ascii=False,allow_nan=False)
                                   for k,v in values.items())+'\n}\n',encoding='utf8')


def launch(exe,folder,args):
    env=retake.viewer_env()
    with (folder/'console.txt').open('wb') as out:
        rc=subprocess.run([exe,*args],cwd=folder,stdout=out,stderr=subprocess.STDOUT,env=env,timeout=300)
    log=(folder/'console.txt').read_text(encoding='utf8')
    if rc.returncode or 'GL_errors=0' not in log or 'daylight blocks 149/149' not in log:
        raise RuntimeError(log[-950:])


def starter(exe,folder):
    folder.mkdir()
    (folder/'save.txt').write_text(track((.36,'X')))
    launch(exe,folder,['--hidden','--silent','--no-vsync','--lake','quyuan-walk','--album','negative',
                       '--seconds','1.6','--width','1920','--height','1080','--season','2','--weather','0',
                       '--hour','0','--replay','save.txt'])
    photo,=(folder/'negative').glob('*.json')
    return json.loads(photo.read_text(encoding='utf8'))


def pose(stations,name,starter,quality):
    row=next(v for v in stations if v['frame']==name)
    assert (row['weather'],row['hour'],row['study'])==('0','0','0')
    eye=[float(row['eye_'+i]) for i in 'xyz']
    direction=[float(row['dir_'+i]) for i in 'xyz']
    lens=[math.atan2(direction[0],-direction[2]),math.asin(direction[1])]
    weights=[float(row[x]) for x in ('spring','summer','autumn','winter')]
    assert max(weights)==1 and sum(weights)==1
    t=float(row['sim_s'])
    return dict(starter,size=[1920,1080],samples=4 if quality=='art' else 0,eco=quality=='eco',
                eye_m=eye,forward=direction,lens_radians=lens,vertical_fov_degrees=float(row['fov_y']),
                plate_fov_degrees=float(row['fov_y']),focus_m=0,aperture=0,bridge_visitors=False,
                WGS84_lon_lat=[float(row['longitude']),float(row['latitude'])],season_target=weights.index(1),
                season_from=weights,season_weights=weights,season_progress=1,time_s=t,
                advection_m=[0,0,t*starter['mean_wind_m_s']],last_bookmark='quyuan-walk')


def measure(exe,folder,key,quality,setting,params):
    folder.mkdir()
    # The course collector reserves row-* for a 529 m rowing journey.
    # A stationary view such as row-over must still pass its frame checks.
    name='station-'+folder.name
    write_json(folder/'camera.json',params)
    (folder/'play.txt').write_text(track((.2,32)))
    args=['--restore','camera.json','--hidden','--no-vsync','--seconds',str(setting.seconds),
          '--replay','play.txt','--log','frames.csv','--wave','sink.wav']
    start=time.time()
    launch(exe,folder,args)
    settings=dict(line.split('=',1) for line in (folder/'frames.csv.txt').read_text().splitlines() if '=' in line)
    wave=folder/'sink.wav'
    assert settings['recording']=='0' and settings['vsync_requested']=='0'
    assert settings['profile_restored']=='1'
    assert wave.stat().st_size>setting.seconds*178000
    frames=read(folder/'frames.csv')
    tol=.002
    if (float(frames[-1]['sim_s'])-float(frames[0]['sim_s']))<setting.seconds*.65:
        raise ValueError('Wind did not run')
    for r in frames:
        for axis,p,d in zip('xyz',params['eye_m'],params['forward']):
            if abs(float(r['eye_'+axis])-p)>tol or abs(float(r['dir_'+axis])-d)>tol:
                raise ValueError('Camera moved')
        assert abs(float(r['fov'])-params['vertical_fov_degrees'])<tol
    meta=dict(test=name,caption=key,seconds=setting.seconds,skip=setting.skip,world=3,binary=exe.name,arguments=args,
              source=settings['revision'],sha256=digest(exe),started=time.strftime('%Y-%m-%dT%H:%M:%S%z',time.localtime(start)),
              process_seconds=time.time()-start,pcm_bytes=wave.stat().st_size,settings=settings,profile=digest(folder/'camera.json'))
    write_json(folder/'run.json',meta)
    wave.unlink()
    return meta


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    for arg in ('base','candidate','stations','output'):
        cli.add_argument(arg,type=Path)
    cli.add_argument('--seconds',type=float,default=16.)
    cli.add_argument('--skip',type=float,default=2.)
    cli.add_argument('--qualities',nargs='+',choices=('art','eco'),default=['art','eco'])
    cli.add_argument('--keys',nargs='+',default=['K1A1566','side','back','frond','blade-top','root',
                                                'quyuan-walk','handle','step','tile'])
    cli.add_argument('--repeat',type=int,default=1)
    cli.add_argument('--resume',action='store_true')
    cli.add_argument('--inventory-only',action='store_true',
                     help='Query GL stores under matching profiles instead of timing frames')
    a=cli.parse_args()
    stations=read(a.stations)
    out=a.output.resolve()
    out.mkdir(parents=True,exist_ok=a.resume)
    neg=out/'starter'
    if a.resume and (neg/'negative').exists():
        master=json.loads(next((neg/'negative').glob('*.json')).read_text())
    else:
        master=starter(a.base.resolve(),neg)
    rows=[]
    if a.inventory_only:
        from inventory import capture
        for key in a.keys:
            for quality in a.qualities:
                profile=out/f'{key}-{quality}.json'
                write_json(profile,pose(stations,key,master,quality))
                for label,exe in [('base',a.base),('new',a.candidate)]:
                    sizes=capture(exe.resolve(),out/label,key,0,0,quality,profile)
                    rows.append(dict(version=label,profile=digest(profile),**sizes))
        table(out/'inventory.csv',rows)
        return
    for round_id in range(a.repeat):
        for i,key in enumerate(a.keys):
            for j,quality in enumerate(a.qualities):
                params=pose(stations,key,master,quality)
                order=[('base',a.base.resolve()),('new',a.candidate.resolve())]
                start=len(rows)
                if (i+j+round_id)%2:order.reverse()
                for label,exe in order:
                    folder=out/f'{key}-{quality}-{round_id+1}-{label}'
                    record=folder/'run.json'
                    if a.resume and record.exists():
                        meta=json.loads(record.read_text())
                        if meta['test']!='station-'+folder.name:
                            raise ValueError(f'Incompatible earlier survey directory {folder}')
                        assert meta['sha256']==digest(exe) and meta['seconds']==a.seconds and meta['skip']==a.skip
                        assert json.loads((folder/'camera.json').read_text())==params
                    else:
                        meta=measure(exe,folder,key,quality,a,params)
                    summary=collect(folder)[0]
                    assert summary['quality']==('full' if quality=='art' else 'eco')
                    rows.append(dict(view=key,mode=quality,version=label,iteration=round_id+1,profile=meta['profile'],**summary))
                    print(folder.name,summary['samples'],'frames, p95 %.3f ms, valid GPU samples'%summary['p95_ms'],
                          summary['gpu_ms_samples'],flush=True)
                assert rows[start]['profile']==rows[start+1]['profile']
                table(out/'results.csv',rows)

if __name__=='__main__':
    main()
