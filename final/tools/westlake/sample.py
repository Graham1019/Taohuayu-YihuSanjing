"""One process per measurement, repository or source-archive build. Python 3.9+.
No still capture, marker or movie readbacks. WAV is the headless PCM sink.
"""
from pathlib import Path
import argparse, csv, hashlib, json, subprocess, time

SCRIPTS = Path(__file__).resolve().parent

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def track(*events):
    actions=[]
    for t,action,*args in events:
        if action=='click':
            actions.extend([(t-.09,'move',*args),(t,'button',0,1),(t+.09,'button',0,0)])
        elif action=='move':
            actions.append((t,action,*args))
        else:
            key=ord(action) if isinstance(action,str) else action
            actions.extend([(t,'key',key,1),(t+(args[0] if args else .044),'key',key,0)])
    return ''.join(f"{t:.4f} {action} {a} {b}\n" for t,action,a,b in sorted(actions))

def matrix(paced=False):
    # title, label, duration, discards (wall time), args, raw events, expected place
    island=(.56,'click',.375,.5)
    for name,key,sec,cut,script,zone in (('islet','桃花屿',26,2,'',0),('grove','桃花林',28,4,track(island),1)):
        for step,build in enumerate(('base','release','release','base')):
            yield (f'ab-{name}-{step+1}-{build}',key,sec,cut,'',script,zone)
    route=track((.35,'Y'),(.57,'click',.56,.5),(3.49,'click',.572,.706),
                (6.48,'click',.56,.5),(9.43,'click',.572,.706),
                (12.45,'click',.56,.5),(15.54,'click',.572,.706))
    # Match the historical 延后回程 probe. The first click is unchanged.
    # Report the actual event timings, including cold preparation. Schedule the
    # next press after opening, since buttons during the wipe are ignored.
    if paced:
        route=track((.35,'Y'),(.57,'click',.56,.5),(10.6,'click',.572,.706),
                    (14.2,'click',.56,.5),(17.8,'click',.572,.706),
                    (21.4,'click',.56,.5),(25.0,'click',.572,.706))
    for quality in ('art','eco'):
        yield ('door-'+quality,'冷、热入湖与回屿'+('（延后回程）' if paced else ''),29.2 if paced else 18.59,0,'--eco' if quality=='eco' else '',route,None)
    move=track((.47,298))
    walk=track((.22,'J'),(.86,340,26.4),(.89,'W',26.3))
    # Start at 409m above the north shore, fly south to near water level.
    # Navigate without any bookmark or scene change during these intervals.
    flight=track((.52,'W',15.86),(17.08,'S',14.64))
    sail=track((.38,340,94.7),(.47,'W',94.5),(96.2,'G'))
    scenes=[
        ('overview','湖山全景',26,'lake',2,0,0,''),
        ('shore','长桥望雷峰',27,'leifeng',2,0,1,move),
        ('tower','夕照近塔',27,'leifeng-roof',2,0,1,move),
        ('dyke','苏堤步行',28,'sudi-walk',0,0,3,walk),
        ('lotus','荷池贴水',27,'quyuan-lotus',1,0,0,move),
        ('shoal','池边观鱼',27,'huagang-fish',2,0,0,track((.49,298),(14.3,'click',.52,.54),(19.4,'click',.393,.604))),
        ('rain','平湖雨夜',27,'pinghu-rain',2,1,2,move),
        ('snow','断桥飞雪',27,'duanqiao',3,3,0,move),
        ('mist','双峰晨雾',27,'shuangfeng',0,2,3,move),
        ('fret','月波亭花窗',27,'pinghu-fret',2,0,0,move),
        ('cross','自由飞越湖区',33,'lake',2,0,0,flight),
        ('row','全程行舟靠岸',98,'boat',2,0,1,sail),
        ('tour','十景连续换景',42,'tea',2,0,0,(SCRIPTS/'ten.txt').read_text()),
        ('bird','三潭随鹭',30,'santan',2,0,1,track((.28,299))),
    ]
    for i,(name,label,sec,view,season,sky,hour,script) in enumerate(scenes):
        cmd=f'--lake {view} --season {season} --weather {sky} --hour {hour}'
        for quality in (('art','eco') if i%2==0 else ('eco','art')):
            yield (name+'-'+quality,label,sec,0 if name=='tour' else 1.0,cmd+(' --eco' if quality=='eco' else ''),script,3)
    for name,label,sec,view,season,sky,hour,script in scenes:
        if name in ('rain','lotus','dyke','cross'):
            yield ('parts-'+name,label+'分段',22,1.0,f'--lake {view} --season {season} --weather {sky} --hour {hour} --passes',script,3)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--exe',type=Path,required=True)
    ap.add_argument('--base',type=Path)
    ap.add_argument('--base-revision',help='optional identity check for the baseline executable')
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--revision',required=True)
    ap.add_argument('--only',nargs='+',default=[])
    ap.add_argument('--resume',action='store_true')
    ap.add_argument('--paced',action='store_true',help='Use the archived 29.2s door route, all other routes unchanged')
    a=ap.parse_args()
    a.out=a.out.resolve()
    a.out.mkdir(exist_ok=True,parents=True)
    print('Captures in',a.out,flush=True)
    plan=list(matrix(True) if a.paced else matrix())
    if a.only:
        unknown=set(a.only)-{r[0] for r in plan}
        if unknown:ap.error(f'unknown profile {unknown}')
    for i,(name,label,sec,cut,cmd,script,expected) in enumerate(plan):
        if a.only and name not in a.only:continue
        if name.startswith('ab-') and not a.base:continue
        isbase=name.endswith('-base')
        program=(a.base if isbase else a.exe).resolve()
        d=a.out/name
        record=d/'run.json'
        if a.resume and record.exists():
            meta=json.loads(record.read_text(encoding='utf-8'))
            if meta['sha256']!=digest(program):raise RuntimeError(f'Binary mismatch at {name}')
            previous=(d/'track.txt').read_text(encoding='utf8') if (d/'track.txt').is_file() else ''
            if previous!=script or sec!=meta['seconds']:
                raise RuntimeError(f'Input route mismatch at {name}')
            continue
        d.mkdir(exist_ok=False)
        args=['--hidden','--no-vsync','--width','1920','--height','1080','--seconds',str(sec),
              '--log','frames.csv','--wave','headless.wav',*cmd.split()]
        if script:
            (d/'track.txt').write_text(script,encoding='utf8')
            args+=['--replay','track.txt']
        print(f'[{i+1}/{len(plan)}] {name} {sec}s',time.strftime('%H:%M:%S'),flush=True)
        begun=time.time()
        with (d/'console.txt').open('wb') as out:
            result=subprocess.run([str(program),*args],cwd=d,stdout=out,stderr=subprocess.STDOUT,timeout=sec+160)
        console=(d/'console.txt').read_text(encoding='utf-8')
        if result.returncode or 'GL_errors=0' not in console:raise RuntimeError(console[-800:])
        wave=d/'headless.wav'
        assert wave.stat().st_size>sec*178000, 'missing PCM'
        settings=dict(l.split('=',1) for l in (d/'frames.csv.txt').read_text().splitlines() if '=' in l)
        with (d/'frames.csv').open('r',encoding='utf-8') as f:
            size={(r['width'],r['height']) for r in csv.DictReader(f)}
        assert size=={('1920','1080')},size
        assert settings['recording']=='0' and settings['vsync_requested']=='0'
        expected_revision=a.base_revision if isbase else a.revision
        if expected_revision and expected_revision!=settings['revision']:
            raise RuntimeError(f"{name} expected {expected_revision}, launched {settings['revision']}")
        meta=dict(test=name,caption=label,seconds=sec,skip=cut,world=expected,binary=program.name,arguments=args,
                  source=settings['revision'],
                  sha256=digest(program),started=time.strftime('%Y-%m-%dT%H:%M:%S%z',time.localtime(begun)),
                  process_seconds=time.time()-begun,pcm_bytes=wave.stat().st_size,settings=settings)
        wave.unlink()  # Temporary local sink from this new directory only
        record.write_text(json.dumps(meta,indent=2,ensure_ascii=False)+'\n',encoding='utf8')
    print('Measurements finished.',flush=True)

if __name__=='__main__':main()
