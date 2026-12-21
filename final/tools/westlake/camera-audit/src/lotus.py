#!/usr/bin/env python3
"""Portable reconstruction check for the five Yue Lake photographs.

Uses only Python's standard library. Axes are in metres (X east, Z south),
water is Y=0, azimuth is clockwise from north. Image coordinates are in the
uncropped reference rectangle from the top left. See README for sources.
"""
import argparse
import csv
import math as m
from pathlib import Path
from statistics import median


def plus(a, b, factor=1.0):
    return tuple(x + factor*y for x, y in zip(a, b))


def sub(a, b):
    return plus(a, b, -1)


def unit(a):
    length = m.hypot(*a)
    return tuple(x/length for x in a)


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def perp(a):
    return -a[1], a[0]


def az(v):
    return m.degrees(m.atan2(v[0], -v[1])) % 360


def heading(a):
    return m.sin(m.radians(a)), -m.cos(m.radians(a))


def cross(a, b):
    return a[0]*b[1] - a[1]*b[0]


def world(longitude, latitude):
    return (longitude-120.145)*96250., (30.245-latitude)*110850.


def line(p0, p1, t):
    return plus(p0, sub(p1, p0), t)


def point(p, axis, x, z):
    return plus(plus(p, axis, x), perp(axis), z)


# Endpoint pairs sampled from OpenStreetMap, copyright OpenStreetMap
# contributors (ODbL 1.0). These are map coordinates, not camera geotags.
EAST = (world(120.1277841, 30.2530292), world(120.1278589, 30.2526995))  # 51714392
WEST = (world(120.1266899, 30.2528398), world(120.1266597, 30.2529910))  # 51714399
SOUTH = (world(120.1291083, 30.2519803), world(120.1291160, 30.2523980))  # 51714396
FOLD = (world(120.1294510, 30.2524619), world(120.1294510, 30.2526032))
A = (-1697.8, -893.4)  # Candidate from two aerial images, not a named map node.
B = line(*EAST, .5)
C = line(*WEST, .73)
# Match the rounded stations of the actual structure for the control-point test.
BO = (-1653.4306, -871.7632)
U = unit((7.1995, 36.5472))
V = unit((46.30, .75))
R = plus((-1529.58, -773.77), perp(V), -24.75)
ISLET = unit((.998, .058))
WOOD = unit((.98915, .14695))
# For each reference, image pixels, eye, target and vertical FOV. The extra
# 1558 angle represents the hypothesis of a crop without export resizing.
VIEWS = {
    'K1A1558': (600, 800, -1496.59125, 2.63, -836.45, -1647.4210594, 3.0768054, -889.8388435, 26.9706403),
    'K1A1558-alt': (600, 800, -1496.5912, 2.63, -839.4905, -1649.3177, 3.08, -887.6024, 23.306),
    'K1A1566': (920, 690, -1529.1017, 2.63, -803.4078, -1650.1494, 11.23, -877.4186, 13.747),
    'K1A1575': (533, 800, -1529.1017, 2.63, -803.4078, -1655.4504, 6.19, -867.9534, 8.508),
    'O02': (740, 430, -1702.7316, 1.49, -808.5432, -1712.4952, 1.87, -894.254, 16.5),
    'T02': (800, 533, -1682.67237, 2.47059, -888.09684, -1654.22571, 3.21499, -870.41475, 9.79820),
}


class Lens:
    def __init__(self, width, height, pos, altitude, yaw, pitch, focal):
        self.w, self.h, self.pos, self.y, self.f = width, height, pos, altitude, focal
        self.axis = heading(yaw)
        self.yaw = yaw
        self.pitch = m.radians(pitch)

    @classmethod
    def view(cls, w, h, x, y, z, tx, ty, tz, vfov):
        v = tx-x, tz-z
        return cls(w, h, (x, z), y, az(v), m.degrees(m.atan2(ty-y, m.hypot(*v))),
                   .5*h/m.tan(m.radians(vfov/2)))

    def project(self, p, y):
        q = sub(p, self.pos)
        x, d = dot(q, perp(self.axis)), dot(q, self.axis)
        a = y-self.y
        c, s = m.cos(self.pitch), m.sin(self.pitch)
        r = c*d+s*a
        if r <= 0:
            raise ValueError('control behind camera')
        return self.w*.5+self.f*x/r, self.h*.5-self.f*(c*a-s*d)/r

    def ray(self, u, v):
        along = self.f*m.cos(self.pitch)+(v-self.h*.5)*m.sin(self.pitch)
        return plus((along*self.axis[0], along*self.axis[1]), perp(self.axis), u-self.w*.5)

    def tree_height(self, p, v):
        depth = dot(sub(p, self.pos), self.axis)
        return self.y + depth*m.tan(self.pitch-m.atan2(v-self.h*.5, self.f))


