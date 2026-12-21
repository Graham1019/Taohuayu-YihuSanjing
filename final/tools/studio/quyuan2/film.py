"""A continuous GL survey in one process. One simulated time per frame. No AI frames.

PPMs are the viewer's full-resolution back buffer before encoding. Retained
metadata allow exact baseline/candidate verification even across hard cuts.
"""
import argparse
import csv
import math
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import sys

import numpy as np
from PIL import Image

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import pair
import retake

def blend(a,b,t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))

def path(fps):
    # Autumn first, then the actual summer walk. Retain a constant clock
    # and key light within each take. Angles sweep from front to flank.
    for j in range(5*fps):
        w = j/(5*fps-1)
        u = .28*w+.72*w*w*(3-2*w)
        a = math.radians(57-126*u)
        r = 19.5-8.15*u
        eye = (-1655.48+r*math.cos(a),12.83+5.2*u,-892.718+r*math.sin(a))
        yield 'canopy',2,6.37+j/fps,eye,(-1655.48,18.43+2.18*u,-892.718),57-4*u
    for j in range(3*fps):
        w = j/(3*fps-1)
        eye=blend((-1662.72,17.41,-896.19),(-1661.68,18.74,-889.64),w)
        yield 'reverse',2,11.37+j/fps,eye,(-1655.44,19.84,-892.41),52
    for j in range(3*fps):
        w = j/(3*fps-1)
        u = 1-(1-w)**1.4
        eye=blend((-1645.7,6.84,-885.73),(-1650.1,8.16,-889.37),u)
        yield 'tips',2,14.37+j/fps,eye,(-1654.1,9.79,-891.48),47-4*u
    for j in range(2*fps):
        u=j/(2*fps-1)
        eye=blend((-1690.93,2.17,-890.52),(-1691.05,2.55,-892.58),u)
        yield 'steps',1,5+j/fps,eye,(-1693.99,1.82+.16*u,-892.55),47
    for j in range(3*fps):
        w = j/(3*fps-1)
        eye=blend((-1692.2,2.91,-892.86),(-1693.98,3.42,-889.87),w)
        look=blend((-1695.13,3.24,-890.31),(-1695.1,3.81,-892.43),w)
        yield 'joinery',1,7+j/fps,eye,look,53
    for j in range(3*fps):
        w = j/(3*fps-1)
        eye=blend((-1691.27,6.69,-888.27),(-1690.94,5.05,-891.43),w)
        look=blend((-1694.29,5.98,-892.62),(-1694.83,5.01,-891.81),w)
        yield 'eave',1,10+j/fps,eye,look,41

def closeups(fps):
    """Static wind, then slow inspection within arm's reach of both assets."""
    def glide(label,duration,season,t0,eye,stop,target,lock,fov):
        for j in range(duration*fps):
            u=j/(duration*fps-1)
            w=u*u*(3.-2.*u)
            yield label,season,t0+j/fps,blend(eye,stop,w),blend(target,lock,w),fov
    point=(-1652.491,4.813,-890.146)
    start=(-1651.334,4.745,-889.412)
    yield from glide('wind',3,2,6.37,start,start,point,point,39)
    yield from glide('feathers',3,2,9.37,start,(-1651.908,4.179,-889.013),
                     point,(-1652.491,4.793,-890.105),39)
    yield from glide('foot',3,2,12.37,(-1658.44,2.066,-893.01),(-1657.27,1.549,-894.63),
                     (-1655.72,1.37,-892.79),(-1655.681,.963,-893.143),44)
    yield from glide('landing',3,1,5.,(-1691.739,1.823,-892.049),(-1692.46,2.265,-892.994),
                     (-1693.18,1.58,-892.803),(-1693.672,1.743,-892.414),39)
    yield from glide('porch',3,1,8.,(-1693.851,2.834,-892.416),(-1694.144,3.076,-891.53),
                     (-1695.08,3.107,-891.079),(-1695.12,3.044,-890.944),45)
    yield from glide('brass',3,1,11.,(-1694.709,3.087,-890.932),(-1694.705,3.294,-890.411),
                     (-1695.25,3.213,-890.683),(-1695.25,3.219,-890.683),29)

