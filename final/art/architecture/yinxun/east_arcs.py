"""Densify the existing 27 curved roll runs without moving their old controls."""
from array import array
from math import cos,pi,radians,sin
import bpy
from mathutils import Vector
from stamp import pieces


def between(row,k,t):
    # Interpolate residuals of the underlying roof sweep, including the
    # slightly upturned outer courses. Preserve the original eight spans
    # exactly. Only the circular component must rise above its old chord.
    p=row[k].lerp(row[k+1],t)
    side=(row[8]-row[0])*.5
    rise=row[4]-(row[8]+row[0])*.5
    a,b,c=k*pi/8.,(k+1)*pi/8.,(k+t)*pi/8.
    return (p+side*((1.-t)*cos(a)+t*cos(b)-cos(c))
            +rise*(sin(c)-(1.-t)*sin(a)-t*sin(b)))


def bridge(low,high):
    """A 3-to-2 transition across one long run, away from the raised lip."""
    if len(low)==len(high):
        for i in range(len(low)-1):
            yield (low[i],low[i+1],high[i+1],high[i])
    else:
        a,b,c,d=low
        e,f,g=high
        yield (a,b,f,e)
        yield (b,c,f)
        yield (c,d,g,f)


def apply(work):
    ob=bpy.data.objects['东次间 · 下檐 · 筒瓦 · D']
    mesh=ob.data
    uv=mesh.uv_layers.active
    layer=uv.name
    tex={}
    for loop,sample in zip(mesh.loops,uv.data):
        key=loop.vertex_index
        if key in tex and tex[key]!=sample.uv:
            raise ValueError('A roll has an edited UV split')
        tex[key]=sample.uv.copy()
    tint=mesh.color_attributes['wl_color'].data
    points,faces,charts=[],[],[]
    colors,slots=array('f'),array('i')
    controls=list(pieces(ob))
    if len(controls)!=27 or mesh.users!=1:
        raise ValueError('Changed roof assembly')
    for lane in controls:
        if len(lane.points)!=44*9 or len(lane.faces)!=43*8:
            raise ValueError('Unexpected roll profile')
        for j in range(44):
            source=lane.points[9*j:9*j+9]
            row=[v.co.copy() for v in source]
            st=[tex[v.index] for v in source]
            rgb=[Vector(tint[v.index].color) for v in source]
            # At 1080p, 16 spans suffice beyond overlap six. The nearby
            # rolls in the grazing "drip" view use 24 through its return.
            steps=3 if j<=18 else 2
            high=[]
            for raw in range(8*steps+1):
                k,m=divmod(raw,steps)
                high.append(len(points))
                t=m/steps
                points.append(between(row,k,t) if m else row[k])
                charts.append(st[k].lerp(st[k+1],t) if m else st[k])
                colors.extend(rgb[k].lerp(rgb[k+1],t) if m else rgb[k])
            if j:
                n=(len(low)-1)//8
                for k in range(8):
                    f=lane.faces[8*(j-1)+k]
                    if f.vertices[0]!=lane.points[9*(j-1)+k].index:
                        raise ValueError('Changed order of roof faces')
                    for poly in bridge(low[n*k:n*(k+1)+1],high[steps*k:steps*(k+1)+1]):
                        faces.append(poly)
                        slots.append(f.material_index)
            low=high
    mesh.clear_geometry()
    mesh.from_pydata(points,[],faces)
    mesh.polygons.foreach_set('material_index',slots)
    mesh.polygons.foreach_set('use_smooth',array('b',(1,))*len(faces))
    attr=mesh.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
    attr.data.foreach_set('color',colors)
    chart=mesh.uv_layers.new(name=layer)
    chart.data.foreach_set('uv',array('f',(k for face in faces for i in face for k in charts[i])))
    mesh.set_sharp_from_angle(angle=radians(42.))
    mesh.update()
    bpy.context.view_layer.update()
