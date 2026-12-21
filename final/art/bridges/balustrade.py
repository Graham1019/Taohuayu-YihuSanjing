"""Panelled stone rails, mouldings and open spandrels built in editable pieces."""
import bpy
import bmesh
import math
import hashlib
from pathlib import Path
from stonework import Shell,projected,runtime
from relief import cap_forms,aliases,sweep,orb,cubic


def nameplate(B):
    """Real raised faces from the same typeface and characters as plaques.py.
    Keep glyph meshes editable and self-contained. No .ttf or image embedded.
    """
    p=Path(B.ff)
    if not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest()!='f4b8a34d1f838fe411540cb7c97b1c384ac9738a876c4104500bc42508b2312a':
        raise ValueError('Supply the original LXGW WenKai Medium used by plaques.py')
    font=bpy.data.fonts.load(str(p))
    words=Shell()
    field=Shell()
    cc=.333 if B.duan else .458
    glyphs=B.scene.name[::-1]
    for i,char in enumerate(glyphs):
        data=bpy.data.curves.new('原字','FONT')
        data.body=char
        data.font=font
        data.size=1
        data.extrude=.016
        data.resolution_u=2
        data.fill_mode='BOTH'
        ob=bpy.data.objects.new('题名母字',data)
        B.studio.objects.link(ob)
        graph=bpy.context.evaluated_depsgraph_get()
        mesh=bpy.data.meshes.new_from_object(ob.evaluated_get(graph),depsgraph=graph)
        bm=bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.000012)
        bm.normal_update()
        bm.verts.ensure_lookup_table()
        bm.verts.index_update()
        l=min(v.co.x for v in bm.verts);r=max(v.co.x for v in bm.verts)
        t=max(v.co.y for v in bm.verts);b=min(v.co.y for v in bm.verts)
        sx=min(.281/(r-l),.302/(t-b))*(.771 if B.duan else 1.)
        # Every character stands on the same field, with the existing
        # right-to-left reading order on both sides of the bridge.
        def pos(co):
            return (sx*(co.x-.5*(l+r))+.453*(i-(len(glyphs)-1)*.5),
                    cc+sx*(co.y-.5*(t+b)),.075+co.z*.352)
        ids=words.line([pos(v.co) for v in bm.verts])
        for f in bm.faces:
            face=[ids[u.index] for u in f.verts]
            a=B.title if f.normal.z>.7 else B.cut if abs(f.normal.z)<.4 else B.inset
            words.face(face,a)
        bm.free()
        bpy.data.meshes.remove(mesh)
        bpy.data.objects.remove(ob,do_unlink=True)
        bpy.data.curves.remove(data)
    bpy.data.fonts.remove(font)
    def frame(hw,hh,z,h,d,mat):
        for k in (-1,1):
            field.block(-hw,hw,cc+k*hh-h*.5,cc+k*hh+h*.5,z,z+d,mat)
            field.block(k*hw-h*.5,k*hw+h*.5,cc-hh+h*.46,cc+hh-h*.46,z-.001,z+d-.0003,mat)
    hw,hh=(.568,.168) if B.duan else (.728,.221)
    frame(hw,hh,.064,.018,.022,B.rail)
    frame(hw-.042,hh-.027,.066,.011,.012,B.echo)
    field.block(.007-hw,hw-.007,cc-hh+.01,cc+hh-.01,.062,.0717,B.inset,1.05)
    field.block(.066-hw,hw-.066,cc-hh+.04,cc+hh-.04,.0694,.0731,B.rail,.882)
    pos=[(0.,B.crown,k*B.zpost,side<0) for k in (-1,1) for side in (-1,1)
         if not B.duan or k!=side]
    for shell,layer,name in ((field,'rim','题名 · 压边'),(words,'script','题名 · 阳刻')):
        o=B.put(B.studio,shell,name,layer,.0013 if layer=='rim' else 0.,1,pivot=(0,0,0),
                closed=layer=='rim')
        aliases(o,B.preview,name,pos)


