"""Subdivide the local sleeves and wrap the exposed laps onto their fired profiles."""
from dataclasses import replace
from pathlib import Path
from math import pi,cos,sin
import sys
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import bmesh
import fit_caps as caps
from mathutils.bvhtree import BVHTree
from woodshop import PLATES
from fitting import cut
from charts import chart as sweep_chart
from fit_caps import require, PREFIX, PITCH, pieces, reset_browser_directory, Local, bpy, V, X, Y, Z

SOURCE='573aee5b755c3f73f6e6af8798ff01376b05b4d3cbe956c4fe6b78f919e44dae'
AFTER_CAPS={
    'quay-s':'67139d951c07dfae9fb325f277ef37943f3897b5c816610e49199a637be83843',
    'quay-m':'86e5dc3fbb40f1d07a5061f04f2c7398e1755f92e7cbaebe00d584cd08528ab3',
    'quay-d':'42c8b30db84ff734647f801d9bbdc6a0ff437e37893230bfb355643fa64a16f0',
    'quay-f':'cbff4eff4b8bffa19879552aadbe487b05da3adade8bb0111bb274ffd1b9a544',
}

def selected(lane,depth):
    # Keep the first lip, the close oblique run, and the three deep
    # courses visible down the channels over the centre support.
    return depth<.14 or (abs(lane)<=4 and depth<=.82) or (-2<=lane<=0 and depth<=1.45)

