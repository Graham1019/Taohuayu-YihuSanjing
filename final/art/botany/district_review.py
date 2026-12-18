"""Read-only audit of botanical registrations and paired real GL frames.

The input directories are the outputs of bank_probe.py and retake.py at the
same cameras. Use a fresh output path. See Review.md for the full invocation.
"""
from argparse import ArgumentParser
from collections import defaultdict, Counter
from hashlib import sha256
from pathlib import Path
from shutil import copyfile
import json
import struct
import subprocess
import sys
from statistics import median, pstdev

sys.dont_write_bytecode=True
from checks import read, report, movement
from manifest import verify

HERE=Path(__file__).resolve().parent
FINAL=HERE.parents[1]
BASED='K1A1558 K1A1566 K1A1575 T02 O02 T04 T05 T06 T08 O01 O09 P1595 N1603 shuangfeng-walk liulang-walk sudi-walk huagang-fish side-dongpu peak-trail N1601 N1604 P1604'.split()
PROJECTIONS='T04 T06 T08 T05 O01 O09 N1603 P1595 K1A1558 K1A1566 K1A1575 O02 T02 SD-base LL-base NP-axis-day NP-west-axis-day NP-bark DQ-berries DQ-sleet YH-cradle YH-ripened YH-water YH-field YH-L0 YH-L1 YH-L2 YH-L3 YH-L4 peak-trail JT-return-day JY-below N1601 N1604 P1604 KH-turn1 KH-turn4 KH-alt1 KH-alt4'
FROZEN='seed spring summer autumn winter weather hour study sim_s width height msaa quality eye_x eye_y eye_z dir_x dir_y dir_z fov_y near far focus_m aperture bridge_visitors extinction_scale'
SPANS='yingbo suolan wangshan yadi dongpu kuahong'.split()

def slate(dest):
    files=sorted(HERE.glob('stations*.txt'))+[HERE/'wind.txt',HERE/'ridge.txt',HERE/'bough.txt']
    bulk=[line for path in files for line in path.read_text().splitlines() if line and not line.startswith('#')]
    for line in (HERE.parent/'lakeside/passes.txt').read_text().splitlines():
        if line.partition(' ')[0] in {f'passes-{s}{t}' for s in ('north','south','horizon') for t in ('','-clear')}:
            bulk.append(line)
    if len(set(z.split()[0] for z in bulk))!=len(bulk):raise ValueError('Duplicate station')
    with dest.open('x',encoding='utf-8') as f:f.writelines(s+'\n' for s in bulk)
    print('Main keys:', ' '.join(id for s in BASED for id in (s,s+'-clay')))
    print('Probe keys:', PROJECTIONS)

def studio(src,dst):
    # Match the actual Studio.cpp local-frame key, retaining WLM provenance
    # even where the runtime grows additional twigs on an editable trunk.
    verify()
    records={}
    for meta in sorted((FINAL/'art/audit/botany').glob('*.json')):
        row=json.loads(meta.read_text())
        file=FINAL/'assets/studio'/(row['id']+'.wlm')
        if any(row[k] for k in ['uv_flat','uv_repaired','coincident_triangles','opposed_normals','degenerate_rejected']):
            raise ValueError(row['id'])
        with file.open('rb') as f:magic,s,n,m,crc=struct.unpack('<4s4I',f.read(20))
        if magic!=b'WLM1' or n!=row['vertex_count'] or m!=3*row['triangles'] or s!=40:
            raise ValueError('Malformed WLM: '+str(file))
        key=14695981039346656037
        for val in [0,crc,0,0,0,10000,0]:
            key=((key^val)*1099511628211)&((1<<64)-1)
        # Two reduced profiles retain the same final silhouette at L3/L4.
        slot=(str(key),row['id'].rsplit('-',1)[1])
        if slot in records:raise ValueError('Key collision')
        records[slot]=row
    groups={(r['group'],r['lod']):r for r in read(src/'groups.csv')}
    names={}
    totals=defaultdict(dict)
    actual=Counter()
    for status in read(src/'sources.csv'):
        k=status['key'],status['lod']
        if k not in records:continue
        record=records[k]
        parent=record['source']
        key,lod=record['id'].split('/')[1].rsplit('-',1)
        group=status['group']
        if names.setdefault(group,key)!=key or lod!=status['lod']:raise ValueError((group,key,lod))
        g=groups[group,lod]
        m=int(g['tris'])
        if (int(g['degenerate']) or int(g['wrong_organ']) or int(g['n'])<=0 or
            int(g['verts'])<record['vertex_count'] or m<record['triangles']):
            raise ValueError('Runtime geometry: '+key)
        if parent!='Allee.blend' and m!=record['triangles']:raise ValueError(key)
        actual[k]+=1
        totals[parent,key,int(group),int(g['n'])][int(lod)]=(record['triangles'],m,float(g['far']))
    if actual.keys()!=records.keys():raise ValueError('WLM missing from scene')
    rows=[]
    for (parent,key,group,n),levels in sorted(totals.items()):
        if set(levels)!=set(range(5)):raise ValueError('Incomplete LOD '+key)
        rows.append((parent,key,group,n,*[levels[i][j] for j in (0,1,2) for i in range(5)]))
    report(dst/'registrations.csv','source profile group instances '+' '.join(f'{k}_{i}' for k in ('wlm_tris','instance_tris','far_m') for i in range(5)),rows)
    print(f'{len(actual)} runtime LOD slots, {sum(actual.values())} uses, {len(rows)} prototypes, {sum(r[3] for r in rows)} placements')
    return names