def passage(fps):
    """The east doorway, folded leaves, fitted sill, seat and roof in raking light."""
    def take(label,t0,eye,stop,target,lock,fov):
        for j in range(3*fps):
            u=j/(3*fps-1)
            w=u*u*(3.-2.*u)
            yield label,1,t0+j/fps,blend(eye,stop,w),blend(target,lock,w),fov
    yield from take('wall',5,(-1692.818,2.626,-894.12),(-1692.891,2.498,-892.94),
                    (-1694.173,2.387,-894.535),(-1694.17,2.314,-894.505),39)
    yield from take('socket',8,(-1694.264,2.478,-892.106),(-1694.353,2.334,-891.225),
                    (-1695.018,2.182,-891.65),(-1695.018,2.13,-891.65),37)
    yield from take('turn',11,(-1694.107,3.348,-892.946),(-1694.944,3.042,-892.394),
                    (-1695.38,3.042,-891.94),(-1695.546,2.947,-891.989),41)
    yield from take('embrasure',14,(-1694.226,3.554,-887.935),(-1696.162,3.034,-888.685),
                    (-1696.129,3.148,-889.94),(-1696.737,2.793,-889.919),47)
    yield from take('tile',17,(-1691.828,5.878,-890.083),(-1691.875,6.162,-891.944),
                    (-1694.059,5.965,-891.304),(-1693.91,5.939,-891.593),31)
    yield from take('beam',20,(-1692.976,3.571,-891.548),(-1693.567,3.776,-892.845),
                    (-1694.917,4.807,-891.967),(-1694.966,4.801,-892.872),48)

def needles(fps):
    """Four continuous takes at the visitor-side shoot, main bole and bank."""
    def view(label,t0,eye,stop,point,target,fov):
        for j in range(3*fps):
            t=j/(3*fps-1)
            w=t*t*(3.-2.*t)
            yield label,2,t0+j/fps,blend(eye,stop,w),blend(point,target,w),fov
    a=(-1652.546,4.921,-890.157)
    yield from view('feather-top',6.37,(-1652.782,5.252,-889.758),(-1652.589,5.461,-889.894),
                    a,(-1652.599,4.814,-890.141),33)
    yield from view('turn-under',9.37,(-1652.085,4.758,-889.835),(-1652.224,4.573,-889.729),
                    a,(-1652.546,4.889,-890.108),33)
    yield from view('lenticels',12.37,(-1653.234,2.319,-890.942),(-1654.472,2.764,-891.373),
                    (-1655.576,1.784,-892.916),(-1655.431,2.363,-892.843),44)
    yield from view('bank',15.37,(-1657.163,1.473,-893.561),(-1656.457,1.665,-894.102),
                    (-1655.947,1.046,-892.946),(-1655.846,.742,-893.279),48)

def coast(fps):
    """Hold the lens still for wind, then pass the inside canopy and last tree."""
    def shot(name,t,duration,a,b,target,angle):
        for i in range(duration*fps):
            s=i/max(1,duration*fps-1)
            yield name,2,t+i/fps,blend(a,b,s*s*(3-2*s)),target,angle
    p=(-1661.82344828,18.55655172,-890.54344828)
    yield from shot('wind-crown',13.87,4,p,p,(-1655.44,19.84,-892.41),52)
    yield from shot('green-canopy',6.37,3,(-1662.02,13.2,-897.21),(-1661.93,13.55,-896.38),
                    (-1655.48,16.1,-892.718),54)
    yield from shot('green-below',6.37,3,(-1660.02,7.4,-895.31),(-1659.93,7.836,-896.26),
                    (-1655.48,9.2,-892.718),54)
    yield from shot('lee-side',9.37,3,(-1647.99,19.35,-905.81),(-1651.15,21.18,-911.97),
                    (-1660.91,21.08,-912.45),54)
    yield from shot('lee-back',12.37,3,(-1668.32,22.19,-919.02),(-1669.17,18.41,-916.1),
                    (-1661.04,20.76,-912.1),55)
    yield from shot('lee-foot',15.37,3,(-1663.5,2.26,-910.1),(-1662.87,1.96,-909.48),
                    (-1661.23,1.12,-911.77),44)

def sweep(fps,eco=False):
    """Cross the same projected boundary on approach and retreat.

    Vary distance, keep the vertical lens and clock rate fixed. Each tier
    gets its own matched baseline. The two tiers have different cut ranges.
    """
    def pass_by(label,c,offset,v,scale,cut,clock):
        norm=math.sqrt(sum(x*x for x in v))
        radius=cut*scale/(1.36 if eco else 1.)
        for j in range(4*fps):
            s=j/(4*fps-1)
            factor=1.+.223*math.cos(2*math.pi*s)
            eye=tuple(p+x*factor*radius/norm for p,x in zip(c,v))
            aim=tuple(p+x for p,x in zip(c,offset))
            yield label,2,clock+j/fps,eye,aim,math.degrees(2*math.atan(.472))
    centre=(-1655.47998,15.02166176,-892.718018)
    yield from pass_by('dawn-inner',centre,(.1,3.47,.43),(.749,-.1,.654),1.619,7.5,6.37)
    yield from pass_by('dawn-outer',centre,(0,1.6,.12),(.749,-.1,.654),1.619,15.8,10.37)
    yield from pass_by('lee-inner',(-1661.22998,13.137093,-911.77002),(0,4.17,0),(.927,.035,.088),
                       1.412,7.5,14.37)
    yield from pass_by('camphor',(-1663.09998,9.351889,-903.672),(1.,4.,-1.),(-.294,.661,-.745),
                       1.264,17.4,18.37)

