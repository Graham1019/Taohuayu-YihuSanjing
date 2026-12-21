"""Narrow stage racks and curved service leads. Measured anchors are *not*
moved. Western pitch is fitted only to 1604. The edge-on view leaves the
rear frame, rear access and cable routes indeterminate.
"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from projectors import *

lead=Finish('柔性线 · 橡胶',0x12191d,9,.59,473)
earth=Finish('接地线 · 灰蓝',0x263837,9,.59,473)
def wire(name,code,col,mark,l,path,mat=lead,r=.011):
    # Keep the Bezier handles in the .blend. The evaluated bevel (both cut ends inside boots)
    # passes through the same triangulation and tangent checks as a mesh.
    c=bpy.data.curves.new(name,'CURVE')
    c.dimensions='3D'
    c.resolution_u=5 if l==0 else 2
    c.bevel_depth=r;c.bevel_resolution=2 if l==0 else 1
    c.twist_mode='MINIMUM';c.use_fill_caps=False
    c.materials.append(mat.material())
    spline=c.splines.new('BEZIER');spline.bezier_points.add(len(path)-1)
    for h,pos in zip(spline.bezier_points,path):
        h.co=p(*pos)
        h.handle_left_type=h.handle_right_type='AUTO'
    ob=bpy.data.objects.new(name,c);col.objects.link(ob)
    ob.parent=mark;ob['wl_asset']=code
    hide_proxies(ob,l)
def frame(col,mark,k,l):
    width=(.968,1.216)[k]
    w=.5*width
    high=l==0;mid=l<=1
    code=f'lakeside/rack-{k}-{l}'
    deck=Clay();rail=Clay();brace=Clay()
    # Two continuous dark bearers. Independent transverse seats leave
    # through-water slots in the deck on both sides of every moving head.
    for s in (-.196,.284):
        deck.block(p(0,s,.057),(width-.0008,.046,.086),iron,edge=.005 if high else 0)
    deck.block(p(0,-.442,.081),(width-.0008,.043,.05),steel)
    deck.block(p(0,.039,.091),(.547,.531,.03),paint,edge=.003 if mid else 0)
    for x in (-.199,.199):
        deck.block(p(x,-.082,.052),(.062,.72,.074),outer)
    if mid:
        for s in (-1.,1.):
            x=s*(w-.044)
            deck.block(p(x,-.071,.066),(.059,.753,.063),iron,edge=.006 if high else 0)
            deck.block(p(x,.046,.097),(.134,.484,.018),paint,edge=.005 if high else 0)
            for v in (-.14,.224):
                brace.spin([(.018,.102),(.017,.11),(.012,.112),(.011,.126)],chrome,6,origin=p(x,v,0))
    else:
        for x in (-w+.051,w-.051):
            deck.block(p(x,-.064,.074),(.099,.745,.061),iron)
    # Folded deflector and the row of smaller lamps beyond it in the crop.
    a=p(0,-.194,.175);b=p(0,-.388,.37)
    rail.beam(a,b,width-.105,.028,steel,across=X,edge=.005 if high else 0)
    rail.block(p(0,-.194,.148),(width-.106,.042,.094),iron)
    pivot=p(0,-.391,.432)
    axis=p(0,.815,.579).normalized()
    tangent=X.cross(axis)
    extent=.5*(width-.075)
    rail.beam(pivot-extent*X,pivot+extent*X,.115,.083,outer,across=tangent,
              edge=.011 if mid else 0)
    for x in (-.219,.219):
        rail.beam(p(x,-.443,.078),p(x,-.392,.435),.038,.044,iron,across=X)
        if mid:
            rail.spin([(.034,-.035),(.035,.021),(.028,.032)],iron,10,origin=pivot+X*x,axis=X,u=Z)
            brace.pipe(p(x,-.445,.108),p(x,-.327,.382),.011,paint,count=6)
    if mid:
        rail.beam(pivot-extent*X+axis*.038,pivot+extent*X+axis*.038,.088,.016,shadow,across=tangent)
        for m in range(9):
            q=pivot+X*((m-4)*.211*extent)
            n=12 if high else 6
            if high:rail.spin([(.029,.041),(.031,.046),(.029,.053),(.026,.056),(.021,.056),(.02,.045)],
                   paint,n,axis=axis,u=X,origin=q,cap=0,cyclic=True)
            rail.spin([(.022,.044),(.022,.053),(.016,.056)],led,n,axis=axis,u=X,origin=q)
        if high:
            for m in range(7):
                rail.beam(pivot-X*extent+(m-3)*.014*tangent-.042*axis,
                          pivot+X*extent+(m-3)*.014*tangent-.042*axis,
                          .005,.022,paint,across=tangent)
            for x in (extent,-extent):
                brace.pipe(pivot+X*(x*.983),pivot+X*(x*1.017),.033,steel,count=10)
    else:
        for m in (-3,0,3):
            q=pivot+X*(m*.211*extent)
            rail.beam(q-X*.086+axis*.04,q+X*.086+axis*.04,.023,.012,led,across=tangent)
    # Socket boxes and two strain-relieved leads, one splayed, one coiled.
    if mid:
        for s in (-1.,1.):
            x=s*(w-.055)
            q=p(x,-.035,.16)
            brace.block(q,(.102,.153,.115),iron,edge=.013 if high else 0)
            brace.spin([(.037,.061),(.037,.081),(.029,.089),(.024,.112),(.017,.126)],
                       socket if s<0 else disc,10 if high else 6,origin=q,axis=-Y,u=X)
            if high:
                for d in (.086,.095,.106):
                    brace.spin([(.023,d-.003),(.037,d),(.037,d+.004)],rubber,10,origin=q,axis=-Y,u=X)
        brace.block(p(0,.198,.129),(.204,.061,.046),rubber)
        wire('蓝接驳',code,col,mark,l,[(-w+.055,.083,.16),(-w+.065,.152,.14),
             (-w+.108,.235,.121),(-.218,.25,.12),(-.107,.248,.136),(-.065,.213,.13)],earth,.0115)
        wire('回线',code,col,mark,l,[(w-.055,.083,.16),(w-.045,.183,.137),
             (w-.086,.258,.119),(.247,.27,.12),(.133,.261,.123),(.091,.211,.131)],lead,.011)
        if high:
            # The coil has a small positive pitch, so the return crosses
            # above the outgoing cable. Its size differs on the long tray.
            a=w-.131
            pts=[(a+.064,-.045,.191),(a+.023,.012,.17)]
            for j in range(16):
                t=j*.66
                pts.append((a-.069*sin(t),.105-.074*cos(t),.122+.00225*j))
            pts.extend([(.271,.164,.165),(.204,.216,.152),(.083,.217,.141)])
            wire('余缆',code,col,mark,l,pts,lead,.009)
            for s in (-1,1):
                brace.spin([(.021,.095),(.022,.102),(.019,.114)],solder,8,origin=p(.147*s,.217,0))
            for j in (-1,1):
                q=p((w-.068)*j,-.089,.211)
                brace.pipe(q,q+Z*.015,.009,amber,count=6)
    for c,label in ((deck,'格床'),(rail,'洗灯'),(brace,'接线与紧固')):
        if c.slots:hide_proxies(c.make(label+str(l),code,col,parent=mark),l)
def racks(out):
    new_file('设备排 · 架空格床')
    for k in range(2):
        col=group(['西段','北段'][k])
        root=datum(['西向单元','北向单元'][k],col,((k-.5)*1.412,0,0))
        root['plate']='P1604'
        root['pitch_m']=(.968,1.216)[k]
        for l in range(3):frame(col,root,k,l)
    save_file(out/'ServiceFrame.blend',(1.63,-3.66,1.83),(0,0,.19),54.)
if __name__=='__main__':racks(workspace())
