"""Recess the drip shoulders behind the two short undecorated gable eaves."""
from pathlib import Path
import hashlib, json, sys
from dataclasses import replace
from math import cos, sin, tau
from random import Random
sys.dont_write_bytecode = True
ART = Path('final/art/architecture').resolve()
sys.path[:0] = [str(ART/'yinxun/court'), str(ART/'yinxun'), str(ART)]
import bpy
from stamp import pieces, reset_browser_directory
from fit import GLAZE, RETURN, BED, wash, Local
from fitting import cut
from woodshop import X, Y, Z, V, Stock, TILE_FACE, dist

SOURCE = 'da754f75b9bc214b2fbc0cad833a10e6b9a85408ff01d825a018436175402c49'
AFTER_GABLES = {
    'quay-s':'1d5e44cadd51e9921fcd48dd1c567cbaf3d588b2693e35a7ad6d9ec8fdca8896',
    'quay-m':'cabf50774cfa0c74068653be5d5cbaefa93f3d355adec6ae3c9d5533b0accd1d',
    'quay-d':'bb772d18a5b8aa277eee19ec0a6abeae6c914df66948b461e40df669fcad4464',
    'quay-f':'cbff4eff4b8bffa19879552aadbe487b05da3adade8bb0111bb274ffd1b9a544',
}
PITCH = 3.3415/14.
RADIUS = PITCH*.334
PREFIX = '茶舍 · 歇山 · '
def require(test,note):
    if not test:
        raise ValueError(note)

def previous(path,source=SOURCE,required=AFTER_GABLES):
    sha = hashlib.sha256(path.read_bytes()).hexdigest()
    if sha == source:
        return True
    import numpy as np
    from verify_court import read
    for key in required:
        file = path.parent/'wlx/architecture'/(key+'.wlx')
        if not file.is_file():
            return False
        with np.load(file,allow_pickle=False) as src:
            if json.loads(str(src['meta']))['sha256'] != sha:
                return False
    _,_,data = read(path.parent,'quay')
    return all(data[k]['sha256']==v for k,v in required.items())

def finish(mat,part):
    return replace(mat,name=mat.name.replace(' · 508 ',f' · {part} '),part=float(part))

def chart(angle,u,v):
    c,s=cos(angle),sin(angle)
    return lambda a,b:(a*c-b*s+u,a*s+b*c+v)

def disc(stock,centre,n,t,radius,count,part,rng):
    """Shallow unmarked press. Discrete metric charts replace the repeated cap UV."""
    axis=(n+.032*Z).normalized()
    up=axis.cross(t)
    paint=finish(rng.choice(GLAZE),part)
    edge=finish(RETURN,part)
    u0,v0=rng.uniform(-1.,1.),rng.uniform(-1.8,1.8)
    planar=chart(rng.uniform(-3.,3.),u0,v0)
    # A tucked seat, true lip, rolled front, sloped return and shallow dish.
    sections=[(-71.,.952),(12.,1.),(18.,.982),(21.,.934),
              (20.,.877),(16.,.835),(15.5,.755)]
    if count<=34:del sections[-2]
    curve=[V((d*.001,k*radius)) for d,k in sections]
    run=list(dist(curve))
    angle=[tau*i/count for i in range(count)]
    unit=[t*cos(a)+up*sin(a) for a in angle]
    prev=None
    for j,(d,r) in enumerate(curve):
        ring=stock.ring([centre+axis*d+p*r for p in unit])
        for k,m in enumerate(ring):
            wash(stock,m,.957+.019*unit[k].z+(.032 if j in (2,3) else 0.))
        if j==0:
            anchor=stock.ring([centre+axis*d])[0]
            for k in range(count):
                a=(k+1)%count
                coords=[planar(r*cos(angle[i]),-r*sin(angle[i])) for i in (a,k)]
                stock.face((ring[a],ring[k],anchor),coords+[planar(0.,0.)],paint)
        else:
            for k in range(count):
                a=(k+1)%count
                v,w=[v0+tau*radius*.912*i/count for i in (k,k+1)]
                x,y=u0+run[j-1],u0+run[j]
                stock.face((prev[k],prev[a],ring[a],ring[k]),
                           ((x,v),(x,w),(y,w),(y,v)),edge if j==4 else paint,True)
        prev=ring
    anchor=stock.ring([centre+axis*.0151])[0]
    wash(stock,anchor,.968)
    for k in range(count):
        a=(k+1)%count
        coords=[planar(r*cos(angle[i]),r*sin(angle[i])) for i in (k,a)]
        stock.face((ring[k],ring[a],anchor),coords+[planar(0.,0.)],paint,True)