def overhang(fps):
    """Along each projecting spray at 1280 x 720, balanced, both directions.

    The ordinary sweep looks across the opposite side of the camphor.
    Here the viewer looks into the two edited branches, through the three
    closest rings and back. Keep the route fixed for the reference viewer.
    """
    from rings import patches
    for label in ('honey-tip','laurel-tip'):
        _,centre,scale,tip,radius=patches[label]
        normal=np.subtract(tip,centre)
        normal/=np.linalg.norm(normal)
        for j in range(9*fps):
            w=j/(9*fps-1)
            t=.5-.5*math.cos(2*math.pi*w)
            distance=scale*(radius+.94+12.2*(.62*t+.38*t*t))
            eye=tuple(tip+normal*distance)
            yield label,2,6.37+j/fps,eye,tip,math.degrees(2*math.atan(.472))

def bank_light(fps):
    """Across the original sightline, a held view and the approach to the bridge."""
    aim=(-1664.5,6.75,-888.8)
    for label,clock,a,b,angle in [
        ('bank-wide',6.37,(-1529.1017,2.63,-803.4078),(-1530.86,2.71,-801.84),9.1),
        ('bank-wind',10.37,(-1597.07,3.5,-848.421),(-1597.07,3.5,-848.421),18),
        ('bank-toward',14.37,(-1622.13,4.42,-862.61),(-1645.3,3.43,-877.78),47)]:
        for j in range(4*fps):
            u=j/(4*fps-1)
            yield label,2,clock+j/fps,blend(a,b,u*u*(3-2*u)),aim,angle

def traverse(fps,season,takes):
    """Keep the same pose and continuous clock on both sides of each A/B."""
    for label,seconds,t0,start,end,point,target,angle in takes:
        for j in range(seconds*fps):
            w=j/(seconds*fps-1)
            u=.30*w+.70*w*w*(3.-2.*w)
            yield label,season,t0+j/fps,blend(start,end,u),blend(point,target,u),angle

def spires(fps):
    """Autumn skyline behind the hall. Pass the near spire, then the three western crowns."""
    yield from traverse(fps,2,[
        ('roofline',4,6.37,(-1529.1017,2.63,-803.4078),(-1530.86,2.71,-801.84),
             (-1702.2,15.8,-904.4),(-1705.5,15.8,-905.6),8.52),
        ('over-gate',4,10.37,(-1689.8,18.3,-890.3),(-1685.4,17.1,-895.7),
             (-1696.761,21.26,-903.77),(-1696.761,20.76,-903.77),39.5),
        ('triad',4,14.37,(-1703.5,15.16,-890.51),(-1706.7,15.82,-898.5),
             (-1729.81,19.2,-908.6),(-1730.1,19.68,-908.41),26.5),
        ('into-sun',4,18.37,(-1734.6,17.14,-918.82),(-1726.6,16.48,-917.8),
             (-1730.46,20.45,-908.92),(-1729.21,19.61,-908.62),48.2)
    ])

def inlet(fps):
    """Fixed wind clock and sight line through the trees at the frame edge."""
    eye=(-1529.1017,2.63,-803.4078)
    target=(-1641.21118,7.4,-846.68842)
    # Use the original 9°–21.6° move, then cross both background reductions
    # on the way out to 57.28°. The survey has 500 exposures at 30 fps.
    first=5*fps
    second=round(23*fps/3)
    last=4*fps
    for j in range(first+second+last):
        if j<first:
            t=j/(first-1)
            angle=9.+12.6*(.34*t+.66*t*t*(3.-2.*t))
        elif j<first+second:
            t=(j+1-first)/second
            angle=21.6+21.4*(.5*t+.5*t*t*(3.-2.*t))
        else:
            angle=43.+14.28*(j+1-first-second)/last
        yield 'inlet',2,6.37+j/fps,eye,target,angle

