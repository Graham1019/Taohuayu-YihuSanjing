"""Ease the sheltered return below each nose without altering the top or heel."""
from math import sin
import bpy
from east_steps import SPLITS
from stamp import pieces

# X and Z offsets in mm on sections 4..11 of east_steps.step. The new
# nominal return is a 32 mm cubic eased from the riser to the tangent of
# the roll at z=-39 mm. Sample at the same relative perimeter stations to
# keep the original metre chart on all dressed surfaces.
OFFSETS=((-0.20,-1.57),(1.07,-2.40),(3.01,-3.35),(3.45,-3.91),
         (2.30,-2.72),(.84,-.55),(-.36,.64),(-.45,.46))


def fair(ob,member,width,index):
    if len(member.points)!=width*(32 if width==5 else 27):
        raise ValueError('Check dressed section in '+ob.name)
    for j,(x,z) in enumerate(OFFSETS,4):
        for point in member.points[width*j:width*(j+1)]:
            y=(ob.matrix_world@point.co).y
            # Hand dressing follows the two passes already visible on the
            # lip. Transfer the same offsets across the narrow mortar bed.
            weight=.001*(1.+.054*sin(16.33*y+3.26*index)+.033*sin(31.2*y-1.27*index))
            point.co.x+=weight*x
            point.co.z+=weight*z


def apply(work):
    fill=bpy.data.objects['东次间 · 登级 · 细缝填灰 · M']
    beds=list(pieces(fill))
    if len(beds)!=len(SPLITS):
        raise ValueError('Check number of stair joints')
    for i,(split,bed) in enumerate(zip(SPLITS,beds)):
        ob=bpy.data.objects[f'东次间 · 登级 · 第{i+1}步 · M']
        left,right=pieces(ob)
        if abs(split-bed.c.y)>.00001 or abs(left.hi.y+.002-split)>.00001:
            raise ValueError('Unexpected joint in '+ob.name)
        fair(ob,left,19,i)
        fair(ob,right,19,i)
        fair(fill,bed,5,i)
        ob.data.update()
    fill.data.update()
