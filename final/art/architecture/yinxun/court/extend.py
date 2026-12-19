"""Complete the exposed right return of the tea hall, stopping at the blade."""
from collections import defaultdict
from dataclasses import replace
from pathlib import Path
from random import Random
import hashlib,sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from fit import Local,MOUTH,HALL,PITCH,TIMBER,GLAZE,CLAY,seal,shield,tip
from slope import lay
from fitting import V,X,Y,Z,cut,pieces

REFERENCE='ce674f66d2d9ce2fd867fb8dd35449560813c6e4021b540963ee7036b669bf41'
EAST='南檐东段 · '

def extend(work):
    raw=bpy.data.objects[MOUTH+'M']
    caps=bpy.data.objects[MOUTH+'筒瓦当 · M']
    old=bpy.data.objects[MOUTH+'D']
    lips=bpy.data.objects[MOUTH+'F']
    tilted=(-Y+.032*Z).normalized()
    def datum(ob,p):
        ring=[ob.matrix_world@v.co for v in p.points[14:28]]
        centre=sum(ring,V())/14
        return centre-tilted*.014,(ring[0]-centre).length
    origin=HALL.row.c.x
    centres={round((p.c.x-origin)/PITCH):datum(raw,p) for p in pieces(raw) if len(p.points)==42}
    # Recover the six instanced axes including their shifted run start.
    base,radius=datum(caps,next(pieces(caps)))
    line=next(n for n in caps.modifiers[0].node_group.nodes if n.bl_idname=='GeometryNodeMeshLine')
    if line.inputs['Count'].default_value!=6:raise ValueError('Existing central stops')
    for i in range(6):
        c=base+line.inputs['Start Location'].default_value+i*line.inputs['Offset'].default_value
        centres[i+1]=(c,radius)
    if sorted(centres)!=list(range(1,20)):raise ValueError('Right side axes')
    if any(abs(c.x-origin-i*PITCH)>.00001 for i,(c,r) in centres.items()):
        raise ValueError('Lost the original roof grid')
    rebate=defaultdict(list)
    first=HALL.at(0.,0.).y
    for p in pieces(lips):
        i=round((p.c.x-origin)/PITCH)
        if len(p.points)!=12 or i<1:raise ValueError('Overlap source')
        rebate[i].append(p.lo.y-first+.006)
    if sum(map(len,rebate.values()))!=259:raise ValueError('Old lap count')
    def numbered(part):
        return [replace(c,name=c.name.replace(' · 507 ',f' · {part} '),part=float(part)) for c in CLAY]
    crowns,troughs=numbered(535),numbered(536)
    heads=work.part(EAST+'筒瓦当','M')
    rolls=work.part(EAST+'筒瓦','D')
    pans=work.part(EAST+'仰瓦','D')
    drips=work.part(EAST+'滴水','D')
    ends=work.part(EAST+'椽头','D')
    for i,(c,r) in sorted(centres.items()):
        rng=Random(24767+173*i)
        n=38 if i<=8 else 34 if i<=13 else 32
        seal(heads,c,r,tilted,n,((-61,.951),(8,1.),(17,.984),(21,.935),(21,.867),(17,.836)),
             rng,rng.choice(GLAZE))
        shield(drips,HALL.at(PITCH*(i-.5),0.),rng,rng.choice(GLAZE))
        pattern=Random(6397+1741*i)
        lay(rolls,HALL,crowns,i*PITCH,sorted(rebate[i]),r,pattern)
        lay(pans,HALL,troughs,(i-.5)*PITCH,None,None,pattern)
    # The previous new members, the wall and all older untouched buildings
    # remain in their own objects. Only the old right half is removed here.
    timber=raw.data.materials.find(TIMBER.name)
    if timber<0:raise ValueError('Fir material slot missing')
    count=0
    for p in pieces(raw):
        if len(p.points)==24 and p.c.x>origin+.001:
            count+=1
            for f in p.faces:f.material_index=timber
    if count!=19:raise ValueError('Flying rafters')
    raw.data.update()
    count=0
    for p in pieces(old):
        if p.c.x<origin+.001:raise ValueError('Old group crosses centre')
        if len(p.points)==16:
            count+=1
            tip(ends,old,p,Random(round(p.c.x*500.)))
    if count!=19:raise ValueError('Rafter caps')
    cut(raw,lambda p:len(p.points)==42,13)
    for ob in (old,lips,caps):bpy.data.objects.remove(ob,do_unlink=True)

def run(dest):
    src=Path(bpy.data.filepath)
    if hashlib.sha256(src.read_bytes()).hexdigest()!=REFERENCE:
        # A staged Blender replay changes the compressed master hash.
        required={'南檐 · 筒瓦 · D':535,'南檐 · 仰瓦 · D':536,'南檐 · 筒瓦当 · M':508,
                  '粉墙 · 勾头 · D':508}
        for name,part in required.items():
            obj=bpy.data.objects.get(name)
            if not obj or any(m.get('wl_part')!=part for m in obj.data.materials):
                raise ValueError('Use the first fitted terrace.')
        if any(o.name.startswith(EAST) for o in bpy.context.scene.objects):
            raise ValueError('South elevation has already been completed.')
    out=Path(dest)/src.name
    if out.exists():raise FileExistsError(out)
    work=Local(bpy.data.objects[MOUTH+'M'])
    extend(work)
    work.finish()
    out.parent.mkdir(exist_ok=True,parents=True)
    from stamp import reset_browser_directory
    reset_browser_directory()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True)
if __name__=='__main__':run(sys.argv[sys.argv.index('--')+1])