def understory(fps):
    """Two passes beside the lower tree and the grass behind the kerb."""
    yield from traverse(fps,2,[
        ('copper',4,11.37,(-1729.88,13.18,-901.94),(-1727.12,12.91,-901.63),
             (-1731.24,14.82,-907.14),(-1731.18,14.2,-907.46),47.),
        ('between',3,15.37,(-1727.24,14.38,-904.95),(-1727.76,14.62,-905.05),
             (-1727.5,14.8,-908.9),(-1727.5,14.8,-908.9),60.),
        ('turf',4,18.37,(-1726.939,1.39,-906.878),(-1726.955,1.211,-907.947),
             (-1727.81,1.112,-907.34),(-1727.82,1.087,-907.689),44.)
    ])

def footing(fps):
    """Stay just above the path, pass the waterside flare and turn back to the footway."""
    yield from traverse(fps,2,[
        ('kerb',4,6.37,(-1729.66,1.655,-909.022),(-1730.119,1.498,-906.854),
             (-1729.063,1.145,-907.712),(-1728.933,1.151,-907.329),43.2),
        ('reedbank',4,10.37,(-1734.905,1.413,-907.456),(-1734.606,1.438,-910.198),
             (-1733.458,.648,-908.085),(-1733.392,.676,-908.71),51.7),
        ('bole',4,14.37,(-1698.916,1.931,-902.495),(-1697.737,1.421,-902.492),
             (-1697.227,1.337,-903.353),(-1697.062,1.161,-903.273),44.),
        ('return',4,18.37,(-1726.863,2.388,-904.413),(-1728.063,1.922,-905.319),
             (-1727.241,1.357,-908.716),(-1728.417,1.382,-907.89),58.9)
    ])

def runoff(fps):
    """Follow the wet, fired clay from the tea room to the pavilion in summer rain."""
    yield from traverse(fps,1,[
        ('drip',3,5.,(-1684.60,4.065,-891.8125),(-1685.80735,3.775,-891.6152),
         (-1685.6749,4.268,-892.464),(-1687.3752,4.226,-892.5768),31),
        ('pan',3,8.,(-1686.404,4.796,-890.721),(-1684.934,4.36,-890.904),
         (-1685.809,4.381,-892.512),(-1685.312,4.226,-892.459),30),
        ('shoulder',3,11.,(-1692.406,6.812,-891.018),(-1692.851,6.475,-889.697),
         (-1694.241,5.852,-889.737),(-1694.078,5.746,-889.045),34),
        ('waterway',3,14.,(-1692.7129,6.29,-894.4337),(-1693.243,6.484,-893.213),
         (-1693.8309,5.82,-893.0328),(-1693.862,5.803,-891.876),36),
        ('petal',3,17.,(-1692.247,5.813,-893.539),(-1692.391,5.414,-892.923),
         (-1693.021,5.531,-893.507),(-1693.05,5.489,-893.304),33)])

def court(fps):
    """Walk to the tea rooms. Pass the drip tiles, wall coping and raised sign."""
    yield from traverse(fps,1,[
        ('tea-walk',4,5.,(-1684.771242,2.79,-890.759645),(-1685.80735,3.775,-891.6152),
         (-1686.947818,4.218,-892.571),(-1687.3752,4.226,-892.5768),37),
        ('tea-mouth',3,9.,(-1687.349,4.385,-891.168),(-1688.196,4.124,-890.985),
         (-1687.566,4.299,-892.571),(-1687.944,4.315,-892.628),33),
        ('wall-cap',3,12.,(-1691.835,4.645,-893.6263),(-1693.27,4.399,-893.331),
         (-1693.7876,4.104,-894.859),(-1693.186,4.122,-894.787),32),
        ('hip',4,15.,(-1691.668,5.922,-888.9972),(-1692.6274,6.662,-890.198),
         (-1694.0335,5.743,-889.3485),(-1694.231,5.817,-889.305),32),
        ('gilding',4,19.,(-1693.279,4.714,-891.865),(-1693.221,5.142,-893.423),
         (-1694.518,4.993,-892.473),(-1694.389,5.037,-893.199),36)])

def under(fps):
    """Hold an underbranch during a zoom, travel through the same band, then orbit."""
    eye=(-1651.3339844,4.74499989,-889.4119873)
    target=(-1653.44240289,4.86891977,-890.74960285)
    for j in range(4*fps):
        angle=52.55-6.45*math.cos(2.*math.pi*j/(4*fps-1))
        yield 'lower-zoom',2,6.37+j/fps,eye,target,angle
    yield from traverse(fps,2,[
        ('lower-approach',4,10.37,(-1647.971,2.492,-886.859),eye,
         (-1653.767,5.174,-890.571),target,39),
        ('lower-reverse',4,14.37,eye,(-1651.957,4.067,-889.098),
         target,(-1652.491,4.793,-890.105),39)])

