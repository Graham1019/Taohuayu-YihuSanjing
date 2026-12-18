"""Offline review, no JavaScript, external tiles or permission-gated resources."""
from measure import *
from html import escape as h
def read(name):
    with (OUT/(name+'.csv')).open(encoding='utf-8-sig') as file:
        return list(csv.DictReader(file))
def index(name):return {r['id']:r for r in read(name)}
def xy(row):return np.array([float(row[k]) for k in ('x_m','z_m')])
views=index('Viewpoint');anchors=index('GeoAnchor')
metrics=json.loads((OUT/'metrics.json').read_text())
with gzip.open(OUT/'SiteRegion.geojson.gz','rt') as file:
    regions={i['id']:sh.transform(shape(i['geometry']),project) for i in json.load(file)['features']}
def chart(eye,keys):
    pts=np.stack([xy(eye)]+[xy(anchors[k]) for k in keys])
    lo=pts.min(axis=0);hi=pts.max(axis=0)
    center=(lo+hi)*.5
    scale=max(55.,*(hi-lo)/[.61,.36])
    def coord(p):return (p-center)*800/scale+[400,240]
    def pair(p):
        x,y=coord(p)
        return f'{x:.1f},{y:.1f}'
    bound=box(*(center-scale*np.array([.51,.31])),*(center+scale*np.array([.51,.31])))
    def svg(g):
        if g.is_empty:return ''
        if g.geom_type=='Polygon':return ''.join(svg(r)+'Z' for r in [g.exterior,*g.interiors])
        if g.geom_type in ('LineString','LinearRing'):return 'M'+' '.join(map(pair,g.coords))
        return ''.join(svg(r) for r in getattr(g,'geoms',[]))
    out=['<svg viewBox="0 0 800 480" role="img" aria-label="主机位与地标俯视关系"><rect width="800" height="480" fill="#e9e4cd"/>']
    for k,color,stroke,w in [('ridge100','none','#a7b696',1),('ridge200','none','#91a47f',1.3),('ridge275','none','#819572',1.6),
             ('shore','#a8d7cf','#68a79c',1),('yingxun_candidate','#d7caa3','#947a53',1.7),('paths','none','#cfb88f',.9),('su','none','#99774a',3),
             ('bai','none','#99774a',3),('cruise','none','#b14a32',3)]:
        g=regions[k].intersection(bound).simplify(.00065*scale)
        out.append(f'<path d="{svg(g)}" fill="{color}" fill-rule="evenodd" stroke="{stroke}" stroke-width="{w}"/>')
    az=float(eye['azimuth_deg']);fov=float(eye['FOV_horizontal_16x9_deg'])
    angles=np.radians(np.linspace(az-fov*.5,az+fov*.5,43))
    wedge=[pts[0],*(pts[0]+scale*.95*np.stack((np.sin(angles),-np.cos(angles)),axis=1))]
    out.append('<polygon points="'+' '.join(map(pair,wedge))+'" fill="#f9edb0" fill-opacity=".4" stroke="#946631" stroke-dasharray="6 4"/>')
    for p in pts[1:]:
        out.append(f'<path d="M{pair(pts[0])} {pair(p)}" stroke="#9b442f" stroke-width="1.5"/>')
    for j,p in enumerate(pts):
        x,y=coord(p)
        col='#b43826' if j else '#125556'
        label=str(j) if j else '眼'
        out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="15" fill="{col}" stroke="#fbf7e7" stroke-width="2"/>'
                   f'<text x="{x:.1f}" y="{y+6:.1f}" text-anchor="middle" fill="white" font-size="18">{label}</text>')
    metre=max(t for t in [1,2,5,10,20,50,100,200,500,1000] if t<=scale*.175)
    out.append(f'<path d="M24 427v10h{800*metre/scale}v-10" stroke="#183d3a" fill="none" stroke-width="3"/>'
               f'<text x="24" y="462" fill="#183d3a" font-size="19">{metre} m</text>'
               '<text x="760" y="36" fill="#183d3a" font-size="23">N</text><path d="M768 40l-9 34 9-5 9 5Z" fill="#183d3a"/></svg>')
    return ''.join(out)
def tab(rows,cols):
    return '<div class="scroll"><table><thead><tr>'+''.join('<th>'+h(title)+'</th>' for _,title in cols)+'</tr></thead><tbody>'+''.join(
        '<tr>'+''.join('<td>'+h(str(row[k]) or '—')+'</td>' for k,_ in cols)+'</tr>' for row in rows)+'</tbody></table></div>'
