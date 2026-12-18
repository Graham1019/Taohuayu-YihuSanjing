"""Join the 45 source pins to masters, runtime code and repeatable GL viewpoints."""
from pathlib import Path
import csv,argparse,re
from collections import defaultdict,Counter

final=Path(__file__).resolve().parents[2]
art=final/'art'
study=art/'survey'
prefixes={'w':'westlake','a':'westlake/architecture','f':'westlake/flora',
          'r':'src','s':'assets/shaders','t':'tools/studio'}
def read(path):
    with path.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def write(path,data):
    path=Path(path)
    path.parent.mkdir(exist_ok=True,parents=True)
    with path.open('w',encoding='utf-8-sig',newline='') as f:
        table=csv.DictWriter(f,fieldnames=data[0],lineterminator='\n')
        table.writeheader()
        table.writerows(data)

def unique(rows,key):
    result={x[key]:x for x in rows}
    if len(rows)!=len(result):raise ValueError(f"Repeated {key} in input")
    return result

def extras():
    # A record may occur both in a model review and in a separate survey.
    # Retain the authored slate including optional evening and focus data.
    framed=defaultdict(dict)
    dims=defaultdict(set)
    def insert(line,path,w=0,h=0):
        words=line.split()
        if len(words)<14 or words[1]!='@' or words[0].startswith('#'):return
        key=words[0]
        if not re.fullmatch('[A-Za-z0-9_.-]+',key):raise ValueError('Invalid frame '+key)
        if 'empty' not in words:raise ValueError('Missing empty-bridge instruction '+key)
        canonical=' '.join(words)
        framed[key].setdefault(canonical,path.relative_to(final).as_posix())
        if w and h:dims[key].add((int(w),int(h)))
    for file in ['views','endpoints']:
        path=art/'bridges/evidence'/(file+'.csv')
        for row in read(path):
            insert(row['input'],path,*row['size'].split('x'))
    table=art/'architecture/evidence/stations.csv'
    for row in read(table):
        insert(row['slate'],table,row['width'],row['height'])
    for folder,report in [('botany','validation-B5'),('lakeside','validation')]:
        for row in read(art/folder/report/'pairs.csv'):
            dims[row['frame']].add((int(row['width']),int(row['height'])))
    for f in sorted(art.rglob('*.txt')):
        if f.name=='CMakeLists.txt':continue
        for line in f.read_text(encoding='utf-8-sig').splitlines():insert(line,f)
    return framed,dims

def prepare():
    source=unique(read(study/'targets.csv'),'序号')
    changes=unique(read(study/'treatments.csv'),'序号')
    if len(source)!=45 or source.keys()!=changes.keys():raise ValueError("The 45 source IDs changed")
    refs=unique(read(study/'references.csv'),'编号')
    base=unique(read(study/'baseline.csv'),'frame')
    files=list(art.rglob('*.blend'))
    masters={p.stem:p.relative_to(final).as_posix() for p in files}
    if len(masters)!=len(files):raise ValueError('Repeated Blender file stem')
    add,dims=extras()
    extra={};items=[];fail=[]
    def find(k):
        if k in base or k in extra:return
        if k not in add:fail.append('missing '+k);return
        values=add[k]
        if len(values)!=1:fail.append(f'{k} conflicting views {values}');return
        text=next(iter(values))
        w,h=max(dims.get(k) or [(1920,1080)],key=lambda s:(s[0]*s[1],s))
        extra[k]=dict(frame=k,width=w,height=h,input=text,provenance=values[text])
    for key,r in source.items():
        c=changes[key]
        views=c['补拍'].split()
        for k in (r['机位'],r['基线灰模']):
            if k not in base:fail.append('missing survey '+k)
        for k in views:
            find(k)
            if k+'-clay' in add:find(k+'-clay')
        for name in c['参照'].split():
            if name not in refs:fail.append('missing reference '+name)
        code=[]
        for path in c['集成'].split():
            bucket,name=path.split('/',1)
            resolved=final/prefixes[bucket]/name
            if not resolved.is_file():fail.append('missing hook '+path)
            code.append(resolved.relative_to(final).as_posix())
        if c['主问题缺证'] not in ('0','1'):fail.append('invalid state '+key)
        items.append(dict(id=key,group=key[:2],place=r['景目'],title=r['部位'],frame=r['机位'],grey=r['基线灰模'],
            point=[float(r['图上横向百分比']),float(r['图上纵向百分比'])],observation=r['当前观察'],kind=r['问题分类'],
            references=c['参照'].split(),views=views,masters=[masters[n] for n in c['母文件'].split()],hooks=code,
            work=c['处理'],evidence=c['复核依据'],uncertain=c['保留参数和证据缺口'],open=c['主问题缺证']=='1'))
    if fail:raise ValueError('\n'.join(sorted(set(fail))))
    names=list(base)+list(extra)
    if len(set(n.casefold() for n in names))!=len(names):raise ValueError('Filename collisions')
    return items,base,extra,refs

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--export',type=Path)
    args=p.parse_args()
    pins,main,more,refs=prepare()
    if args.export:write(args.export,list(more.values()))
    print('Pins',len(pins),'unresolved evidence',sum(x['open'] for x in pins),
          'survey',len(main),'extra',len(more),'references',len(refs))
    print(Counter((r['width'],r['height']) for r in more.values()))