def poses(before,after,dst):
    def inspect(folder):
        d={}
        for r in read(folder/'stations.csv'):
            frame=r['frame']
            if frame in d:raise ValueError(frame)
            if sha256((folder/(frame+'.png')).read_bytes()).hexdigest()!=r['sha256']:raise ValueError('Image mismatch '+frame)
            d[frame]=r
        return d
    old=inspect(before)
    fresh=inspect(after)
    if old.keys()!=fresh.keys():raise ValueError('Mismatched camera sets')
    result=[]
    keys=FROZEN.split()
    for key,a in fresh.items():
        b=old[key]
        for f in keys+['slate']:
            if a[f]!=b[f]:raise ValueError(f'Camera or preset mismatch: {key}/{f}')
        if a['bridge_visitors']!='0':raise ValueError('Visitors enabled')
        changes=[(r['triangles'],r['draws'],r['instances'],r['sha256']) for r in (b,a)]
        result.append([key,*[a[f] for f in keys],*changes[0],*changes[1]])
    report(dst/'pairs.csv','frame '+FROZEN+' b0_tris b0_draws b0_instances b0_png_sha256 b5_tris b5_draws b5_instances b5_png_sha256',result)
    versions=[]
    for tag,listing in [('B0',old),('B5',fresh)]:
        version,=set(r['binary'] for r in listing.values())
        versions.append((tag,version,len(listing)))
    report(dst/'build.csv','stage binary_sha256 frames',versions)
    print(len(result),'aligned GL pairs')

def wind(src,dst,names):
    report(dst/'motion.csv','kind season roots samples visible moving toggles peak_m below_origin_m min_margin_m',movement(src,names))
    organ=defaultdict(list)
    for r in read(src/'sway.csv'):
        if r['group'] not in names:continue
        organ[names[r['group']],int(r['season'])].append(r)
    result=[]
    for (key,season),rows in sorted(organ.items()):
        active=[r for r in rows if int(r['shown'])]
        moving=sum(int(r['moving']) for r in rows)
        toggles=sum(int(r['toggled']) for r in rows)
        anchor=max((float(r['gust_anchor_m']) for r in rows if int(r['kind']) in (1,15,32)),default=0.)
        low=min((float(r['margin_m']) for r in active),default=0.)
        if low<0 or toggles or anchor>.0001:raise ValueError((key,season,anchor))
        result.append((key,season,sum(int(r['total']) for r in rows),sum(int(r['shown']) for r in rows),
                       moving,toggles,max(float(r['peak_m']) for r in rows),
                       max(float(r['gust_m']) for r in rows),anchor,low))
    report(dst/'gust.csv','profile season samples visible moving toggles peak_m gust_m trunk_or_stone_m min_margin_m',result)
    print(len(set(key[0] for key in organ)),'profiles sampled,',sum(x[2] for x in result),'vertex visits')

def ground(src,dst,names):
    walk=list(read(src/'walk.csv'))
    for r in walk:
        blocked=r['route'].startswith('SF-rail')
        if int(r['accepted'])!=int(not blocked) or (blocked and float(r['distance_m'])<1.5):raise ValueError(r)
    for table in ('walk','roots','ridge'):copyfile(src/(table+'.csv'),dst/(table+'.csv'))
    for r in read(src/'roots.csv'):
        if int(r['clear_at_root']) or float(r['ground'])<=0 or float(r['road'])<.5:raise ValueError(r)
    solid=set()
    for r in read(src/'support.csv'):
        if (not float(r['min_gap_m'])<0<float(r['max_gap_m']) or not int(r['tangents'])
            or int(r['casts'])!=1 or int(r['shelter'])!=1):raise ValueError(r)
        solid.add(r['group'])
    areas=defaultdict(list)
    for r in read(src/'contact.csv'):
        g=r['group']
        if g not in names:continue
        span=int(r['span'])
        if span>=0:key=(SPANS[span],'stones' if g in solid else 'grass')
        elif span==-6:key=('YH-04',names[g])
        elif span==-5:key=('JY-02',names[g])
        elif span in (-2,-3,-4):key=({-2:'SD-01',-3:'LL-01',-4:'YH-02'}[span],'herbs')
        elif float(r['x'])< -2500:key=('SF-03',names[g])
        elif names[g]=='elder':key=('NP-01','gate')
        elif float(r['x'])>0:key=('LL-01','tree')
        elif float(r['paint'])>2:key=('YH-02','tree')
        elif float(r['x'])< -995 and -278<float(r['z'])<10:key=('SD-01','tree')
        else:continue
        areas[key].append(r)
    output=[]
    for key,rows in sorted(areas.items()):
        count=len(set((r['group'],r['index']) for r in rows))
        if len(rows)!=count*5:raise ValueError(('Missing cut',key))
        def minimum(k):
            v=min(float(r[k]) for r in rows)
            return v if v<999 else ''
        channel=minimum('min_channel_m')
        edge=minimum('min_verge_m')
        above=max(float(r['min_ground_m']) for r in rows)
        below=min(float(r['max_ground_m']) for r in rows)
        if above>=0 or below<=0:raise ValueError(('Incomplete contact',key,above,below))
        if (key[0] in SPANS or key[0]=='JY-02' or key==('YH-04','prostrate')) and min(channel,edge)<=0:raise ValueError(('Axis encroachment',key))
        output.append((*key,count,len(rows),channel,edge,above,below))
    report(dst/'ground.csv','site profile roots cuts min_channel_or_lip_m min_edge_m highest_low_m lowest_high_m',output)

