"""Reproducible oblique stations, local (axis, cross-axis, water height)."""
from math import sin,cos,pi,hypot
from pathlib import Path
import sys

# Numerical anchors match the walking scene. Use the full precision WGS
# conversion when the original project defines an axis in WGS coordinates.
def convert(lon,lat):
    return ((lon-120.145)*96250.,(30.245-lat)*110850.)

axes={
    'PH':((-342.56,-1039.71),(1.,-1.)),
    'LL':((810.5,354.8),(.135,.991)),
    'LF':((1.417,1231.969),(1.,0.)),
    'JY':(convert(120.13634815,30.223045725),(.99696786,.0778145)),
    'JT':(convert(120.1367616,30.2226942),(3.465,-4.112535)),
    'FX':(convert(120.140120525,30.216755075),(.82348163,-.56734294)),
}

def absolute(base,p,angle=0):
    (east,south),(ux,uz)=axes[base]
    r=hypot(ux,uz)
    ux,uz=(ux*cos(angle)-uz*sin(angle))/r,(uz*cos(angle)+ux*sin(angle))/r
    x,z,h=p
    return (east+x*ux-z*uz,h,south+z*ux+x*uz)


def stations():
    def shot(key,eye,look,fov,light="day",rotation=0):
        weather,hour={"day":(0,0),"sunset":(0,1),"night":(0,2),"wet":(1,0),
                      "rain":(1,2),"mist":(2,2),"snow":(3,0)}[light]
        def xyz(p):return " ".join(f"{x:.7f}" for x in absolute(key[:2],p,rotation))
        for clay in (0,1) if light=='day' else (0,):
            suffix='-clay' if clay else '-'+light
            yield f"{key}{suffix} @ 0 {weather} {hour} {clay} 5 {xyz(eye)} {xyz(look)} {fov} empty"
    for light in ('day','night','rain','mist'):
        yield from shot('PH-side',(18.3,15.46,1.211),(9.24,10.79,2.013),41,light)
        yield from shot('PH-window',(9.116,1.928,2.781),(6.011,.427,3.248),51,light)
        yield from shot('PH-blind',(-8.875,-7.053,2.69),(-6.355,-6.703,2.752),57.4,light)
    yield from shot('PH-interior',(-1.23,1.818,2.782),(5.763,1.066,3.043),62)
    yield from shot('PH-shore',(-1.95,22.683,.802),(-1.664,15.13,1.621),31)
    yield from shot('PH-rail',(-9.945,13.625,2.275),(-11.227,15.654,1.586),44)
    yield from shot('PH-reverse',(-4.386,-6.941,2.229),(-7.171,-7.019,2.471),47)
    yield from shot('PH-lintel',(-8.257,-7.488,3.031),(-7.193,-6.925,3.602),39)
    yield from shot('PH-porch',(11.841,9.89,3.213),(0.58,1.09,4.381),41,'sunset')
    yield from shot('PH-tea',(.35,2.672,2.786),(.5,11.18,1.978),51,'day')
    for light in ('day','night','rain'):
        yield from shot('LL-entry',(0,-17.635,2.874),(0,0,4.839),34,light)
    yield from shot('LL-arch',(2.795,-4.625,4.871),(3.17,-2.27,5.817),57)
    yield from shot('LL-side',(12.194,-2.374,3.622),(8.008,-.443,6.647),51)
    yield from shot('LL-through',(-.715,.635,2.903),(-2.002,-12.712,2.26),65)
    yield from shot('LL-soffit',(-1.812,1.211,3.027),(1.72,-.538,6.522),63)
    yield from shot('LL-back',(-7.06,10.314,2.91),(.622,.186,4.932),52)
    yield from shot('LL-cap',(10.931,7.641,8.123),(5.484,1.304,6.806),40)
    yield from shot('LL-snow',(4.241,-4.13,8.2),(2.221,-.39,7.016),31,'snow')
    for i in range(8):
        yield from shot('LF-oct'+str(i+1),(8.427,16.703,64.21),(4.604,11.428,65.06),52,'day',i*pi/4)
    yield from shot('LF-brace',(1.346,10.482,63.037),(.352,11.88,65.153),61)
    yield from shot('LF-aisle',(-1.265,10.513,63.107),(1.808,10.317,63.357),67)
    yield from shot('LF-corner',(6.62,13.254,62.837),(4.891,11.54,64.72),47)
    yield from shot('LF-reveal',(-1.887,10.897,63.229),(-1.038,9.229,63.274),54)
    yield from shot('LF-bells',(7.554,16.825,65.328),(5.873,14.117,65.953),34)
    yield from shot('LF-coping',(-3.868,10.59,63.147),(-4.476,11.949,62.352),52)
    yield from shot('LF-shoulder',(5.638,15.916,68.493),(4.096,12.117,66.41),42)
    for mode in ('night','rain','mist'):
        yield from shot('LF-light',(-1.847,10.614,63.02),(1.073,9.89,63.381),64,mode)
    yield from shot('LF-eave',(-5.306,14.897,51.461),(-2.66,15.708,55.61),55)
    yield from shot('LF-hall',(-2.429,14.211,51.487),(.211,11.959,51.822),54)
    yield from shot('LF-balcony',(-1.71,11.111,63.102),(2.907,11.94,62.263),48)
    yield from shot('LF-silhouette',(1.217,16.672,84.493),(.212,10.62,85.744),47,'sunset')
    yield from shot('LF-spire',(14.32,-8.487,117.45),(.28,-.132,100.417),52)
    yield from shot('LF-paving',(-8.191,22.87,51.51),(-9.42,26.552,50.102),58)
    yield from shot('LF-gutter',(-8.782,26.295,50.517),(-9.728,27.406,49.931),54,'wet')
    yield from shot('LF-gate',(-3.187,37.449,42.031),(.136,27.251,43.242),54)
    yield from shot('LF-lamp',(-8.33,9.321,84.712),(-5.63,10.441,86.629),53,'night')
    yield from shot('LF-cap',(7.772,13.497,91.101),(2.223,7.843,88.293),41,'snow')
    yield from shot('LF-ported',(-5.706,13.911,58.551),(-2.448,11.563,54.643),43)
    yield from shot('JY-door',(7.691,.418,180.711),(3.475,.741,181.088),49)
    yield from shot('JY-sash',(4.055,-1.558,180.422),(3.202,-.013,180.971),42)
    yield from shot('JY-back',(-8.361,-6.241,181.231),(-1.135,-.673,182.752),56)
    yield from shot('JY-pitch',(4.241,-5.842,187.494),(1.719,-2.117,185.995),47)
    yield from shot('JY-finial',(1.619,.711,188.172),(.135,-.24,186.671),47)
    yield from shot('JY-trail',(6.99,1.411,180.689),(3.131,.326,180.96),59,'night')
    yield from shot('JT-flight',(-5.112,-.317,184.016),(-3.177,-.27,183.991),48)
    yield from shot('JT-return',(-1.322,.114,185.812),(-5.484,-.297,183.428),53)
    yield from shot('JT-cheek',(-4.241,1.531,184.248),(-3.506,.474,183.994),47,'wet')
    yield from shot('FX-stairs',(6.52,2.515,232.974),(4.291,-6.009,232.442),55)
    yield from shot('FX-threshold',(6.554,20.671,232.971),(5.811,9.412,231.774),57)
    yield from shot('FX-bays',(1.432,6.373,232.978),(12.671,2.73,232.13),61,'wet')
    yield from shot('FX-side',(-9.944,2.473,234.107),(-15.321,5.943,231.31),53)
    yield from shot('FX-ridge',(19.234,29.613,240.337),(8.841,20.07,236.784),45)

if __name__=='__main__':
    dst=Path(sys.argv[1])
    dst.mkdir(exist_ok=True,parents=True)
    for title,starts in [('moon',('PH','LL')),('tower',('LF',)),('hills',('JY','JT','FX'))]:
        selected=[s for s in stations() if s.startswith(starts)]
        assert len({s.split()[0] for s in selected})==len(selected)
        (dst/(title+'.txt')).write_text('\n'.join(selected)+'\n',encoding='utf8')
        print(title,len(selected))
