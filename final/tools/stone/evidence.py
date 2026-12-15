"""Evaluate the saved runtime triangles. No lettering, font contours, SDF or
analytic V profile is evaluated here. Recover depths from measured Z versus
the dressed face. The CSV rows are actual edge intersections.
"""
import csv
from pathlib import Path
import struct
import hashlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'docs'/'stone'
OUT.mkdir(parents=True,exist_ok=True)
source=(ROOT/'assets'/'stone'/'spring.stone').read_bytes()
magic,n,k,_=struct.unpack('<8sIII',source[:20])
assert magic==b'GROVEST1' and len(source)==20+n*16+k*4
points=np.frombuffer(source,dtype='<f4',count=n*4,offset=20).reshape(-1,4).astype(float)
# Check all cut positions against their actual surface displacement before
# using the stored field. The uncut face has millimetre-scale undulations.
carved=points[:,3]>0
x,y,z,d=points[carved].T
z0=.398+.0017*np.sin(8*y+5*x)+.0012*np.sin(14*x-6*y)+.0005*np.sin(39*x+18*y)
assert np.max(np.abs(z0-z-d))<1.e-6
# Use the displacement recovered from geometry rather than the pigment input.
points[carved,3]=z0-z
triangles=np.frombuffer(source,dtype='<u4',count=k,offset=20+n*16).reshape(-1,3)
Y=1.617
X0=-.2
X1=.2
EM=.679
CENTERS=[(-.047,2.32),(-.04,1.60),(-.047,.88)]
slate='#223943'
gray='#4a636a'
teal='#126e73'
red='#a63835'
grid='#d3dfdf'
paper='#ffffff'
palette=np.array([[245,245,240],[251,213,171],[234,135,90],[194,67,49],[111,25,39]],float)
face='/System/Library/Fonts/Hiragino Sans GB.ttc'
def font(s):
    if Path(face).exists():
        return ImageFont.truetype(face,s)
    return ImageFont.load_default(size=s)

def ramp(values):
    t=np.clip(values/.028*4,0,4)
    i=np.minimum(t.astype(int),3)
    return np.uint8(palette[i]+(palette[i+1]-palette[i])*(t-i)[...,None])

def raster(cx,cy,extent=EM,n=1100):
    """Piecewise linear depth using actual face connectivity. Sample at centres."""
    x0,y1=cx-extent/2,cy+extent/2
    a=points[triangles]
    active=((a[:,:,3].max(axis=1)>0)&(a[:,:,1].max(axis=1)>y1-extent)
            &(a[:,:,1].min(axis=1)<y1))
    a=a[active].copy()
    a[:,:,0]=(a[:,:,0]-x0)*n/extent-.5
    a[:,:,1]=(y1-a[:,:,1])*n/extent-.5
    result=np.zeros((n,n))
    for p,q,r in a:
        i0=max(0,int(np.ceil(min(p[0],q[0],r[0]))))
        i1=min(n,int(np.floor(max(p[0],q[0],r[0])))+1)
        j0=max(0,int(np.ceil(min(p[1],q[1],r[1]))))
        j1=min(n,int(np.floor(max(p[1],q[1],r[1])))+1)
        if i1<=i0 or j1<=j0: continue
        dx,dy=np.arange(i0,i1)[None,:]-p[0],np.arange(j0,j1)[:,None]-p[1]
        u=q-p
        v=r-p
        determinant=u[0]*v[1]-v[0]*u[1]
        b=(dx*v[1]-dy*v[0])/determinant
        c=(dy*u[0]-dx*u[1])/determinant
        inside=(b>=0)&(c>=0)&(b+c<=1)
        result[j0:j1,i0:i1][inside]=(p[3]+b*u[3]+c*v[3])[inside]
    return result

def section():
    """Intersect every relevant indexed edge with y=Y, in object space."""
    hot=(points[triangles,1].max(axis=1)>Y)&(points[triangles,1].min(axis=1)<Y)
    tri=triangles[hot]
    edges=np.sort(np.vstack([tri[:,[i,(i+1)%3]] for i in range(3)]),axis=1)
    ids=np.unique(edges,axis=0)
    a,b=points[ids].transpose(1,0,2)
    ok=(a[:,1]-Y)*(b[:,1]-Y)<0
    a,b=a[ok],b[ok]
    hits=a+(b-a)*((Y-a[:,1])/(b[:,1]-a[:,1]))[:,None]
    profile=hits[(hits[:,2]>.3)&(hits[:,0]>=X0)&(hits[:,0]<=X1)]
    return profile[np.argsort(profile[:,0])]