def cuticle(fps):
    """Fine detail across the midrib, a backlit arc and a summer reversal."""
    point=(-1652.546,4.921,-890.157)
    a=(-1652.782,5.252,-889.758)
    b=(-1652.664,5.318,-889.822)
    yield from traverse(fps,2,[
        ('lamina',4,6.37,a,b,point,(-1652.588,4.899,-890.105),16),
        ('sunward',4,10.37,(-1652.282,4.697,-890.493),(-1652.138,4.834,-890.421),
         point,point,29)])
    yield from traverse(fps,1,[
        ('summer-tip',4,14.37,b,a,(-1652.588,4.899,-890.105),point,21)])

def verge(fps):
    """Pass the low hedge at the bridge and the next two root collars."""
    yield from traverse(fps,2,[
        ('bridge-hedge',4,13.57,(-1658.02,1.88,-893.59),(-1656.954,1.356,-893.51),
         (-1655.84,1.183,-894.25),(-1655.96,1.147,-894.238),42),
        ('reed-bed',4,17.57,(-1659.537598,2.343057,-898.21246),(-1658.68103,1.516057,-899.33997),
         (-1657.629883,1.093057,-898.724548),(-1657.708984,.999057,-898.795715),43),
        ('flare-bed',4,21.57,(-1659.37183,2.207974,-905.54230),(-1659.13635,1.380974,-906.93860),
         (-1657.91968,.957974,-906.88116),(-1658.02258,.863974,-906.90759),43)])

def casting(fps):
    """Move around the clear coat, the foot-worn lip and the pressed eave."""
    yield from traverse(fps,1,[
        ('clear-finish',4,5.,(-1693.78985,3.325,-894.02348),(-1694.48092,3.06,-893.50238),
         (-1694.6446,3.34,-894.2652),(-1694.6446,3.211,-894.2652),39),
        ('worn-lip',4,9.,(-1692.65294,1.837,-893.33999),(-1692.46615,1.573,-892.57625),
         (-1693.22485,1.567,-892.88611),(-1692.92758,1.445,-892.96124),35),
        ('pressed-ends',4,13.,(-1692.34748,5.629,-893.21171),(-1692.91166,5.35,-892.19053),
         (-1693.02541,5.515,-893.39836),(-1693.08341,5.52,-893.11683),30)])

def showcase(fps):
    """Seven full-width takes for the viewer's 3840 × 1608 back buffer.

    Frame numbers and clock phases are fixed at 24 Hz. Only the approach
    to the stairs and the close pass by the brass pulls use in-game focus.
    """
    def glide(a,b):
        return lambda t:blend(a,b,t)
    def orbit(t):
        angle=math.radians(-23.-34.*t)
        radius=14.65-2.51*t
        return (-1655.48+radius*math.cos(angle),14.808+1.871*t,
                -892.718+radius*math.sin(angle))
    takes=[
        ('shore',66,2,glide((-1528.4,3.31,-805.44),(-1532.,3.59,-801.54)),
         glide((-1667.,13.17,-887.6),(-1667.1,13.28,-887.1)),14.487),
        ('crown',72,2,orbit,
         glide((-1656.84,22.171,-894.45),(-1656.94,22.82,-894.08)),46.38),
        ('feather',72,2,glide((-1652.85,5.176,-889.79),(-1652.672,5.334,-889.766)),
         glide((-1652.549,4.898,-890.195),(-1652.576,4.923,-890.151)),28),
        ('threshold',54,1,glide((-1692.681,1.892,-893.34),(-1692.172,2.321,-892.477)),
         glide((-1693.736,1.695,-892.11),(-1694.72,2.311,-891.77)),39),
        ('brass',60,1,glide((-1694.773,3.095,-890.937),(-1694.737,3.221,-890.542)),
         glide((-1695.26,3.18,-890.732),(-1695.261,3.217,-890.603)),31),
        ('overhang',72,1,glide((-1692.246,5.895,-890.197),(-1691.654,5.01,-891.412)),
         glide((-1693.693,5.69,-891.972),(-1694.461,5.25,-892.679)),27),
        ('hall',84,1,glide((-1689.41,2.715,-890.117),(-1684.08,4.01,-889.56)),
         glide((-1694.64,4.132,-891.944),(-1696.641,5.99,-893.094)),51.72)]
    assert fps==24 and sum(row[1] for row in takes)==20*fps
    clock={1:5.,2:6.37}
    for shot,count,season,move,look,fov in takes:
        for j in range(count):
            u=j/(count-1)
            w=.64*u+.36*u*u*(3-2*u)
            yield shot,season,clock[season]+j/fps,move(w),look(w),fov
        clock[season]+=count/fps