keys=[['yadi','sudi'],['yingxun','lotus_bridge'],['reading_room','pinghu_stele','yuebo_model'],['duan','duan_marker'],
      ['willow_bridge'],['fishpond'],['leifeng','xiying'],['north','south'],['temple_gate','bell'],['west','east','third']]
def section(i):
    eye=views[SITES[i]]
    targets=keys[i]
    links=[]
    for j,k in enumerate(targets,1):
        p=xy(anchors[k])-xy(eye)
        links.append(f'<li>{h(anchors[k]["name"])}　{np.linalg.norm(p):,.1f} m　{bearing(p):.1f}°</li>')
    return (f'<details><summary>{i+1:02d}　{LABELS[i]}</summary><div class="scene">'+chart(eye,targets)+
      '<div><h3>'+h(eye['name'])+'</h3><p>深绿色为相机，浅黄扇形覆盖水平视场。红点按下列顺序编号。</p><ol>'+
      ''.join(links)+'</ol><p>相机离湖面 '+eye['eye_y']+' m，朝向 '+eye['azimuth_deg']+'°</p><p>参考　'+h(eye['refs'])+'</p></div></div>'+
      tab([v for v in views.values() if v['scene']==LABELS[i]],[
      ('id','机位'),('name','内容'),('x_m','东向 m'),('z_m','南向 m'),('eye_y','机位高 m'),('pitch_deg','仰角 °'),('FOV_vertical_deg','垂直视场 °'),('refs','参考')])+'</details>')
files={'README.md':'测量说明','sources.md':'来源与限制','NOTICE.md':'数据许可','GeoAnchor.csv':'锚点','SiteRegion.csv':'区域与线',
       'SiteRegion.geojson.gz':'原始与模型岸线','Viewpoint.csv':'全部机位','PhotoReference.csv':'照片索引','PhotoFit.csv':'构图校准',
       'Navigation.csv':'导航节点','Bridges.csv':'堤桥','Traversal.csv':'双向步行','Piers.csv':'栈桥地面高差','Cruise.csv.gz':'航线逐点',
       'Pairs.csv':'距离与方位','Horizon.csv':'双峰角度','Sightlines.csv':'地表通视','Peripheral.csv':'省略池塘','City.csv':'城市体量','metrics.json':'全部测量'}