def plate(stock,p,n,t,idx,part,rng,slope):
    """Keep the original arris height and rounded shoulders under the neighbouring discs."""
    paint=finish(rng.choice(GLAZE),part)
    edge=finish(RETURN,part)
    bed=finish(BED,part)
    u0,v0=rng.uniform(-1.,1.),rng.uniform(-1.8,1.8)
    planar=chart(rng.uniform(-3.,3.),u0,v0)
    # Width and fall in mm. Spread the support over the exposed front
    # so that sky samples are not interpolated solely from tucked edges.
    side=[(7.,109.8),(20.,89.8),(27.,81.),(42.,74.4),
          (58.,67.6),(71.,57.1),(87.,30.8)]
    wing=abs(idx)>4.5
    if wing:side=[(13.,100.4),(27.,81.),(58.,67.6),(87.,30.8)]
    outline=[(-x,h) for x,h in side[::-1]]+[(0.,23.+.39*PITCH*1000.)]+side
    rows=[]
    for u,drop in outline:
        x=u*.001
        h=-drop*.001
        face=.078-.0125*(u/87.)**2
        # Through the bed, then rolled over the leading edge. Tuck the
        # outer shoulders behind the two neighbouring pressed faces.
        local=[(-.004,-.003),(face-.009,.008),(face-.003,.005),
               (face,-.003),(face+.0006,.48*h),(face+.0004,h+.011),
               (face-.001,h+.005),(face-.006,h),(face-.018,h+.001),
               (face-.032,h*.8),(-.004,h*.46)]
        if wing:
            local=[local[j] for j in (0,1,3,5,7,8,9,10)]
        ring=stock.ring([p+t*x+n*v+Z*(z+x*slope) for v,z in local])
        for j,m in enumerate(ring):
            wash(stock,m,.963+.021*sin(x*32+idx*1.34)-.024*(j>=8))
        rows.append(ring)
    # A shared metric chart on the top return, and a ruled strip for
    # each narrow turnover below the fall. A separate arc on each
    # sloping row avoids stretching the pointed centre into a triangle.
    charts={}
    top=2 if wing else 3
    back=len(rows[0])-1
    toe=3 if wing else 5
    for row in rows:
        values=list(dist([stock.vertices[m] for m in row[:top+1]]))
        for k,m in enumerate(row[:top+1]):
            charts['top',m]=(u0+(stock.vertices[m]-p).dot(t),v0+values[k])
    for k in range(toe,back):
        # Develop each return about its successive transverse edges.
        # Propagate the common side length, even at the pointed nose.
        a=stock.vertices[rows[0][k]]
        b=stock.vertices[rows[0][k+1]]
        low=V((u0,v0+k*.031))
        high=low+V((0.,(b-a).length))
        for j,row in enumerate(rows):
            d=stock.vertices[row[k]]
            c=stock.vertices[row[k+1]]
            if j:
                edge_axis=(b-a).normalized()
                rise=(high-low).normalized()
                along=V((rise.y,-rise.x))
                def project(q):
                    depth=(q-a).dot(edge_axis)
                    return low+rise*depth+along*(q-a-edge_axis*depth).length
                lower,upper=project(d),project(c)
                centre=(lower+upper)*.5
                offset=(upper-lower).normalized()*(.5*(c-d).length)
                low,high=centre-offset,centre+offset
            charts[k,row[k]]=tuple(low)
            charts[k,row[k+1]]=tuple(high)
            a,b=d,c
    for j,(left,right) in enumerate(zip(rows,rows[1:])):
        for k in range(len(left)):
            k1=(k+1)%len(left)
            indices=(left[k],left[k1],right[k1],right[k])
            pts=[stock.vertices[i]-p for i in indices]
            if top<=k<toe:
                uv=[planar(q.dot(t),q.z) for q in pts]
            elif k==back:
                uv=[(u0+q.dot(t),v0+q.z) for q in pts]
            else:
                band='top' if k<top else k
                uv=[charts[band,q] for q in indices]
            stock.face(indices,uv,edge if k in (toe+1,toe+2) else bed if k==back else paint,True)
    for seq,sign in ((rows[0][::-1],-1.),(rows[-1],1.)):
        points=[stock.vertices[i]-p for i in seq]
        stock.face(seq,[(u0+q.dot(n)*sign,v0+q.z) for q in points],paint)