def double_top(fps):
    """Around the two leaders beside the hall and behind the touching boughs."""
    yield from traverse(fps,2,[
        ('shoulders',5,4.12,(-1721.58,16.09,-894.73),(-1726.71,16.8,-892.19),
         (-1728.55,15.44,-905.41),(-1728.95,16.26,-905.41),42.),
        ('fork',3,9.12,(-1726.81,16.66,-892.62),(-1722.97,16.24,-893.97),
         (-1724.91,14.52,-900.1),(-1724.55,14.26,-899.42),42.),
        ('inner',4,5.37,(-1727.37,14.46,-904.97),(-1727.8,14.63,-905.1),
         (-1727.36,14.76,-908.92),(-1727.92,14.87,-908.67),60.),
        ('back',4,4.37,(-1724.6,12.35,-906.68),(-1724.52,12.61,-906.34),
         (-1728.24,12.27,-904.97),(-1728.052,12.43,-904.89),57.)])

def north_return(fps):
    """View the hip along both slopes, then look into the throats of the rolls."""
    yield from traverse(fps,1,[
        ('hip',4,5.,(-1691.13402,6.815,-898.358267),(-1691.868,6.268,-899.130),
         (-1692.85825,6.125,-897.4224824),(-1693.047,5.959,-898.04),36.),
        ('gutter',4,9.,(-1692.2463,6.81,-898.3365),(-1694.82178,6.627,-899.42172),
         (-1694.0766,5.803,-897.653),(-1694.38847,6.082,-896.88754),34.),
        ('neck',4,13.,(-1692.97997,6.117,-899.186),(-1694.19572,5.838,-898.937),
         (-1693.04626,5.849,-898.03481),(-1693.99329,5.683,-898.16241),33.),
        ('pan',4,17.,(-1695.14748,5.926,-900.08074),(-1697.714,5.91,-900.456),
         (-1695.54796,5.561,-898.43978),(-1698.247,5.571,-898.901),30.)])

def curtain(fps):
    """Two sides of a willow among the dawn redwoods at the waterline."""
    yield from traverse(fps,2,[
        ('walk',4,6.37,(-1634.9,2.99,-853.24),(-1634.932,3.21,-855.32),
         (-1641.211182,6.4,-846.688416),(-1644.173,6.41,-855.091),55.),
        ('backlit',4,10.37,(-1635.14,4.24,-853.488),(-1635.03,5.8,-854.24),
         (-1644.49,6.28,-855.14),(-1644.72,6.15,-855.53),42.),
        ('close',4,14.37,(-1640.29,2.93,-852.34),(-1639.33,2.79,-853.66),
         (-1644.71,5.8,-855.21),(-1644.78,5.9,-855.8),49.)])

def gable(fps):
    """From the tea house to the returning eaves. Include both wall heads."""
    yield from traverse(fps,1,[
        ('quarter',3,5.,(-1684.,11.7,-903.),(-1686.8,10.24,-902.1),
         (-1694.55442,5.776,-898.01618),(-1689.,5.36,-896.6),36.),
        ('west-bedding',3,8.,(-1688.756,7.46,-898.92),(-1688.27,6.81,-897.94),
         (-1688.24,5.35,-897.27),(-1688.21,5.37,-896.84),41.),
        ('east-bedding',3,11.,(-1682.51,6.92,-897.72),(-1681.95,7.56,-898.68),
         (-1682.65,5.32,-896.98),(-1682.61,5.35,-896.59),41.),
        ('support',3,14.,(-1691.02,4.125,-896.98),(-1690.89,3.92,-895.68),
         (-1689.85,4.297,-896.11),(-1689.85,4.275,-896.118),37.)])

def treetop(fps):
    """From the shoulder to the last upright sprays, across the light."""
    yield from traverse(fps,2,[
        ('top',4,6.37,(-1642.42,21.85,-883.96),(-1646.277,22.732,-889.72),
         (-1655.48,24.32,-892.718),(-1655.484,26.83,-892.73),40.),
        ('rank',4,10.37,(-1650.84,26.29,-890.57),(-1650.628,26.96,-895.31),
         (-1655.364,27.931,-892.31),(-1655.54,27.85,-893.21),48.),
        ('light',4,14.37,(-1657.851,27.13,-896.61),(-1659.22,27.438,-892.8),
         (-1655.27,27.93,-893.28),(-1655.31,28.12,-892.57),48.)])