def projection(prior,current,dst,names):
    bed=[]
    for pose in ('N1603','P1595','K1A1558','K1A1566','K1A1575','T02','O02'):
        for state,probe in [('B0',prior),('B5',current)]:
            col=list(read(probe/(pose+'-columns.csv')))
            live=[r for r in col if int(r['pond_pixels'])]
            tops=sorted(int(r['top_pond']) for r in live)
            bed.append((pose,state,len(col),len(live),median(tops),tops[len(tops)*9//10]-tops[len(tops)//10],
                        median(int(r['pond_pixels']) for r in live),*[sum(int(r[k]) for r in live) for k in ('pond_pixels','stalk_pixels','spent_blade_pixels','green_blade_pixels')]))
    report(dst/'pond.csv','pose state width active_columns y50 y90_minus_y10 hits50 pond stem spent fresh',bed)
    ladder=[]
    for i in range(5):
        pose=f'YH-L{i}'
        data=[r for r in read(current/(pose+'-visible.csv')) if names.get(r['group'])=='gnarl']
        stem=[r for r in data if abs(float(r['x'])+1413.83)<.01 and abs(float(r['z'])+676.157)<.01]
        if any(int(r['lod'])!=i for r in stem):raise ValueError('LOD mismatch')
        ladder.append((pose,sum(int(r['pixels'])for r in stem if r['blade']=='0'),
                       sum(int(r['pixels'])for r in stem if r['blade']=='1'),
                       sum(int(r['pixels'])for r in data if int(r['lod'])==i)))
    report(dst/'bed-lod.csv','pose selected_stalk_px selected_blade_px same_variant_px',ladder)
    # Fixed source frame T08. Quantize only the centres of the near Su
    # Causeway band. The mesh projection uses the same per-plant kernel,
    # without depth from terrain, reflection, or the water shader.
    tops=[]
    for state,probe in [('B0',prior),('B5',current)]:
        bins=defaultdict(list)
        for r in read(probe/'T08-visible.csv'):
            if int(r['kind']) not in range(33,39) or int(r['pixels'])<6:continue
            x,y,z=float(r['x']),float(r['y']),float(r['z'])
            s=-.2567131*(x+1120.533)-.9664876*(z+152.574)
            t=.9664876*(x+1120.533)-.2567131*(z+152.574)
            if .39<y<3.4 and abs(t)<25. and -688<s<339:bins[int(r['x0'])//64].append(int(r['y0']))
        for k,v in sorted(bins.items()):tops.append((state,64*k,64*(k+1),len(v),min(v),median(v),round(pstdev(v),3)))
    report(dst/'canopy.csv','state x0 x1_exclusive fragments top_y median_y stdev_y',tops)

def main():
    parser=ArgumentParser(description=__doc__)
    cli=parser.add_subparsers(dest='task',required=True)
    slatecli=cli.add_parser('slate')
    slatecli.add_argument('path',type=Path)
    audit=cli.add_parser('review')
    for k in ('prior_probe','current_probe','before','after','out'):audit.add_argument(k,type=Path)
    args=parser.parse_args()
    if args.task=='slate':return slate(args.path)
    src=args.current_probe;dst=args.out
    dst.mkdir(parents=True,exist_ok=False)
    names=studio(src,dst)
    poses(args.before,args.after,dst)
    wind(src,dst,names)
    ground(src,dst,names)
    projection(args.prior_probe,src,dst,names)
    subprocess.run([sys.executable,HERE/'bed_registration.py',args.prior_probe,src,dst],check=True)
    subprocess.run([sys.executable,HERE/'bough_registration.py',args.prior_probe,src,args.before,args.after,dst],check=True)
    subprocess.run([sys.executable,HERE/'planting_check.py',src,dst/'pots'],check=True)

if __name__=='__main__':main()
