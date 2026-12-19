"""Finish the existing post at the pond return without recutting its stock."""
from array import array
import bpy
from stamp import SOUTH_POST, pieces, south_member
from east_wood import POST,RING,SHOE,BED,GRANITE,STRIP,LATTICE,dist


def slot(mesh,finish):
    if finish.name not in mesh.materials:
        mesh.materials.append(finish.material())
    return mesh.materials.find(finish.name)


def coat(ob,piece,code):
    mesh=ob.data
    colour=mesh.color_attributes['wl_color'].data
    pos=[ob.matrix_world@v.co for v in piece.points]
    # The plinth is already a metre-scaled extrusion through an octagon.
    if len(pos)==16:
        bed=slot(mesh,BED)
        for f in piece.faces:
            f.material_index=bed
        for v,p in zip(piece.points,pos):
            value=.86+.13*p.z/.084
            colour[v.index].color=(value,value,value,1.)
        return
    finish=slot(mesh,{501:POST,505:SHOE,509:GRANITE}[code])
    end=slot(mesh,RING) if code==501 else finish
    chart=mesh.uv_layers.active.data
    # Twenty equally spaced points per original ring. Use the room-side
    # (+Y) meridian for the seam. V is the same for every point on a
    # generator, even where the profile of the stone turns inwards.
    n=20
    row=list(dist(pos[::n]))
    if code==501:
        row=[p.z-.169 for p in pos[::n]]
    pitch=sum((p-q).length for p,q in zip(pos[::n],pos[1::n]))/len(row)
    origin={501:1.477,505:.73,509:1.244}[code]
    ids={v.index:i for i,v in enumerate(piece.points)}
    for f in piece.faces:
        cap=len(f.vertices)>4
        f.material_index=end if cap else finish
        seam=any((ids[j]%n)==4 for j in f.vertices)
        for loop,j in zip(f.loop_indices,f.vertices):
            i=ids[j]
            if cap:
                d=pos[i]-piece.c
                chart[loop].uv=(d.x,d.y)
            else:
                k=(i-5)%n
                chart[loop].uv=(row[i//n],origin+(n if seam and not k else k)*pitch)
    for v,p in zip(piece.points,pos):
        if code==501:
            value=.99-.1*max(0.,(.315-p.z)/.152)
        elif code==509:
            value=1.-.105*max(0.,(.156-p.z)/.094)
        else:
            continue
        colour[v.index].color=(value,value,value,1.)


def apply(work):
    for key,count in (('S',1),('M',2),('D',1)):
        ob=bpy.data.objects[SOUTH_POST+key]
        mesh=ob.data
        if 'wl_color' not in mesh.color_attributes:
            layer=mesh.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
            layer.data.foreach_set('color',array('f',(1.,))*4*len(mesh.vertices))
        selected=0
        for p in pieces(ob):
            code=south_member(ob,p)
            if code:
                coat(ob,p,code)
                selected+=1
        if selected!=count:
            raise ValueError('Unexpected south support at '+ob.name)
        mesh.update()
    # In the near view these little keys pick up the bright pond light.
    # Keep a mild colour difference with the long bars and the original UVs.
    ob=bpy.data.objects['东次间 · 格芯 · 临池东扇 · D']
    mesh=ob.data
    selected=0
    for p in pieces(ob):
        if mesh.materials[p.faces[0].material_index].name!=STRIP.name:
            continue
        if abs(p.size.x-.014)>.0001 or abs(p.size.z-.153)>.0002:
            raise ValueError('Check short key size')
        selected+=1
        for f in p.faces:
            f.material_index=slot(mesh,LATTICE)
        for v in p.points:
            sample=mesh.color_attributes['wl_color'].data[v.index]
            r,g,b,a=sample.color
            sample.color=(1.062*r,1.075*g,1.058*b,a)
    if selected!=56:
        raise ValueError('Check short key count')
    mesh.update()
    bpy.context.view_layer.update()
