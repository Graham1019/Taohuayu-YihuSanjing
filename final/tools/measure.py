"""Collect independent windowed real-time runs. Python 3.9+ standard library only."""
import argparse
import hashlib
import json
import platform
import re
import subprocess
from pathlib import Path

root=Path(__file__).resolve().parents[2]

def matrix():
    # label, scenario, tree count, wall seconds, extra arguments
    for scenario in ('static','bloom','wind','walk','mixed'):
        yield f'{scenario}-24',scenario,24,18,[]
    for n in (16,24,32,64,128,256,512,768,1024,1280,1536,1792,2048,2304,2560):
        yield f'wide-{n}', 'wide',n,14,[]
    for n in (1024,2048):
        for scenario in ('static','bloom','wind','walk','mixed'):
            yield f'{scenario}-{n}',scenario,n,18,[]
    yield 'stream-512','wide',512,14,['--stream']
    yield 'scale-24','scale',24,23,[]
    yield 'eco-24','mixed',24,18,['--eco']
    yield 'vsync-24','mixed',24,18,['--vsync']
    yield 'cycles-24','cycles',24,70,[]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--only',help='Only run labels matched by this regular expression')
    parser.add_argument('--sha',help='Set source SHA for builds outside a checkout')
    parser.add_argument('--resume',action='store_true')
    args=parser.parse_args()
    exe=args.exe.resolve(strict=True)
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=True)
    if args.sha:
        sha=args.sha
    else:
        sha=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
        if subprocess.check_output(['git','status','--porcelain','--untracked-files=no'],cwd=root,text=True).strip():
            raise ValueError('Tracked source edits would make the SHA ambiguous')
    if not re.fullmatch('[0-9a-f]{40}',sha):raise ValueError('Expected full source SHA')
    data={'source':sha,'exe_sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),
          'platform':platform.platform(),'machine':platform.machine(),
          'targets_ms':[16.67,33.33],'warmup_s':2,'long_frame_ms':33.33,
          'matrix':[list(r) for r in matrix()]}
    record=out/'conditions.json'
    if record.exists() and json.loads(record.read_text())!=data:
        raise ValueError('Incompatible prior measurements')
    record.write_text(json.dumps(data,indent=2)+'\n')
    for label,scenario,n,seconds,options in matrix():
        if args.only and not re.fullmatch(args.only,label):continue
        logfile=out/(label+'.csv')
        console=out/(label+'.log')
        if args.resume and logfile.exists() and console.exists() and 'GL_errors=0' in console.read_text():
            print('Verified prior completion',label,flush=True)
            continue
        opts=[s for s in options if s!='--vsync']
        if '--vsync' not in options:opts+=['--no-vsync']
        cmd=[str(exe),'--case',scenario,'--trees',str(n),'--seconds',str(seconds),'--width','1920','--height','1080','--log',logfile.name]+opts
        print('Running',label,'for',seconds,'seconds',flush=True)
        with console.open('w',encoding='utf8') as f:
            f.write('CGFinalProject '+' '.join(cmd[1:])+'\n')
            f.flush()
            subprocess.run(cmd,check=True,stdout=f,stderr=subprocess.STDOUT,cwd=out,timeout=seconds+90)
        lines=console.read_text()
        if '-> framebuffer 1920x1080' not in lines or 'GL_errors=0' not in lines:
            raise ValueError('Unexpected framebuffer or render failure in '+str(console))
        print(label,lines.strip().splitlines()[-1],flush=True)

if __name__=='__main__':
    main()