def cloud(B,body,trim,x,y,z,derivative):
    """Split the slope at the stone's shoulder and carry it into a concave neck."""
    side=[(.123,.207),(.129,.243),(.111,.261),(.087,.281),(.083,.323),(.097,.357),
          (.151,.379),(.197,.385),(.231,.422),(.222,.468),(.239,.489),(.287,.506),
          (.316,.527),(.338,.574),(.333,.606),(.354,.621),(.389,.646),(.401,.701)]
    def section(u,h):
        return [(x+t,y+h+t*derivative,z+s) for t,s in
                ((-u+.004,-.062),(u-.004,-.062),(u,-.058),(u,.058),
                 (u-.004,.062),(-u+.004,.062),(-u,.058),(-u,-.058))]
    body.loft([section(u,h) for u,h in side],B.echo)
    for k in (-1,1):
        center=(x,y+.301,z+.062*k)
        for sign in (-1,1):
            a,b=sign*.16,.518+sign*.16*derivative
            pts=[]
            for j in range(11):
                t=j/10
                q=t*math.pi*1.91+.18
                r=.016+.077*t
                pts.append((x+a+sign*r*math.cos(q),y+b+r*math.sin(q),center[2]))
            sweep(trim,pts,[.0057+.0034*j/10 for j in range(11)],B.echo,1.05,5)
        pts=cubic((x-.171,y+.658-.171*derivative,center[2]),
                  (x-.034,y+.634,center[2]),(x+.114,y+.664,center[2]),
                  (x+.197,y+.632+.197*derivative,center[2]),5)
        sweep(trim,pts,.0065,B.rail,1.01,5)


def post_inlay(shell,B,x,y,z,k):
    # Slim recessed panel with a dropped shoulder on both faces.
    shape=[(.074,.155),(.074,.724),(.062,.731),(.055,.741),(.052,.756),
           (.045,.764),(-.045,.764),(-.052,.756),(-.055,.741),(-.062,.731),
           (-.074,.724),(-.074,.155),(-.055,.137),(.055,.137)]
    loops=[]
    for inset,h,d in ((0.,0.,-.0025),(0.,0.,.0025),(.009,.01,.0048),(.014,.015,.0014)):
        loops.append(shell.line([(x+u*(1.-inset/.074),y+.451+(t-.451)*(1.-h/.312),z+k*d)
                                 for u,t in shape]))
    shell.face(loops[0],B.rail)
    for a,b,mat in zip(loops,loops[1:],(B.inset,B.rail,B.cut)):shell.stitch(a,b,mat)
    shell.face(loops[-1],B.echo)


def chain_field(shell,B,pt,half,contour):
    """Walkway photographs 10118423515 / 10157191557, full and end bays.
    Five pairs of elongated links flank the central coiled relief. Heights
    on the interlacing and the tight centre curves are adjustable estimates.
    """
    edge=half-.031
    pitch=(edge-.153)/5
    for side in (-1,1):
        for i in range(5):
            x=side*(edge-(i+.5)*pitch)
            for row in (-1,1):
                # One rounded loop. The two vertical links overlap slightly
                # and the crest changes height to carry the interlacing.
                rings=[]
                for end in (1,-1):
                    for j in range(6):
                        a=(j/5+(end<0))*math.pi
                        centre=.068+end*.058
                        high=.011+.0029*row*math.cos(a)
                        u=x+row*.007+.006*side*end
                        points=[]
                        for r,h in ((.046,-.002),(.039,high),(.024,.008),(.019,-.0027)):
                            points.append(pt(u+r*math.cos(a),row*(centre+r*math.sin(a)),h))
                        ring=shell.line(points,.978)
                        shell.col[ring[0]]=(.725,.747,.739)
                        shell.col[ring[-1]]=(.644,.671,.663)
                        rings.append(ring)
                for a,b in zip(rings,rings[1:]+rings[:1]):
                    shell.stitch(a,b,B.rail,soft=True)
                if i!=4:
                    p=x-side*.5*pitch
                    contour(shell,[(p+side*.028,row*.104),(p+side*.013,row*.079),
                            (p-side*.016,row*.064),(p-side*.025,row*.078)],
                            [.004,.021,.017,.005],.011,.948)
        # Keep the opposing curls distinct without assigning an iconographic
        # interpretation to the unresolved centre of the photograph.
        def curl(pts,widths,relief=.015):
            contour(shell,[(side*x,side*y) for x,y in pts],widths,relief*.80,.994)
        curl([(-.179,.076),(-.169,.063),(-.137,.088),(-.106,.125),(-.054,.152),
              (-.008,.149),(.024,.121),(.034,.083),(.011,.047),(-.02,.038),
              (-.05,.059),(-.042,.092),(-.018,.102)],
             [.008,.016,.021,.023,.02,.021,.022,.025,.024,.018,.017,.012,.005],.019)
        curl([(-.091,.126),(-.133,.045),(-.135,-.019),(-.112,-.077),
              (-.066,-.087),(-.043,-.044),(-.065,-.017),(-.089,-.028)],
             [.005,.014,.021,.023,.016,.015,.013,.007],.014)
        curl([(-.117,.037),(-.084,.008),(-.037,-.007),(.001,.004),(.053,.041)],
             [.004,.013,.018,.012,.005],.012)