header="""<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>湖山地理档案 · 桃花源 · 壶中西湖</title><style>
body{margin:0;background:#f8f4e7;color:#184442;font:16px/1.7 system-ui,"PingFang SC","Microsoft YaHei",sans-serif}main{max-width:1140px;margin:auto;padding:3.2em 4vw}h1,h2,h3,summary{font-family:Georgia,"Songti SC",SimSun,serif}h1{font-size:clamp(33px,4vw,54px);line-height:1.3;margin:.4em 0}h2{margin-top:2.1em}h3{margin-top:0}p{max-width:54em}a{color:#933b2c;text-underline-offset:4px}small{color:#855739;letter-spacing:.12em}img,svg{display:block;width:100%;height:auto}img{outline:1px solid #cccfbd;margin:1.6em 0}.scene{display:grid;grid-template-columns:57% 1fr;gap:2em;align-items:center;padding-bottom:1em}summary{cursor:pointer;padding:.65em .55em;font-weight:bold;font-size:1.18em}details{border-top:1px solid #c4c8b3}summary:hover,summary:focus{background:#ebead7}details[open] summary{color:#993d2a}.scroll{overflow-x:auto;margin:1.3em 0}table{width:100%;border-collapse:collapse;white-space:nowrap;text-align:left;font-variant-numeric:tabular-nums}td,th{padding:.52em .78em;border-bottom:1px solid #d6d9c4}th{color:#fff9e9;background:#235550}nav a{display:inline-block;margin-right:1.4em;padding:.35em 0}footer{font-size:.9em;margin-top:2.7em;border-top:1px solid #c6cab2;padding-top:1em} @media(max-width:740px){.scene{display:block}.scene h3{margin-top:1em}body{font-size:15px}}@media print{details,.scene,table,img{break-inside:avoid}summary{list-style:none}}</style>
<main><small>桃花源　/　壶中西湖　　WL1　　 2026.12.18</small><h1>湖山地理档案</h1>
<p>从白堤上看断桥，从小瀛洲看三座石塔，从湖心辨认南北高峰。两张核对图均由游戏实际读取的地形生成。点击图片可查看原图。</p>
<nav><a href="#scenes">十景机位</a><a href="#cross">堤桥与行舟</a><a href="#photo">实拍校准</a><a href="#data">资料下载</a></nav>
<a href="WestLake.png"><img src="WestLake.png" width="3280" height="2320" alt="西湖十景北向核对图、双峰方位与行舟轨迹"></a>
<h2 id="scenes">十景机位</h2><p>展开各景，查看主机位的地标距离和方向。方位角自正北顺时针量取，视场按 16∶9 计算。示意图显示选定目标和覆盖方向，遮挡须在三维画面中确认。</p>"""
cross="""<h2 id="cross">两堤、九桥与一段航路</h2>
<p>各桥按所属堤线从南到北排列。地形开口特意略宽，留出石拱的厚度。桥面、湖床均以湖面为零，单位为米。</p>"""
photo="""<h2 id="photo">实拍与模型的画面位置</h2>
<a href="Sightlines.png"><img src="Sightlines.png" width="2850" height="1890" alt="双峰的仰角和西泠桥机位的塔桥投影"></a>
<p>对照图按原照片宽度还原视场。表中列的是像素偏差，横向向右为正，纵向向下为正。1526 和 O10 参与机位拟合。T08 两峰比照片分得更开，实际方位与峰高保持固定。未读出或画外的坐标留空。</p>"""
def write_page():
    parts=[header,*(section(i) for i in range(10))]
    extra=[v for v in views.values() if v['scene']=='全湖']
    if extra:
        parts.extend(['<details><summary>全湖俯瞰机位</summary>',tab(extra,[
            ('id','机位'),('name','内容'),('x_m','东向 m'),('z_m','南向 m'),('eye_y','机位高 m'),('pitch_deg','仰角 °'),
            ('FOV_vertical_deg','垂直视场 °'),('refs','参考')]),'</details>'])
    parts.append(f'<p>共 {len(views)} 个机位。曲院采用东、西两座短拱与九曲桥的步道轴。双檐阁的定位依据航拍及正反向实拍，名称仍为候选。来源说明保留了另一座无名楼为何被排除的证据。</p>')
    parts.append(cross)
    parts.append(tab(read('Bridges'),[('name','桥名'),('station_m','中轴里程'),('published_clear_m','文献净跨'),('terrain_gap_m','地形开口'),('top_y','桥面'),('bed_y','湖床')]))
    cr=metrics['cruise'];count=sum(x['count'] for x in metrics['walks'])
    parts.append(f'<p>苏堤、白堤、西泠桥沿中轴双向共测 {count:,} 点。行舟全长 {cr["length"]:.2f} m，按船体九点包络每 5 cm 采样一次，最浅处模型水深 {cr["shallowest_m"]:.3f} m。水深为视觉设计值。</p>')
    parts.append(tab(cr['docks'],[('name','两端栈桥'),('pier_land_y','岸端板面标高 m'),('land_gap_min_m','岸端最小高差 m'),
        ('min_top_gap_m','全板最小高差 m'),('pier_count','板面采样点'),('land_walk_m','登陆实走 m')]))
    parts.append('<p>高差为可行走桥面减去同位置地形，正值表示板面高于地形。登陆实走段延伸至岸上。</p>')
    parts.append(photo)
    parts.append(tab(read('PhotoFit'),[('photo','照片'),('object','目标'),('width_px','图宽'),('read_u','目读横坐标'),('model_u','模型横坐标'),('dx_px','横向偏差'),('dy_px','纵向偏差')]))
    parts.append('<h2 id="data">测量、来源与文件</h2><nav>'+''.join(f'<a href="{file}">{title}</a>' for file,title in files.items())+'</nav>')
    parts.append('<footer>© OpenStreetMap contributors · ODbL 1.0　/　Copernicus WorldDEM-30 · 详见 NOTICE.md<br>离线美术核对图。岸线取自选定地图要素，附属水域有三处省略。不能用于测绘和现实导航。</footer></main></html>')
    (OUT/'index.html').write_text(''.join(parts),encoding='utf-8')
if __name__=='__main__':write_page()
