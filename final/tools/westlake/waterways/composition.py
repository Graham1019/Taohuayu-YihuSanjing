"""Additional reproducible framing and passenger-trip checks."""
from validate import *

def corridors():
    views = {v[0]:v[1:].astype(float) for v in np.loadtxt('liveviews.tsv',dtype=str)}
    stations = [
        (0,'tea',()),
        (1,'leifeng',('leifeng','shuangtou','xiying')),
        (1,'santan',('west','east','leifeng')),
        (2,'shuangfeng',('south','north')),
        (4,'santan-walk',('third','west','east')),
        (4,'boat',('west','third','east')),
        (5,'santan',('west','east','leifeng')),
    ]
    rows=[]
    for index,station,marks in stations:
        route=routes[index]
        p,t,_=orbit(route)
        side=np.column_stack([-t[:,1],t[:,0]])
        q=np.concatenate([p+t*i+side*j for i in (-3.8,3.8) for j in (-1.3,1.3)])
        u=project(views[station],q)[:,0]
        refs=[(k,round(float(project(views[station],pos(k)[None,:])[0,0]),4)) for k in marks]
        # The distant sixth boat intentionally passes behind the east tower.
        if station!='boat' and index!=5:
            assert all(m<u.min() or m>u.max() for _,m in refs)
        rows.append(dict(route=route['id'],view=station,screen_u_min=round(u.min(),4),
                         screen_u_max=round(u.max(),4),landmark_screen_u=' '.join(f'{k}={m}' for k,m in refs)))
    save('Composition.csv',rows)

def passengers():
    raw=np.loadtxt('encounters.tsv',ndmin=2)
    rows=[]
    for i,r in enumerate(routes):
        data=raw[raw[:,1]==i]
        if not len(data):continue
        for span in np.split(data,np.where(np.diff(data[:,0])>.11)[0]+1):
            if span.size:
                rows.append(dict(route=r['id'],start_s=round(span[0,0],1),end_s=round(span[-1,0],1),
                  start_station_m=round(span[0,2],1),end_station_m=round(span[-1,2],1),
                  closest_m=round(span[:,3].min(),1),u_min=round(span[:,4].min(),4),
                  u_max=round(span[:,4].max(),4)))
    save('Encounters.csv',rows)
    print('Nominal passenger frustum intervals',rows)

if __name__=='__main__':
    os.chdir(BASE)
    corridors()
    passengers()