def column_gap(frame, pixel_width, sensor_crop_width, lens_mm, left_u, right_u, factor=1.):
    """Horizontal angle estimate using an EOS R7, ignoring small lens distortion."""
    f = 6960/22.3*lens_mm*pixel_width/sensor_crop_width*factor
    gap = m.degrees(m.atan2(right_u-pixel_width/2, f)-m.atan2(left_u-pixel_width/2, f))
    return frame, gap, f


def origin_on_walk(span, far, near, target):
    def equation(t):
        p = line(*span, t)
        return (az(sub(near, p))-az(sub(far, p))-target+180) % 360-180
    lo, hi = 0., 1.
    if equation(lo)*equation(hi)>0:
        raise ValueError('bearing difference misses walk')
    for _ in range(60):
        mid = .5*(lo+hi)
        if equation(lo)*equation(mid) <= 0:
            hi = mid
        else:
            lo = mid
    return line(*span, .5*(lo+hi))


def east_controls():
    out = []
    # (label, XZ, Y, read u, read v, per-component weight denominator)
    for face, sign, u, v in (('远', -1, 133, 236), ('近', 1, 273, 380)):
        for end, direction, read in (('北', -1, u), ('南', 1, v)):
            p = point(BO, U, direction*.751, sign*1.18)
            out.append(('东拱'+face+'面'+end+'顶柱', p, 2.471, read, 336, 3))
    for name, extra, y, u, v in (('近面南坡趾', 0., 1.769, 498, 397),
                                 ('南平桥一柱', 1.39, 1.741, 586, 398),
                                 ('南平桥二柱', 3.45, 1.741, 712, 397)):
        out.append((name, point(BO, U, 2.554+extra, 1.18), y, u, v, 4))
    for side, label, read in ((1, '东北', 211), (-1, '西南', 419)):
        out.append(('九曲桥亭'+label+'檐角', point(R, V, 5.18*side, -4.028*side), 4.791, read, 296, 7))
    for side, label, u, v in ((1, '东', 282, 266), (-1, '西', 345, 264)):
        out.append(('九曲桥亭'+label+'正脊端', point(R, V, 3.482*side, 0), 6.607, u, v, 7))
    out.append(('远亭水线（约）', R, 0., 312, 374, 15))
    return out


def linear_solve(matrix, rhs):
    """Pivoted elimination, only for the small damped normal equations."""
    n = len(rhs)
    a = [row[:] + [b] for row, b in zip(matrix, rhs)]
    for i in range(n):
        pivot = max(range(i,n), key=lambda j:abs(a[j][i]))
        a[i], a[pivot] = a[pivot], a[i]
        scale = a[i][i]
        if abs(scale) < 1e-15:
            raise ArithmeticError('singular normal equations')
        a[i] = [value/scale for value in a[i]]
        for j in range(n):
            if i != j:
                a[j] = [u-a[j][i]*v for u,v in zip(a[j],a[i])]
    return [row[-1] for row in a]