def panels(shell,B,x,v,y,t,z):
    # P09 resolves enough of the walker-facing friezes to distinguish the
    # motifs. The full repeats, depths and far side are provisional.
    half=.5*(v-x)-.155
    cx=.5*(x+v)
    cy=.5*(y+t)+.447
    slope=(t-y)/(v-x)
    for side in (-1,1):
        def pt(d,h,w):
            return (cx+side*d,cy+h+side*d*slope,z+side*(.066+w))
        def contour(obj,path,widths,raised=.018,shade=1.):
            # A tapered line with a triangular crown and a back buried in
            # the carved field. The same relief catches light from either bank.
            rows=[]
            for i,((d,h),r) in enumerate(zip(path,widths)):
                p=path[max(0,i-1)];q=path[min(i+1,len(path)-1)]
                norm=math.hypot(q[0]-p[0],q[1]-p[1])
                dz=(q[0]-p[0])*r/norm
                dy=(p[1]-q[1])*r/norm
                a=raised*(.52+.48*min(1.,r/.02))
                rows.append([pt(d-dy,h-dz,-.002),pt(d-dy*.83,h-dz*.83,.46*a),
                             pt(d+dy*.19,h+dz*.19,a),pt(d+dy,h+dz,-.003)])
            loops=obj.loft(rows,B.rail,shade,soft=True)
            for row in loops:
                obj.col[row[0]]=obj.col[row[-1]]=(.624,.651,.638)
        # Corner cuts and an inset line. The upper edge is shorter and
        # returns squarely into the profiled bottom of the coping.
        rings=[]
        for offset,w in ((0.,-.003),(.003,.007),(.017,.0075),(.022,-.001)):
            h=.199-offset
            u=half-offset
            r=.019
            outline=((-u,-h+r),(-u+r,-h),(u-r,-h),(u,-h+r),
                     (u,h-r),(u-r,h),(-u+r,h),(-u,h-r))
            rings.append(shell.line([pt(d,hh,w) for d,hh in outline]))
        for a,b,mat in zip(rings,rings[1:],(B.inset,B.rail,B.cut)):shell.stitch(a,b,mat)
        shell.stitch(rings[-1],rings[0],B.cut)
        if B.key=='wangshan':
            for start in (-half+.077,0.,half-.077):
                for k in (-1,1):
                    if k*start>.1:continue
                    for g in (-1.,1.):
                        h=g*.144
                        contour(shell,[(start,0.),(start+.047*k,.63*h),(start+.12*k,h),
                                (start+.195*k,.87*h),(start+.237*k,.58*h)],
                                [.008,.019,.026,.024,.005],.026,.968)
                        contour(shell,[(start+.029*k,.316*h),(start+.1*k,.352*h),
                                (start+.15*k,.637*h)], [.005,.027,.007],.017)
        elif B.key=='suolan':
            chain_field(shell,B,pt,half,contour)
        elif B.key=='dongpu':
            for i in range(5):
                start=half*(i-2)*.368
                for k in (-1,1):
                    d=start+.028*k
                    contour(shell,[(d-.083,k*.107),(d-.047,k*.14),(d+.01,k*.145),
                            (d+.072,k*.092),(d+.093,k*.028)],
                            [.008,.017,.019,.023,.006],.024)
                    orb(shell,pt(d,k*.072,.002),(.033,.035,.033),B.echo,.965,6,3)


