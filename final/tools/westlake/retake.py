"""Check exact-size negatives during the bell pull and on a slope.
Usage: python3 retake.py --exe path/to/CGFinalProject --out new-directory
Requires Pillow. No WAV playback, window display, GPU sharing or network.
"""
import argparse,array,csv,hashlib,json,math,subprocess,sys,wave
from pathlib import Path
from PIL import Image

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True)
    parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args()
    exe=args.exe.resolve()
    root=args.out.resolve()
    root.mkdir(parents=True,exist_ok=False)
    def run(prefix,script,*cmd):
        name=prefix+'.txt'
        (root/name).write_text(script,encoding='ascii')
        with (root/(prefix+'.log')).open('wb') as stream:
            subprocess.run([exe,'--hidden','--no-vsync','--clean','--replay',name,'--log',prefix+'.csv',*cmd],
                cwd=root,check=True,stdout=stream,stderr=subprocess.STDOUT,timeout=36)
        assert 'GL_errors=0' in (root/(prefix+'.log')).read_text()
        with (root/(prefix+'.csv')).open() as f:return list(csv.DictReader(f))
    def evidence(a,b):
        with Image.open(a) as x,Image.open(b) as y:
            assert x.size==y.size==(1281,721),(x.size,y.size)
            rgb1,rgb2=x.convert('RGB').tobytes(),y.convert('RGB').tobytes()
            changed=sum(a!=b for a,b in zip(rgb1,rgb2))
            if changed:raise ValueError(f'{a.name}: {changed} RGB values changed, largest difference {max(abs(a-b) for a,b in zip(rgb1,rgb2))}')
            return hashlib.sha256(rgb1).hexdigest()
    def key(t,n,hold=.051):
        return f'{t:.3f} key {n} 1\n{t+hold:.3f} key {n} 0\n'
    base=['--width','1281','--height','721','--capture','last.ppm']
    run('pull',key(.22,70)+key(.68,88),*base,'--lake','jingci-strike','--at','1.27','--album','bell')
    raw=next((root/'bell').glob('*.json'))
    negative=json.loads(raw.read_text(encoding='utf-8'))
    t=negative['bell_age_s']
    assert .04<t<1.28
    r=run('strike',key(1,32),'--restore',raw,'--capture','pull.ppm','--at','.72','--wave','contact.wav','--seconds','3.03')
    h=evidence(raw.with_suffix('.png'),root/'pull.ppm')
    contact=next(x for x in r if float(x['bell_s'])>=1.297)
    hit=float(contact['start_s'])
    assert 1.0<hit<2.4
    assert max(int(x['sound_events']) for x in r if float(x['start_s'])<hit-.08)==0
    assert max(int(x['sound_events']) for x in r)==1
    with wave.open(str(root/'contact.wav'),'rb') as f:
        assert f.getnchannels()==2 and f.getsampwidth()==2 and f.getframerate()==48000
        a=array.array('h',f.readframes(f.getnframes()))
        if sys.byteorder=='big':a.byteswap()
        def rms(t,d):
            y=a[round(96000*t):round(96000*(t+d))]
            return math.sqrt(sum(x*x for x in y)/len(y))/32768
        pause,before,after=rms(.07,.85),rms(hit-.24,.19),rms(hit+.07,.31)
    assert pause==0 and after>2.5*before and after>.01,(pause,before,after)
    result=dict(revision=negative['revision'],bin_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),
        pixel_extent=[1281,721],exposure_s=t,first_impact_s=hit,events=1,paused_rms=pause,
        pre_impact_rms=before,post_impact_rms=after,identical_bell_rgb_sha256=h)
    # Keep an actual exposure during a step, using no edits to the saved JSON.
    sequence=key(.03,74)+key(.16,340,6.8)+key(.17,87,6.77)
    keys=[key(x,88) for x in [2.39,3.91,4.75,5.45,6.43]]
    sequence=''.join(sorted((sequence+''.join(keys)).splitlines(keepends=True),key=lambda s:float(s.split()[0])))
    run('climb',sequence,'--width','1281','--height','721','--lake','sudi','--capture','climbed.ppm','--album','bridge','--at','7.04')
    picks=[]
    for p in (root/'bridge').glob('*.json'):
        x=json.loads(p.read_text(encoding='utf-8'))
        assert x['walking']
        picks.append((abs(x['eye_m'][1]-x['foot_height']-1.57),p))
    delta,step=max(picks)
    assert delta>.001,delta
    rows=run('freeze','','--restore',step,'--at','.82','--capture','step.ppm')
    assert all(x['paused']=='1' for x in rows)
    assert len({x['eye_y'] for x in rows})==1
    result.update(step_error_at_save_m=delta,paused_frames=len(rows),identical_step_rgb_sha256=evidence(step.with_suffix('.png'),root/'step.ppm'))
    text=json.dumps(result,indent=2)
    print(text)
    (root/'results.json').write_text(text+'\n')
if __name__=='__main__':main()
