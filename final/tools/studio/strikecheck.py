"""Correlate real replay, visible pointer hits and the optional PCM trace."""
import csv,re,sys,wave,math
from pathlib import Path
import numpy as np
from PIL import Image

def check(folder):
    frames=list(csv.DictReader((folder/'frames.csv').open()))
    run=(folder/'run.log').read_text()
    events=(folder/'frames.csv.events').read_text()
    hits=list(map(int,re.findall(r'press hit (\d+) px',events)))
    rings=list(map(int,re.findall(r' bell (\d+)\n',events)))
    assert hits==[3,3,6,6,7,6,6],hits
    assert rings==[1,2,3] and 'GL_errors=0' in run and 'failed' not in run.lower(),events[-400:]
    age=np.array([float(f['bell_s']) for f in frames])
    t=np.array([float(f['start_s']) for f in frames])
    contact=.34+math.acos(-.051/.412)/math.sqrt(9.80665/3.123)
    idx=np.flatnonzero((age[:-1]<contact)&(age[1:]>=contact))+1
    assert len(idx)==3,idx
    commands=np.flatnonzero(age[1:]<age[:-1])+1
    assert len(commands)==3,commands
    seconds=t[idx]-(age[idx]-contact)
    points=['beam','shell','F']
    rows=[dict(input=name,first_frame=int(k),hit_s=round(float(v),6),
        input_s=round(t[q]-age[q],6),clock_error_s=round(t[k]-t[q]-age[k]+age[q],6))
        for name,k,v,q in zip(points,idx,seconds,commands)]
    wav=folder/'stroke.wav'
    if wav.exists():
        with wave.open(str(wav)) as w:
            rate=w.getframerate()
            assert w.getnchannels()==2 and w.getsampwidth()==2 and rate==48000
            data=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float).reshape(-1,2)/32768
        assert abs(len(data)/rate-t[-1])<.1 and abs(data).max()<1.
        def modes(start):
            x=data[round(start*rate):round((start+.217)*rate)].mean(1)
            f=np.abs(np.fft.rfft(x*np.hanning(len(x)),rate))*4/len(x)
            return f[79],f[157],int(np.argmax(f[60:500])+60)
        for r,hit in zip(rows,seconds):
            x0,y0,_=modes(hit-.33)
            x,y,hz=modes(hit+.035)
            r.update(baseline79=round(x0,5),strike79=round(x,5),baseline157=round(y0,5),strike157=round(y,5),peak_hz=hz)
            assert 77<=hz<=81 and x>x0*2.1 and y>y0*3.2,r
    for i in range(301,308):
        p=folder/'shots'/f'{i}.ppm'
        with Image.open(p) as im:im.save(p.with_suffix('.png'),compress_level=2)
    with open(folder/'contacts.csv','w',encoding='utf-8-sig') as output:
        writer=csv.DictWriter(output,list(rows[0])); writer.writeheader();writer.writerows(rows)
    print(len(frames),'frames, hit sequence',hits,'audio checked',wav.exists(),'contacts',seconds)
if __name__=='__main__':check(Path(sys.argv[1]))