def inscription(fps):
    """Read the gilded characters from the court, then from either side."""
    yield from traverse(fps,1,[
        ('walk-up',4,5.,(-1684.77136,2.79,-890.75964),(-1690.91,2.67,-893.02),
         (-1694.53,4.87,-892.73),(-1694.53,4.79,-892.96),48.),
        ('raking',4,9.,(-1692.36,4.327,-890.916),(-1692.29,4.83,-894.014),
         (-1694.44,5.024,-892.78),(-1694.48,5.004,-892.992),38.),
        ('letters',4,13.,(-1693.53,4.858,-893.717),(-1693.72,5.085,-892.082),
         (-1694.27,5.024,-893.368),(-1694.439,5.022,-892.438),35.)])

def make(a,temporary=None):
    height=a.width*67//160 if a.showcase else a.width*9//16
    out=a.out.resolve()
    out.mkdir(exist_ok=False,parents=True)
    tmp=(temporary or out)/'frames'
    tmp.mkdir()
    route=closeups if a.macro else passage if a.passage else needles if a.needles else coast if a.coast else path
    if a.bank_light:route=bank_light
    if a.court:route=court
    if a.runoff:route=runoff
    if a.under:route=under
    if a.cuticle:route=cuticle
    if a.verge:route=verge
    if a.casting:route=casting
    if a.overhang:route=overhang
    if a.spires:route=spires
    if a.footing:route=footing
    if a.understory:route=understory
    if a.inlet:route=inlet
    if a.double_top:route=double_top
    if a.north_return:route=north_return
    if a.curtain:route=curtain
    if a.gable:route=gable
    if a.treetop:route=treetop
    if a.inscription:route=inscription
    if a.showcase:route=showcase
    rain=int(a.runoff or a.north_return)
    entries=list(sweep(a.fps,a.eco) if a.sweep else route(a.fps))
    slate=out/'route.txt'
    def command(j,scene,season,seconds,eye,target,fov):
        values=' '.join('%.8f'%v for v in (*eye,*target,fov))
        lens=a.showcase and scene in ('threshold','brass')
        focus=f' focus {math.dist(eye,target):.7f}' if lens else ''
        return f'm{j:04d} @ {season} {rain} 0 0 {seconds:.8f} {values} empty{focus}\n'
    lines=[command(i,*entry) for i,entry in enumerate(entries)]
    slate.write_text(''.join(lines),encoding='utf8')
    exe=a.exe.resolve()
    digest=retake.sha(exe)
    args=[exe,'--hidden','--silent','--no-vsync','--clean','--width',str(a.width),
          '--height',str(height),'--slate',slate,'--survey',tmp]
    if a.eco:
        args+=['--eco']
    with (out/'gl.log').open('wb') as f:
        env=retake.viewer_env()
        if a.sweep or a.bank_light or a.under or a.overhang or a.spires or a.footing or a.understory or a.inlet or a.double_top or a.curtain or a.treetop or a.inscription:
            env['WL_TRACE_DETAILS']='1'
        subprocess.run(args,check=True,cwd=out,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=1200)
    log=(out/'gl.log').read_text(encoding='utf8')
    assert 'GL_errors=0' in log
    counts=[line.split('daylight blocks ')[1].split()[0].split('/')
            for line in log.splitlines() if 'daylight blocks ' in line]
    if not counts or any(int(done)<=0 or int(done)!=int(count) for done,count in counts):
        raise RuntimeError('Missing daylight transfer. Check the mesh and light files before comparing.')
    rows=retake.read(tmp/'stations.csv')
    assert len(rows)==len(lines) and retake.sha(exe)==digest
    previous=None
    for j,(row,line,entry) in enumerate(zip(rows,lines,entries)):
        frame=f'm{j:04d}'
        assert row['frame']==frame and row['bridge_visitors']=='0'
        assert int(row['weather'])==rain
        assert abs(float(row['sim_s'])-entry[2])<1.e-4
        p=tmp/(frame+'.ppm')
        with Image.open(p) as rgb:
            assert rgb.size==(a.width,height)
            pixels=np.asarray(rgb)
            assert pixels.std()>1
            if j==0 or j%max(1,a.fps//2)==0 or j==len(lines)-1:
                rgb.save(out/(frame+'.png'),compress_level=2)
            delta=0 if previous is None or entry[0]!=entries[j-1][0] else \
                    float(np.abs(pixels.astype(np.int16)-previous).mean())
            previous=pixels
        row.update(slate=line.strip(),sha256=retake.sha(p),binary=digest,shot=entry[0],mae=round(delta,4))
    retake.save(out/'stations.csv',rows)
    assert len({r['sha256'] for r in rows})==len(rows)
    if a.before:
        pairs=pair.audit(a.before,out,contents=False)
        retake.save(out/'paired.csv',pairs)
        print('Verified',len(pairs),'pairs, maximum field error',max(r['max_parameter_delta'] for r in pairs))
    if a.ffmpeg:
        # First operation on the source is the encoding colour conversion.
        movie=out/'walk.mp4'
        subprocess.run([a.ffmpeg,'-nostdin','-hide_banner','-loglevel','error','-framerate',str(a.fps),
                        '-start_number','0','-i',str(tmp/'m%04d.ppm'),'-frames:v',str(len(lines)),
                        '-an','-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p',
                        '-c:v','libx264','-preset','fast','-crf','14','-colorspace','bt709',
                        '-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',movie],check=True)
        verify=subprocess.run([a.ffmpeg,'-nostdin','-v','error','-xerror','-i',movie,'-f','framemd5','-'],
                              stdout=subprocess.PIPE,check=True,text=True)
        (out/'decode.txt').write_text(verify.stdout,encoding='utf8')
        decoded=[l for l in verify.stdout.splitlines() if l and not l.startswith('#')]
        assert len(decoded)==len(rows)
        print(movie.name,len(rows),'frames',len(rows)/a.fps,'s, sha256',retake.sha(movie))
    else:
        print('Surveyed',len(rows),'frames')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--ffmpeg')
    p.add_argument('--before',type=Path)
    p.add_argument('--fps',type=int,choices=range(1,61))
    p.add_argument('--width',type=int,choices=(960,1280,1920,2560,3840))
    p.add_argument('--eco',action='store_true')
    route=p.add_mutually_exclusive_group()
    route.add_argument('--macro',action='store_true',help='18 s wind and near-surface route')
    route.add_argument('--passage',action='store_true',help='18 s east porch and water-facing room')
    route.add_argument('--needles',action='store_true',help='12 s needle, bark and root inspection')
    route.add_argument('--coast',action='store_true',help='19 s locked wind, underbranches and fourth crown')
    route.add_argument('--sweep',action='store_true',help='16 s four LOD crossings in both directions')
    route.add_argument('--overhang',action='store_true',help='18 s branch crossings, use --width 1280 --eco')
    route.add_argument('--spires',action='store_true',help='16 s autumn skyline and the grove behind Yingxun')
    route.add_argument('--footing',action='store_true',help='16 s planting strip, lake bank and tree flares')
    route.add_argument('--understory',action='store_true',help='11 s under the lower spire and along the grass')
    route.add_argument('--inlet',action='store_true',help='500 frames at 30 fps across the inlet, 9 to 57.28 degrees')
    route.add_argument('--bank-light',action='store_true',help='12 s across the gold treetops beside the hall')
    route.add_argument('--runoff',action='store_true',help='15 s on the tea room and pavilion tiles in summer rain')
    route.add_argument('--court',action='store_true',help='18 s tea room, wall coping, wing and tablet')
    route.add_argument('--under',action='store_true',help='12 s zoom, approach and orbit at the low branch')
    route.add_argument('--cuticle',action='store_true',help='12 s backlight and surface of paired needles')
    route.add_argument('--verge',action='store_true',help='12 s hedge and roots along the path')
    route.add_argument('--casting',action='store_true',help='12 s shaft, stair nosing and pressed clay')
    route.add_argument('--showcase',action='store_true',help='20 s, 24 fps, 3840 x 1608 by default')
    route.add_argument('--double-top',action='store_true',help='16 s above and between the secondary leaders')
    route.add_argument('--north-return',action='store_true',help='16 s around the northeast hip in summer rain')
    route.add_argument('--treetop',action='store_true',help='12 s from the shoulder to the top of the lakeside tree')
    route.add_argument('--gable',action='store_true',help='12 s over the tea house to the gables and their supports')
    route.add_argument('--curtain',action='store_true',help='12 s beside the old waterside willow')
    route.add_argument('--inscription',action='store_true',help='12 s from the east court to the gilded characters')
    p.add_argument('--compact',action='store_true',
                   help='Use disposable PPMs and keep the verified movie, sample PNGs and camera logs')
    args=p.parse_args()
    if args.fps is None:args.fps=24 if args.showcase else 30
    if args.width is None:args.width=3840 if args.showcase else 1920
    if args.showcase and args.fps!=24:p.error('--showcase requires 24 fps')
    if args.compact:
        if not args.ffmpeg:p.error('--compact needs --ffmpeg')
        with tempfile.TemporaryDirectory(prefix='west-movie-') as temp:
            make(args,Path(temp))
    else:
        make(args)
