"""Local timber-frame registration and photographic controls, in metres.

Control points are manual readings from the archive. No imagery is copied.
All reported pixel residuals use the declared photo raster, top left origin.
"""
from pathlib import Path
import csv
import json
from math import atan2, cos, sin, hypot

BOOK = Path(__file__).resolve().parents[1] / "survey" / "cameras.json"
CENTRE = (-1697.8, 893.4)
FRAME_ANGLE = atan2(.14695, .98915)
TERRACE_ANGLE = atan2(.058, .998)
STAGE, TERRACE = 2.005, 1.218
SILL, CAP = 6.740, 12.453
# X and Y here are local east and north. Absolute h is above water.
# The narrow, separately mortised fin is measured at its *tip*, not its root.
# These controls are a visual calibration, not a surveyed site plan.
UPPER = dict(width=3.98, depth=4.285, eave=8.716, sweep=.615,
             summit=11.032, top=(.095,.103), rise=.738, dx=.154, dy=.228)
LOWER = dict(width=4.63, depth=5.242, eave=5.536, sweep=.682,
             summit=6.570, top=(2.489,2.596), rise=.738, dx=.176, dy=.304)
CAMERAS = json.loads(BOOK.read_text())["views"]


def world(x, y, h, angle=FRAME_ANGLE):
    c, s = cos(angle), sin(angle)
    return CENTRE[0] + c*x+s*y, CENTRE[1] - s*x+c*y, h


def local(p, angle=FRAME_ANGLE, height=STAGE):
    x, y = p[0]-CENTRE[0], p[1]-CENTRE[1]
    c, s = cos(angle), sin(angle)
    return c*x-s*y, s*x+c*y, p[2]-height


def project(name, p, wh=None):
    cam = CAMERAS[name]
    m = cam["matrix_world"]
    x, y, z = (sum((p[j]-m[j][3])*m[j][i] for j in range(3)) for i in range(3))
    assert z < 0
    w,h = wh or (cam["width"],cam["height"])
    return (w/2 - cam["fx_px"]*x/z*w/cam["width"],
            h/2 + cam["fy_px"]*y/z*h/cam["height"])


def tip(roof):
    return roof["width"]+roof["dx"],roof["depth"]+roof["dy"],roof["eave"]+roof["sweep"]+roof["rise"]


def controls():
    for key, shape, pin, upper, lower in (
        ("K1A1575", (4640,6960), (3152,2245), [(1834,2846),(2380,2752)], [(1535,3605),(2196,3511)]),
        ("K1A1566", (1800,1350), (578,721), [(424,797),(492,785)], [(386,892),(469,887)]),
        ("O02", (740,430), (624,32), [(543,69),(703,69)], [(524,129),(714,129)])):
        yield key, shape, "finial", "A", (0,0,CAP), pin
        for level, roof, pixels in (("upper",UPPER,upper),("lower",LOWER,lower)):
            w,d,h = tip(roof)
            for side, observed in zip((-1,1), pixels):
                label = level + (".SW" if side<0 else ".SE")
                yield key, shape, label, "B" if key=="K1A1575" else "C", (side*w,-d,h), observed
    for name,p,uv in (
        ("sill.SW",(-2.488,-2.596,SILL),(576,128)),("sill.SE",(2.488,-2.596,SILL),(669,128)),
        ("ground.SW",(-2.994,-3.307,STAGE),(563,206)),("ground.SE",(2.994,-3.307,STAGE),(675,206)),
        ("lower.south",(0,-LOWER["depth"],LOWER["eave"]),(620,147)),
        ("upper.south",(0,-UPPER["depth"],UPPER["eave"]),(620,89))):
        yield "O02", (740,430), name, "B", p, uv
    yield "K1A1575",(4640,6960),"plaque","B",(3.350,0,5.029),(3405,4055)


def audit(output):
    with Path(output).open("w",encoding="utf-8-sig",newline="") as f:
        w=csv.writer(f,lineterminator="\n")
        w.writerow("camera,width,height,landmark,read_confidence,local_x_m,local_y_m,height_m,read_u,read_v,project_u,project_v,error_px,diagonal_pct".split(","))
        for key,size,name,grade,p,uv in controls():
            pt=world(*p)
            assert max(abs(a-b) for a,b in zip(local(pt,height=0),p))<1e-9
            u,v=project(key,pt,size)
            err=hypot(u-uv[0],v-uv[1])
            w.writerow([key,*size,name,grade,*[round(k,4) for k in p],*uv,round(u,2),round(v,2),round(err,2),round(100*err/hypot(*size),4)])


