"""Split the new tile lanes from the common hip, bedding and ridge material."""
import bpy
from stamp import pieces


def apply(work):
    for part,label,count in ((518,'筒瓦',27),(519,'板瓦',26)):
        ob=bpy.data.objects['东次间 · 下檐 · '+label+' · D']
        if sum(1 for _ in pieces(ob))!=count:
            raise ValueError('Unexpected lane count in '+ob.name)
        for finish in ob.data.materials:
            if (finish.users!=1 or finish['wl_part']!=507 or finish['wl_kind']!=7 or
                    not finish.name.startswith('东 · 507 '+label)):
                raise ValueError('Check existing tile material '+finish.name)
            finish.name=finish.name.replace(' · 507 ',f' · {part} ')
            finish['wl_part']=float(part)
    bpy.context.view_layer.update()