def fit_t02():
    """Jointly fit camera position, heading, inclination and focal length."""
    controls = east_controls()
    def cost(a):
        x, z, y, yaw, tilt, f = a
        lens = Lens(800, 533, (x,z), y, yaw, tilt, f)
        err = []
        for _, p, h, u, v, sigma in controls:
            left, top = lens.project(p,h)
            err.extend([(left-u)/sigma, (top-v)/sigma])
        # The photographic station is tentatively on the garden terrace.
        local = sub((x,z), A)
        err.extend([(dot(local,ISLET)-15.45)/1.4, (dot(local,perp(ISLET))-4.41)/.125,
                    (y-2.53)/.1, (yaw-121.89)/5., (tilt-1.279), (f-3066.)/400.])
        return err
    a = [-1682.55,-888.02,2.48,121.89,1.279,3066.]
    damping = .001
    n = len(a)
    for _ in range(64):
        r = cost(a)
        jac = []
        for i, h in enumerate((1e-5,1e-5,1e-6,1e-6,1e-6,.001)):
            left, right = list(a), list(a)
            left[i] -= h
            right[i] += h
            jac.append([(u-v)/(2*h) for u,v in zip(cost(right),cost(left))])
        matrix = [[dot(x,y) for y in jac] for x in jac]
        for i in range(n):
            matrix[i][i] *= 1.+damping
        step = linear_solve(matrix, [-dot(c,r) for c in jac])
        proposal = plus(a,step)
        e = cost(proposal)
        gain = dot(r,r)-dot(e,e)
        if gain > 0:
            a = proposal
            if gain < 1.e-13:
                break
            damping = max(damping*.25,1.e-12)
        else:
            damping *= 7.
    x,z,y,yaw,pitch,f = a
    eye = (x,z)
    reach = m.hypot(*sub(eye, BO))
    tx,tz = plus(eye,heading(yaw),reach)
    ty = y+reach*m.tan(m.radians(pitch))
    return (800,533,x,y,z,tx,ty,tz,2*m.degrees(m.atan2(266.5,f)))


def observed(key):
    """A missing v means only the horizontal separation is reliably readable."""
    if key == 'T02':
        return east_controls()
    if key.startswith('K1A1558'):
        return [('东拱轴',B,1.887,101,None,None),('西后拱轴',C,1.836,6,None,None)]
    if key == 'K1A1566':
        return [('阁顶', A,12.453,295,369,None),('东拱轴', B,2.471,328,None,None)]
    if key == 'K1A1575':
        return [('阁顶', A,12.453,362,257,None),('东拱轴', B,2.471,430,None,None)]
    if key == 'O02':
        return [
            ('阁顶',A,12.453,624,32,None),
            ('南窗左上层槛',point(A,WOOD,-2.488,2.596),6.740,576,128,None),
            ('南窗右上层槛',point(A,WOOD,2.488,2.596),6.740,669,128,None),
            ('南窗左下层槛',point(A,WOOD,-2.994,3.307),2.005,563,206,None),
            ('南窗右下层槛',point(A,WOOD,2.994,3.307),2.005,675,206,None),
            ('下檐中',point(A,WOOD,0,5.26),5.59,620,147,None),
            ('上檐中',point(A,WOOD,0,4.302),8.76,620,89,None)]
    raise KeyError(key)


def write(path, head, rows):
    with path.open('w',encoding='utf-8-sig',newline='') as f:
        table=csv.writer(f,lineterminator="\n")
        table.writerow(head.split(','))
        for row in rows:
            table.writerow([round(x,7) if isinstance(x,float) else x for x in row])


def stereo(a,b):
    rows=[]
    p1=[(294,132),(351,169),(419,164),(468,171)]
    p2=[(637,25),(714,95),(827,83),(889,105)]
    for j,(u,v) in enumerate(zip(p1,p2),1):
        r,s=a.ray(*u),b.ray(*v)
        t=cross(sub(b.pos,a.pos),s)/cross(r,s)
        p=plus(a.pos,r,t)
        y1=a.tree_height(p,u[1])
        y2=b.tree_height(p,v[1])
        rows.append([j,*u,*v,*p,y1,y2,abs(y1-y2)])
    return rows


def photo_poses(table):
    if not table:
        return {}
    out={}
    with table.open(encoding='utf-8-sig') as f:
        for row in csv.DictReader(f):
            key=row['id'].split('retake-')[-1]
            if key not in VIEWS:
                continue
            out[key]=tuple(float(row[k]) for k in
                           ('width','height','x','y','z','aim_x','aim_y','aim_z','vfov_deg'))
    return out