def slate():
    """Free placement lighting and silhouette checks in the native engine."""
    def native(p,angle):
        x,y,h=world(*p,angle)
        return f"{x:.7f} {h:.7f} {-y:.7f}"
    for name,eye,aim,fov in [
        ("QY-LowSouth",(.21,-8.24,.53),(-.42,-2,1.02),39),
        ("QY-Under",(-.95,-3.96,.40),(-2.51,-1.21,1.07),53),
        ("QY-Oblique",(10.6,-10.7,1.4),(1.72,-.18,4.04),54),
        ("QY-Eave",(4.71,-.12,3.29),(2.72,-2.85,5.98),64),
        ("QY-Joinery",(1.82,.16,3.54),(.11,-3.31,3.74),62),
        ("QY-Rail",(-1.43,-1.31,3.35),(.21,-3.27,2.62),49),
        ("QY-Back",(-8.65,3.84,3.96),(-1.67,.33,5.34),68),
        ("QY-Clerestory",(-.47,.04,7.65),(2.55,-.39,7.54),45),
        ("QY-UpperSE",(8.54,-7.68,6.02),(2.36,-1.62,7.39),37),
        ("QY-Roof",(7.58,-9.84,14.52),(.28,-.49,8.51),48),
        ("QY-Blade",(5.32,-7.15,10.89),(3.61,-3.76,9.62),33),
        ("QY-Pier",(13.,-9.88,2.7),(10.88,-1.65,2.69),46),
        ("QY-TeaDoor",(12.159,-1.88,2.77),(12.159,3.97,3.12),54)]:
        axis = TERRACE_ANGLE if name in ("QY-Pier","QY-TeaDoor") else FRAME_ANGLE
        for study in (0,1):
            key = name + ("-clay" if study else "")
            yield f"{key} @ 1 0 0 {study} 5 {native(eye,axis)} {native(aim,axis)} {fov} empty"


def lighting():
    """Supplementary walk-height and low shore stations. Weather 1 is rain."""
    rows=[q.split() for q in slate() if '-clay' not in q and q.split()[0] in {
        'QY-LowSouth','QY-Under','QY-Oblique','QY-Eave','QY-Joinery',
        'QY-Rail','QY-Back','QY-Clerestory','QY-UpperSE','QY-Pier','QY-TeaDoor'}]
    def xyz(p,angle):
        x,y,h=world(*p,angle)
        return [f"{x:.7f}",f"{h:.7f}",f"{-y:.7f}"]
    for name,eye,target,fov,frame in [
        ('QY-Reflection',(7.45,-31.92,1.35),(2,-.9,.35),49.5,FRAME_ANGLE),
        ('QY-Seat',(8.975,-2.416,2.78),(1.2,-2.24,3.14),59,TERRACE_ANGLE),
        ('QY-Portal',(6.004,-1.02,2.761),(5.921,3.76,2.852),49,TERRACE_ANGLE),
        ('QY-Capital',(4.833,-3.311,4.499),(2.99,-3.18,5.415),47,FRAME_ANGLE),
        ('QY-Foot',(-2.86,-4.383,.387),(-2.81,-3.172,.446),51,FRAME_ANGLE),
        ('QY-Alcove',(-1.646,2.194,3.379),(-2.103,1.48,3.579),56,FRAME_ANGLE)]:
        rows.append([name,'@','1','0','0','0','5',*xyz(eye,frame),*xyz(target,frame),str(fov),'empty'])
    for record in rows:
        for name,weather,hour in (('day',0,0),('wet',1,0),('dusk',0,1),('night',0,2)):
            if record[0] in ('QY-Foot','QY-Alcove','QY-Capital') and name in ('dusk','wet'):continue
            a=record[:]
            a[0]+='-'+name
            a[3]=str(weather)
            a[4]=str(hour)
            yield ' '.join(a)


def weather():
    """All native weather / hour combinations for five architectural stations."""
    targets=('QY-Reflection','QY-Joinery','QY-UpperSE','QY-Under','QY-TeaDoor')
    shots={line.split()[0]:line.split() for line in lighting()}
    for key in targets:
        for weather_id, weather_name in enumerate(('clear','rain','fog','snow')):
            for hour, label in enumerate(('day','dusk','night')):
                row=shots[key+'-day'][:]
                row[0]=f'{key}-{weather_name}-{label}'
                row[3]=str(weather_id)
                row[4]=str(hour)
                yield ' '.join(row)


if __name__=="__main__":
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--slates', type=Path, help="Optional destination for native camera files")
    args=parser.parse_args()
    audit(args.output)
    if args.slates:
        args.slates.mkdir(parents=True,exist_ok=True)
        for name,func in (('oblique',slate),('lighting',lighting),('weather',weather)):
            (args.slates/(name+'.txt')).write_text('\n'.join(func())+'\n',encoding='utf-8')
