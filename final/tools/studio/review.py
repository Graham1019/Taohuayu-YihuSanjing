"""Build the offline Chinese review book using only verified, locally supplied frames.
Run after extracting both sets of actual captures and recording the performance comparison.
"""
import argparse,json,re,os
from pathlib import Path
from catalogue import read,write,unique,prepare,final,study
from pair import index,audit

source_id='1943fcc65f70f376c1335895b4dded67875b9b1d'
page='本地验收.html'
intro='解压根目录的本地实机对照册'
states=('已修复并验证','缺少具体证据待核')

def short(row,k):
    return round(float(row[k]),8)
def triple(row,name):
    return [short(row,name+'_'+axis) for axis in 'xyz']

def table(rows,side):
    meta=set()
    for log in side.glob('*/survey.log'):
        first=log.open(encoding='utf-8').readline().strip()
        if not first.startswith('West Lake ') or ' | ' not in first:raise ValueError(first)
        meta.add(first[10:].split(' | ')[0])
    binary={r['binary'] for r in rows.values()}
    if len(meta)!=1 or len(binary)!=1:raise ValueError((side,meta,binary))
    return next(iter(meta)),next(iter(binary))

def pairs(left,right,where,checked):
    data=audit(left,right)
    a,b=index(left),index(right)
    base,old=table(a,left)
    commit,current=table(b,right)
    if checked and (base!=source_id or not re.fullmatch(r'[a-f0-9]{40}',commit) or commit==base):
        raise ValueError((base,commit))
    shots={}
    records=[]
    _,known,extra,_=prepare()
    if set(a)!=set(known)|set(extra):raise ValueError('Camera survey does not match this artwork')
    for v in data:
        key=v['frame'];l,r=a[key],b[key]
        if l['bridge_visitors']!='0':raise ValueError('Visitor enabled '+key)
        orig=known.get(key) or extra[key]
        if (orig['input'].split()!=l['slate'].split() or
            (str(orig['width']),str(orig['height']))!=(l['width'],l['height'])):
            raise ValueError('Capture does not match '+key)
        records.append(dict(**v,before_revision=base,after_revision=commit,
            before_binary=old,after_binary=current,slate=l['slate']))
        shots[key]=dict(w=int(l['width']),h=int(l['height']),r=int(l['weather']),hr=int(l['hour']),
           f=short(l,'fov_y'),grey=l['study']=='1',base=key in known,t=short(l,'sim_s'),
           seed=l['seed'],ms=int(l['msaa']),eye=triple(l,'eye'),dir=triple(l,'dir'),
           a=[int(l['draws']),int(l['triangles'])],b=[int(r['draws']),int(r['triangles'])])
    write(where/'复拍配对.csv',records)
    return shots,base,old,commit,current

def plans(items,refs,shots,out,checked):
    data=[]
    for row in items:
        key=row['frame']
        if key not in shots or row['grey'] not in shots:raise ValueError(key)
        for name in row['views']:
            if name not in shots:raise ValueError(name)
        row['state']=states[int(row['open'])] if checked else '阶段复拍，待交付核验'
        names=lambda k:' | '.join(row[k])
        data.append(dict(编号=row['id'],景目=row['place'],部位=row['title'],分类=row['kind'],状态=row['state'],
           首轮观察=row['observation'],处理=row['work'],核对方法=row['evidence'],保留参数和证据缺口=row['uncertain'],
           机位=key,图上横向百分比=row['point'][0],图上纵向百分比=row['point'][1],灰模=row['grey'],
           补充方向=names('views'),参考编号=names('references'),源工程内母文件=' | '.join('final/'+m for m in row['masters']),
           集成=' | '.join('final/'+m for m in row['hooks']),本地验收='../'+page+'#'+row['id']+'/'+key))
    write(out/'45项处理记录.csv',data)
    mapped={}
    for key,item in refs.items():
        url=item['来源页']
        mapped[key]=dict(link=url if url.startswith(('https://','http://')) else '',
           dim=item['原片或实存副本像素'],who=item['作者或发布者'],use=item['可见构件及用途'],rights=item['使用范围'])
    return mapped