def rail(B):
    """Stone balustrade at the original pitch and centreline."""
    openings=B.key in ('yingbo','yadi','kuahong')
    for k in (-1,1):
        m=Shell()
        d=Shell()
        z=B.zpost*k
        for i,x in enumerate(B.cols_x):
            y=B.deck(x)
            w=.299 if i in (0,len(B.cols_x)-1) else .255
            m.shaft(x,z,[(y-.009,w,w),(y+.068,w,w),(y+.835,w,w),
                     (y+.891,w,w),(y+.915,w-.018,w-.018)],B.rail,
                     .925+B.rng.uniform(.004,.084),corner=.007)
            for sign in (-1,1):
                post_inlay(d,B,x,y,z+sign*w*.5,sign)
        B.put(B.col3,m,'方望柱 · 银顶','s',gn=.284)
        B.put(B.col3,d,'柱身 · 浅框','f')
        cap=Shell()
        details=Shell()
        support=Shell()
        trim=Shell()
        field=Shell()
        for i,(x,v) in enumerate(zip(B.cols_x,B.cols_x[1:])):
            y,t=B.deck(x),B.deck(v)
            def run(shell,profile,mat,shade=1.,inset=.114):
                a,b=x+inset,v-inset
                shell.course(a,b,y+(t-y)*inset/(v-x),t+(y-t)*inset/(v-x),z,
                             profile,mat,shade)
            run(cap,[(-.092,.012),(.092,.012),(.092,.205),(.083,.219),
                     (-.083,.219),(-.092,.205)],B.rail,.917)
            run(cap,[(-.086,.692),(.086,.692),(.086,.811),(.077,.827),
                     (.051,.838),(0,.843),(-.051,.838),(-.077,.827),(-.086,.811)],B.rail)
            run(details,[(-.073,.674),(.073,.674),(.082,.695),(-.082,.695)],B.echo)
            if abs(x+B.left)<1.e-5 or not openings:
                run(cap,[(-.066,.211),(.066,.211),(.066,.709),(-.066,.709)],B.rail,.973)
                if abs(x+B.left)>1.e-5:panels(field,B,x,v,y,t,z)
            else:
                cloud(B,support,trim,.5*(x+v),.5*(y+t),z,(t-y)/(v-x))
        B.put(B.col3,cap,'横栏 · 地栿与半圆压顶','s',gn=.215)
        B.put(B.col3,details,'承栏 · 线脚','d',.0038)
        B.put(B.col3,support,'通景 · 云托','m',gn=.2)
        B.put(B.col3,trim,'卷纹 · 内线','f')
        B.put(B.col3,field,'栏心 · 浅浮雕','f')
        for side in (-1,1):
            edge=Shell()
            x=side*B.limit
            u=side*B.half
            # The low apron rail continues to the fixed earthward endpoint.
            for a,b in zip(arc_sorted(B,x,u),arc_sorted(B,x,u)[1:]):
                edge.course(a,b,B.deck(a),B.deck(b),z,[(-.123,-.025),(.123,-.025),
                      (.123,.221),(.103,.252),(-.103,.252),(-.123,.221)],B.echo,.86)
            B.put(B.col3,edge,'桥头引坡 · 低槛','m',.003,1,gn=.325)
    cap_forms(B)
    nameplate(B)


def arc_sorted(B,x,u):
    sign=1 if x>0 else -1
    return [x,*[d*sign for d in B.cuts if abs(x)<d<abs(u)],u]