def fascia(ob,mid,n,t,part):
    """Rechart the original vertical cells. Keep the old clay colour and every station."""
    m=ob.data
    p=replace(TILE_FACE,name=f'院 · {part} 山檐底灰',part=float(part)).material()
    m.materials.append(p)
    st=m.uv_layers.active.data
    count=0
    project=chart(.39,.53,-.82)
    for face in m.polygons:
        if m.materials[face.material_index].name!=TILE_FACE.name:
            continue
        centre=ob.matrix_world@face.center-mid
        require(abs(centre.dot(n))<.000003 and abs(centre.dot(t))<3.342,'Fascia profile')
        face.material_index=len(m.materials)-1
        for lid,vid in zip(face.loop_indices,face.vertices):
            q=ob.matrix_world@m.vertices[vid].co-mid
            st[lid].uv=project(q.dot(t),q.z)
        count+=1
    require(count==30,'Fascia inventory')
    m.update()

def attach(work,side,sign,part):
    n,t=X*sign,Y*sign
    mid=V((12.159+sign*4.806,3.176,3.047))
    name=PREFIX+side+'瓦 · '
    bank=bpy.data.objects[name+'筒瓦当 · M']
    sheet=bpy.data.objects[name+'D']
    stock=Stock()
    sample=list(pieces(bank))
    require(len(sample)==1 and len(sample[0].points)==42 and len(bank.modifiers)==1,'Original stop')
    line=next(q for q in bank.modifiers[0].node_group.nodes if q.bl_idname=='GeometryNodeMeshLine')
    step=V(line.inputs['Offset'].default_value)
    require(line.inputs['Count'].default_value==9 and (step-t*PITCH).length<.000002
            and not V(line.inputs['Start Location'].default_value).length,'Original repeat')
    pts=[bank.matrix_world@v.co for v in sample[0].points[14:28]]
    origin=sum(pts,V())/14.-.014*(n+Z*.032).normalized()
    require((origin-bank.location).length<.000003 and abs((pts[0]-origin).dot(t)-RADIUS)<.000003,
            'Original radius')
    require((bank.location+step*4-mid-.067*n-.002*Z).length<.000003,'Changed origin')
    outer=bpy.data.objects[name+'M']
    centres={i:(bank.location+(i+4)*step,RADIUS) for i in range(-4,5)}
    axis=(n+.032*Z).normalized()
    for piece in pieces(outer):
        if len(piece.points)!=42 or len(piece.faces)!=29:continue
        ring=[outer.matrix_world@v.co for v in piece.points[14:28]]
        c=sum(ring,V())/14.
        r=(c-ring[0]).length
        i=round((c-mid).dot(t)/PITCH)
        require(i not in centres and abs((c-mid).dot(t)-i*PITCH)<.000004
                and .077<r<.082,'Old outer spindle')
        centres[i]=c-.014*axis,r
    require(sorted(centres)==list(range(-13,14)),'Complete end gable')
    # Preserve every axis, raised shoulder, and end diameter. Increase the
    # angular sampling only at the near lip and both oblique sight lines.
    spans=(20,20,20,20,20,20,20,20,22,56,52,52,52,50,54,56,44,38,
           34,32,30,28,28,26,24,24,20)
    for i,(centre,radius) in sorted(centres.items()):
        disc(stock,centre,n,t,radius,spans[i+13],part,Random(part*377+161*i))
    cut(outer,lambda p:len(p.points)==42 and len(p.faces)==29,18)
    tmp=stock.build('瓦端 · 换面',None,bank.users_collection[0],base=bank.location)
    bank.modifiers.clear()
    old=bank.data
    bank.data=tmp.data
    bpy.data.objects.remove(tmp,do_unlink=True)
    if not old.users:bpy.data.meshes.remove(old)
    bank.data.name=bank.name
    bank.data.update()
    drips=work.part('山檐 · '+side+'滴水','D')
    drips_seen=set()
    rolls_seen=set()
    turn=axis.cross(t)
    m=sheet.data
    for elem in pieces(sheet):
        if len(elem.points)==18 and len(elem.faces)==11:
            i=round((elem.c-mid).dot(t)/PITCH-.5)
            require(i not in drips_seen,'Repeated drip')
            drips_seen.add(i)
            # Preserve the measured tip centre and fall. Rise gradually
            # across the plate where the last few heads curl upwards.
            fall=.023+.39*PITCH
            p=mid+t*((i+.5)*PITCH)+Z*(elem.lo.z+fall-mid.z)
            slope=(centres[i+1][0].z-centres[i][0].z)/PITCH
            plate(drips,p,n,t,i+.5,part,Random(part*654+192*i),slope)
            continue
        if m.materials[elem.faces[0].material_index]['wl_kind']!=7:continue
        i=round((elem.c-mid).dot(t)/PITCH)
        require(i not in rolls_seen and len(elem.points)%6==0 and len(elem.faces)%5==0,
                'Original roll profile')
        rolls_seen.add(i)
        centre,radius=centres[i]
        # Bury the first row inside the closed end. At the rear join the
        # original five-sided roll must fit inside a continuous thin rim.
        # Retain the next and all following rows, including their UVs.
        row=elem.points[:6]
        upper=elem.points[6:12]
        coords={}
        for k,vert in enumerate(row):
            q=sheet.matrix_world@vert.co
            require(.071<(q-mid).dot(n)<.085,'Original leading station')
            second=sheet.matrix_world@upper[k].co-centre
            unit=turn*sin(tau*k/10.)-t*cos(tau*k/10.)
            d=-.058
            blend=(-.071-d)/(second.dot(axis)-d)
            require(0.<blend<.24,'Changed upper station')
            # Meet the old slope under the round edge, retaining a
            # 3.0–4.5 mm shadow at the back on the usual pitch.
            rear=second-axis*second.dot(axis)
            h=(.905*radius-blend*rear.length)/(1.-blend)
            require(.7*radius<h<.95*radius,'Leading half-cylinder')
            point=centre+axis*d+unit*h
            coords[vert.index]=(point,upper[k].index)
            vert.co=sheet.matrix_world.inverted()@point
        uv=m.uv_layers.active.data
        marker={}
        for f in elem.faces[:5]:
            for loop,vid in zip(f.loop_indices,f.vertices):
                if vid not in coords:marker[vid]=tuple(uv[loop].uv)
        points=[coords[v.index][0] for v in row]
        run=list(dist(points))
        for f in elem.faces[:5]:
            for loop,vid in zip(f.loop_indices,f.vertices):
                if vid not in coords:continue
                point,index=coords[vid]
                j=index-upper[0].index
                length=(sheet.matrix_world@m.vertices[index].co-point).length
                uv[loop].uv=(marker[index][0]-length,run[j])
    require(drips_seen==set(range(-13,13)) and rolls_seen==set(centres),'Incomplete eave')
    sheet.data.update()
    cut(sheet,lambda p:len(p.points)==18 and len(p.faces)==11,26)
    fascia(bpy.data.objects[PREFIX+side+'坡 · S'],mid,n,t,part)

def main(folder):
    src=Path(bpy.data.filepath)
    dest=Path(folder)/'QuyuanTerrace.blend'
    if dest.exists():raise FileExistsError(dest)
    require(src.name==dest.name and previous(src),'Fit the gable heads before the roundels')
    workshop=Local(bpy.data.objects[PREFIX+'西瓦 · M'])
    attach(workshop,'西',-1,540)
    attach(workshop,'东',1,541)
    workshop.finish()
    reset_browser_directory()
    require(not any(p.startswith('/') and not p.startswith('//') for p in bpy.utils.blend_paths(absolute=False)),
            'Machine-dependent reference')
    dest.parent.mkdir(exist_ok=True,parents=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(dest.resolve()),compress=True,relative_remap=False)
if __name__=='__main__':
    main(sys.argv[sys.argv.index('--')+1])