def report(folder, table):
    folder.mkdir(parents=True,exist_ok=True)
    values=[]
    for key,p in [('A',A),('B',B),('C',C),('R',R)]:
        values.append((key,*p,120.145+p[0]/96250,30.245-p[1]/110850))
    write(folder/'lotus_anchors.csv','point,x,z,lon,lat',values)
    # Trace the two independent azimuth constraints back to the surveyed walks.
    matches=[column_gap('K1A1575',533,4640,150,362,430),
             column_gap('K1A1566',920,4013,40,295,328),
             column_gap('K1A1558-alt',600,3862,40,6,101),
             column_gap('K1A1558',600,3862,40,6,101,.86)]
    fits=[]
    for key,gap,focal in matches:
        double_arch=key.startswith('K1A1558')
        far,axis=(C,FOLD) if double_arch else (A,SOUTH)
        lens=Lens.view(*VIEWS[key])
        far_angle=az(sub(far,lens.pos))
        near_angle=az(sub(B,lens.pos))
        p=origin_on_walk(axis,far,B,gap)
        fits.append((key,focal,gap,*p,*lens.pos,far_angle,near_angle,near_angle-far_angle-gap))
    write(folder/'lotus_bearings.csv',
          'view,focal_px,read_deg,axis_fit_x,axis_fit_z,used_x,used_z,far_deg,near_deg,used_minus_read_deg', fits)
    # The two fits for 1558 both explain the arches. Compare the treetop heights.
    trees=[]
    for key in ('K1A1558-alt','K1A1558'):
        rows=stereo(Lens.view(*VIEWS[key]),Lens.view(*VIEWS['K1A1566']))
        print(key,'median height disagreement %.3f m'%median(x[-1] for x in rows))
        trees.extend([[key]+x for x in rows])
    write(folder/'lotus_trees.csv',
          'view,index,u_1558,v_1558,u_1566,v_1566,x,z,y_1558,y_1566,abs_delta_m',trees)
    fitted=fit_t02()
    active=photo_poses(table)
    sets=[('reconstruction',VIEWS),('fit',{'T02':fitted}),('runtime',active)]
    controls=[]
    lenses=[]
    summaries=[]
    for origin,views in sets:
        for key,pose in views.items():
            lens=Lens.view(*pose)
            lenses.append((origin,key,*pose,lens.yaw,m.degrees(lens.pitch),lens.f))
            dv=[]
            du=[]
            for name,p,y,u,v,sigma in observed(key):
                x,z=lens.project(p,y)
                du.append(x-u)
                if v is not None:
                    dv.append(z-v)
                controls.append((origin,key,name,p[0],y,p[1],u,v,x,z,x-u,None if v is None else z-v,sigma))
            def rms(values):
                return m.sqrt(dot(values,values)/len(values)) if values else None
            combined=rms(du+dv)
            both=m.sqrt((dot(du,du)+dot(dv,dv))/len(du)) if len(du)==len(dv) else None
            summaries.append((origin,key,len(du),len(dv),rms(du),rms(dv),combined,both))
            if key=='T02':
                print('T02 %s, component RMS %.4f px, 2D RMS %.4f px'%(origin,combined,both))
    write(folder/'lotus_lenses.csv',
          'source,view,width,height,x,y,z,aim_x,aim_y,aim_z,vfov_deg,yaw_deg,tilt_deg,focal_px',lenses)
    write(folder/'lotus_projection.csv',
          'source,view,label,x,y,z,read_u,read_v,project_u,project_v,error_u,error_v,sigma_px',controls)
    write(folder/'lotus_rms.csv',
          'source,view,n_u,n_v,rms_u_px,rms_v_px,rms_component_px,rms_2d_px',summaries)
    if table and set(VIEWS)-{'K1A1558-alt'}!=set(active):
        raise SystemExit('Check the five runtime retake identifier names in the camera table.')
    if max(abs(a-b) for a,b in zip(fitted,VIEWS['T02']))>1e-4:
        raise SystemExit('T02 independent fit differs from the saved reconstruction.')
    if m.hypot(*sub(fits[0][3:5],fits[0][5:7]))>.001 or m.hypot(*sub(fits[2][3:5],fits[2][5:7]))>.001:
        raise SystemExit('Bridge axis root no longer matches the selected optics.')
    print('T02 fitted eye and target', ' '.join('%.6f'%x for x in fitted[2:]))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path,help='directory for CSV results')
    parser.add_argument('--views',type=Path,help='optional native_views.csv from the CPU run')
    opts=parser.parse_args()
    report(opts.folder,opts.views)