def depth_plot():
    im=Image.new('RGB',(2400,962),paper)
    d=ImageDraw.Draw(im)
    side=720
    for i,(cx,cy) in enumerate(CENTERS):
        x=60+i*780
        a=raster(cx,cy)
        panel=Image.fromarray(ramp(a)).resize((side,side),Image.Resampling.LANCZOS)
        im.paste(panel,(x,24))
        print('depth panel',i,'peak mm',round(a.max()*1000,4))
        if i==1:
            y=24+round(side*(.5-(Y-cy)/EM))
            x0=x+round(side*(.5+(X0-cx)/EM))
            x1=x+round(side*(.5+(X1-cx)/EM))
            for j in range(x0,x1,28):
                d.line((j,y,min(x1,j+15),y),fill=teal,width=5)
            for k,j in enumerate([x0,x1]):
                d.ellipse((j-9,y-9,j+9,y+9),fill=teal,outline='white',width=2)
                xx=j+(-30 if not k else 32)
                d.ellipse((xx-27,y-27,xx+27,y+27),fill=paper)
                d.text((xx,y-1),'AB'[k],fill=teal,font=font(34),anchor='mm')
    strip=Image.fromarray(ramp(np.linspace(0,.028,1441)[None,:])).resize((1441,36))
    im.paste(strip,(483,819))
    for i in range(5):
        x=483+i*360
        d.line((x,858,x,875),fill=gray,width=3)
        d.text((x,908),str(i*7),font=font(41),fill=slate,anchor='mm')
    label='槽深  d' if Path(face).exists() else 'Depth  d'
    d.text((410,834),label,font=font(43),fill=slate,anchor='rm')
    d.text((1985,836),'mm',font=font(41),fill=gray,anchor='lm')
    im.save(OUT/'depth.png')

def profile_plot(track):
    pts=track*1000
    im=Image.new('RGB',(4800,1680),paper)
    d=ImageDraw.Draw(im)
    def px(x): return round(2450+10.50*x)
    def py(y): return round(289+35.0*y)
    for x in range(-200,201,50):
        d.line((px(x),py(0),px(x),py(28)),fill=grid,width=4)
        d.text((px(x),py(28)+107),str(x),font=font(74),fill=gray,anchor='mm')
    for i in range(0,29,7):
        d.line((px(-200),py(i),px(200),py(i)),fill=grid,width=4)
        d.text((245,py(i)),str(i),font=font(74),fill=gray,anchor='rm')
    d.text((357,112),'d  (mm)',font=font(81),fill=slate,anchor='lm')
    d.text((4550,112),'A – B      y = 1.617 m',font=font(81),fill=teal,anchor='rm')
    d.text((2450,1545),'x  (mm)',font=font(81),fill=slate,anchor='mm')
    d.line((px(-200),py(0),px(200),py(0)),fill=slate,width=5)
    d.line((px(-200),py(0),px(-200),py(28)),fill=slate,width=5)
    line=[(px(p[0]),py(p[3])) for p in pts]
    d.line(line,fill=red,width=14,joint='curve')
    for (x,y) in line: d.ellipse((x-9,y-9,x+9,y+9),fill=red)
    ranges=((-180,-74),(-72,65),(75,190))
    for lo,hi in ranges:
        run=pts[(pts[:,0]>lo)&(pts[:,0]<hi)]
        peak=run[run[:,3].argmax()]
        x,y=px(peak[0]),py(peak[3])
        d.ellipse((x-23,y-23,x+23,y+23),fill=teal,outline='white',width=5)
        label=('{:.1f}'.format(peak[3]))
        d.rounded_rectangle((x-119,y-535,x+119,y-421),radius=22,fill='#edf5f3')
        d.text((x,y-483),label,font=font(76),fill=teal,anchor='mm')
        print('peak x,d (mm)',peak[[0,3]])
    im.resize((2400,840),Image.Resampling.LANCZOS).save(OUT/'section.png')

if __name__=='__main__':
    print('Mesh SHA-256',hashlib.sha256(source).hexdigest())
    track=section()
    with (OUT/'section.csv').open('w',newline='',encoding='ascii') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow(['x_mm','y_mm','uncut_z_mm','surface_z_mm','depth_mm'])
        for x,y,z,d in track*1000:
            writer.writerow(['%.7f'%v for v in (x,y,z+d,z,d)])
    print('intersected edges',len(track))
    depth_plot()
    profile_plot(track)