def scores(a,b,old,current,out,checked):
    tables=[unique(read(path),'test') for path in (a,b)]
    joined=[]
    data=[]
    for name,x in tables[0].items():
        if not name.endswith(('-art','-eco')) or name.startswith(('ab-','door-','parts-')):continue
        y=tables[1][name]
        if checked and (x['sha256']!=old or y['sha256']!=current):
            raise ValueError('Route measured with another executable '+name)
        if (x['p95_target'],x['quality'])!=(y['p95_target'],y['quality']):raise ValueError('Different presets')
        s,t=map(lambda k:float(k['p95_ms']),(x,y))
        delta=round(t-s,6)
        data.append(dict(test=name,caption=x['caption'],quality=name.split('-')[-1],baseline=s,
                         p95=t,target=float(y['p95_target'])))
        entry=dict(路线=name,内容=x['caption'],档位='艺术' if name.endswith('-art') else '均衡',
                   P95预算毫秒=y['p95_target'],首轮P95毫秒=s,精修P95毫秒=t,P95增量毫秒=delta,
                   P95增量百分比=round(100*(t/s-1),2),精修达标='是' if t<=float(y['p95_target']) else '否')
        for p,r in [('首轮',x),('精修',y)]:
            for q in ('samples','discarded','p50_ms','p99_ms','worst_ms','over_50','over_100','avg_fps','thread_cpu_ms_mean',
                'gpu_ms_mean','rss_mib_max','draws_mean','main_instances_mean','mirror_instances_mean','triangles_mean',
                'boot_ms','sha256','revision'):entry[p+'_'+q]=r[q]
        joined.append(entry)
    if len(data)!=28:raise ValueError('Expected 28 matching routes')
    write(out/'同机28路线.csv',joined)
    return data

def assemble(root,draft=False):
    items,_,_,refs=prepare()
    out=root/'记录'
    out.mkdir(exist_ok=True)
    shots,base,old,revision,new=pairs(root/'实机/首轮',root/'实机/精修',out,not draft)
    mapped=plans(items,refs,shots,out,not draft)
    runs=scores(root/'实测/首轮/routes.csv',root/'实测/精修/routes.csv',old,new,out,not draft)
    info=json.loads((root/'记录/目录.json').read_text(encoding='utf-8'))
    if not draft:
        for _,path in info['files']+[['movie',info['movie']]]:
            if not (root/path).is_file():raise FileNotFoundError(path)
        for r in items:
            for path in r['masters']+r['hooks']:
                if not (root/'源工程/final'/path).is_file():raise FileNotFoundError(path)
    atlas=dict(**info,shots=shots,baseline=base,revision=revision,items=items,refs=mapped,runs=runs,
          method='Apple M5 Pro，OpenGL 4.1，实际帧缓冲 1920 × 1080，关闭垂直同步。每行从上到下及从左到右均为首轮、精修，单位毫秒，越短越好。细线为该档预算，艺术档 33.33 毫秒，均衡档 16.67 毫秒。慢帧、显存口径和冷启动请见实测记录。')
    raw=json.dumps(atlas,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    html=Path(__file__).with_name('lake.html').read_text(encoding='utf-8').replace('__ATLAS__',raw)
    if draft:html=html.replace('实机对照册','内部预览').replace(' 项已修复并验证',' 项有复拍')
    (root/page).write_text(html,encoding='utf-8')
    print('Built',page,base[:12],revision[:12],len(shots),'pairs',len(runs),'measurements')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('delivery',type=Path)
    p.add_argument('--draft',action='store_true',help='Test layout on a development build. Unverified and not for release.')
    a=p.parse_args()
    assemble(a.delivery,a.draft)
