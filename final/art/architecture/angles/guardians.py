"""Fuxing entrance. Local metres relative to the two original pedestal axes."""
from sights import absolute


def shot(name,side,eye,target,fov,weather=0,hour=0,clay=False):
    def fmt(p):
        x,z,h=p
        point=(6.45+3.044*side+x,26.258+z,231.38+h)
        return ' '.join(f'{v:.7f}' for v in absolute('FX',point))
    for grey in ([0,1] if clay else [0]):
        suffix='-clay' if grey else ''
        print(f'FX-{name}{suffix} @ 1 {weather} {hour} {grey} 5 {fmt(eye)} {fmt(target)} {fov} empty')


if __name__=='__main__':
    shot('east',1,(.12,2.921,.912),(0,.11,.809),39,clay=True)
    shot('east-a',1,(-1.487,1.782,1.038),(0,.124,.914),42)
    shot('west',-1,(-.041,2.87,.88),(0,.124,.81),39)
    shot('west-a',-1,(1.685,1.853,1.42),(0,.111,.927),39,clay=True)
    shot('taper',1,(2.481,.305,1.16),(0,.044,.871),44)
    shot('west-s',-1,(-2.282,-.33,.952),(0,.042,.851),44)
    shot('back',1,(1.851,-1.245,1.757),(0,.018,.833),46,clay=True)
    shot('fold',-1,(-.803,-1.302,1.556),(0,-.08,.855),52)
    # At this altitude the survey near clip is 0.85 m. Use a narrow lens
    # for the chisel checks so the near plane stays clear of the muzzle.
    shot('nose',1,(-.882,2.051,1.21),(0,.373,1.182),27,clay=True)
    shot('paws',-1,(.268,1.986,.799),(0,.345,.564),34)
    shot('crown',1,(-.683,.851,3.083),(0,.128,1.022),35)
    shot('gate',0,(-.061,6.324,1.012),(0,0,.818),56)
    shot('steps',0,(-1.883,5.166,.481),(0,.03,.791),57,weather=1)
    shot('cross',0,(-4.566,6.629,1.101),(0,-.141,1.223),50,hour=1)
    shot('cool',-1,(1.609,2.066,1.521),(0,.124,.827),38,weather=1)
    shot('shelf',1,(-1.72,1.823,1.149),(0,.02,.171),51)
    shot('plume',1,(2.012,-.354,.914),(0,-.318,.895),30,clay=True)
    shot('base',-1,(.076,1.935,-.027),(0,.181,-.125),34)
    shot('lantern',0,(-1.027,7.458,.97),(0,.217,1.299),54,hour=2)