def fit(work,side,sign):
    n,t=X*sign,Y*sign
    mid=V((12.159+sign*4.806,3.176,3.047))
    source=bpy.data.objects[PREFIX+side+'瓦 · F']
    sheet=bpy.data.objects[PREFIX+side+'瓦 · D']
    # Distinguish only the consistently wound fragments. Preserve each
    # old firing colour, and leave the other faces of the mixed D object.
    paint={mat.name:replace(mat,name='山檐 · 542 '+mat.name,part=542.) for mat in PLATES}
    def identify(piece):
        i=round((piece.c-mid).dot(t)/PITCH)
        d=(mid-source.matrix_world@piece.points[4].co).dot(n)
        return i,d
    laps=[]
    last={}
    for piece in pieces(source):
        require(len(piece.points)==12 and len(piece.faces)==6,'Old raised overlap')
        i,d=identify(piece)
        if not selected(i,d):continue
        mat=paint[source.data.materials[piece.faces[0].material_index].name]
        laps.append((i,d,mat))
        last[i]=max(d+.044,last.get(i,0.))
    require(sorted(last)==list(range(-13,14)),'Changed front laps')
    m=sheet.data
    tag={}
    for idx,mat in enumerate(list(m.materials)):
        if mat.name not in paint:continue
        tag[idx]=len(m.materials)
        m.materials.append(paint[mat.name].material())
    bm=bmesh.new()
    bm.from_mesh(m)
    # Appending a cut invalidates BMesh indices. Keep stable handles.
    verts=tuple(bm.verts)
    original=tuple(bm.faces)
    uv=bm.loops.layers.uv.active
    rails={}
    remove=[]
    matrix=sheet.matrix_world
    inverse=matrix.inverted()
    for piece in pieces(sheet):
        if m.materials[piece.faces[0].material_index]['wl_kind']!=7:continue
        i=round((piece.c-mid).dot(t)/PITCH)
        require(len(piece.points)%6==0 and len(piece.faces)%5==0,'Tile sector')
        pts=[verts[p.index] for p in piece.points]
        faces=[original[f.index] for f in piece.faces]
        rows=[pts[j:j+6] for j in range(0,len(pts),6)]
        count=len(rows)
        width=((matrix@rows[1][5].co)-(matrix@rows[1][0].co)).dot(t)*.5
        require(.077<width<.082,'Inherited radius')
        end=next((j for j in range(1,count)
             if min((mid-matrix@v.co).dot(n) for v in rows[j][1:-1])>last[i]+.004),count-1)
        # Split the visible longitudinal bands, then fan back to the
        # original six controls. No T-junction at the join.
        rings=[]
        chart={}
        for f in faces:
            for loop in f.loops:
                chart[loop.vert]=loop[uv].uv.copy()
        for j in range(end+1):
            old=rows[j]
            ring=[]
            for k,(a,b) in enumerate(zip(old,old[1:])):
                x0=pi*k/5.
                x1=pi*(k+1)/5.
                angle=(x0+x1)*.5
                if j==0:
                    # Circular seat inside the closed lip. Eagerly
                    # falling back to its chord would pinch the shoulder.
                    axis=(n+.032*Z).normalized()
                    up=axis.cross(t)
                    pa,pb=matrix@a.co,matrix@b.co
                    da,db=up*sin(x0)-t*cos(x0),up*sin(x1)-t*cos(x1)
                    r=(pb-pa).dot(db-da)/(db-da).length_squared
                    p=(pa+pb)*.5+(up*sin(angle)-t*cos(angle)-(da+db)*.5)*r
                else:
                    alpha=(cos(x0)-cos(angle))/(cos(x0)-cos(x1))
                    bias=1.06*width*(sin(angle)-(1.-alpha)*sin(x0)-alpha*sin(x1))
                    p=(matrix@a.co).lerp(matrix@b.co,alpha)+Z*bias
                vertex=bm.verts.new(inverse@p)
                chart[vertex]=chart[a].lerp(chart[b],.5)
                ring.extend((a,vertex))
            ring.append(old[-1])
            rings.append(ring)
        rails[i]=[[matrix@v.co for v in row] for row in rings]
        def add(nodes,material):
            f=bm.faces.new(nodes)
            f.material_index=tag[material]
            f.smooth=True
            for loop in f.loops:
                loop[uv].uv=chart[loop.vert]
        for j,r in enumerate(rings):
            if j+1>=count:break
            for k in range(5):
                a,b,c=r[2*k:2*k+3]
                mat=faces[5*j+k].material_index
                if j<end:
                    d,e,f=rings[j+1][2*k:2*k+3]
                    add((a,b,e,d),mat)
                    add((b,c,f,e),mat)
                else:
                    d,f=rows[j+1][k:k+2]
                    add((a,b,d),mat)
                    add((b,c,f),mat)
                    add((b,f,d),mat)
                remove.append(faces[5*j+k])
    bmesh.ops.delete(bm,geom=remove,context='FACES_ONLY')
    bmesh.ops.delete(bm,geom=[e for e in bm.edges if not e.link_faces],context='EDGES')
    bm.normal_update()
    bm.to_mesh(m)
    bm.free()
    m.update()
    m.calc_loop_triangles()
    rolls=BVHTree.FromPolygons([matrix@p.co for p in m.vertices],
        [tuple(q.vertices) for q in m.loop_triangles if m.materials[q.material_index]['wl_kind']==7],
        all_triangles=True)
    def support(p):
        hit=rolls.ray_cast(p+.16*Z,-Z,.32)[0]
        require(hit is not None,'Missing contact with the old roll')
        return hit.z
    stock=work.part('山檐 · '+side+'搭口','F')
    def at(i,k,d):
        for row,after in zip(rails[i],rails[i][1:]):
            a,b=row[k],after[k]
            u,v=(mid-a).dot(n),(mid-b).dot(n)
            if u-.00001<=d<=v+.00001:
                p=a.lerp(b,(d-u)/(v-u))
                p.z=support(p)
                return p
        raise ValueError((side,i,k,d,u,v))
    for i,d,mat in laps:
        rows=[]
        for offset,high in ((-.007,-.0028),(.001,.0068),(.009,.0074),(.043,-.0028)):
            row=[]
            for k in range(1,10):
                p=at(i,k,d+offset)
                weight=(0.,.56,.89,1.,1.,1.,.89,.56,0.)[k-1]
                row.append(p+Z*(-.0028+weight*(high+.0028)))
            rows.append(row)
        stock.patch(rows,mat,soft=True,uv=sweep_chart(rows))
    stock.tints[0]=(1.,1.,1.)
    cut(source,lambda p:selected(*identify(p)),len(laps))
    print('Overlap',side,len(laps),len(stock.polygons)*2)

def main(path):
    src=Path(bpy.data.filepath)
    dest=Path(path)/'QuyuanTerrace.blend'
    if dest.exists():raise FileExistsError(dest)
    require(src.name==dest.name and caps.previous(src,SOURCE,AFTER_CAPS),'Fit the side roundels first')
    work=Local(bpy.data.objects[PREFIX+'西瓦 · F'])
    fit(work,'西',-1)
    fit(work,'东', 1)
    work.finish()
    reset_browser_directory()
    require(not any(p.startswith('/') and not p.startswith('//') for p in bpy.utils.blend_paths(absolute=False)),
            'Machine-dependent reference')
    dest.parent.mkdir(exist_ok=True,parents=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(dest.resolve()),compress=True,relative_remap=False)
if __name__=='__main__':
    main(sys.argv[sys.argv.index('--')+1])
