"""Test contact between the closed parts of each length and equipment combination."""
from pathlib import Path
import sys,bpy,json
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'bridges'))
from contacts import examine
out=Path(sys.argv[sys.argv.index('--')+1])
out.mkdir(parents=True,exist_ok=True)
def check(p,ids):
    rows=examine([o for o in bpy.context.scene.objects if o.get('wl_asset','').split('/')[-1] in ids])
    (out/(p+'.json')).write_text(json.dumps(rows,ensure_ascii=False,indent=2))
    print('CHECK',p,rows['shells'],rows['sets'])
    for r in rows['parts'][1:5]:print('piece',r['center'],r['size'],r['objects'])
    return rows['sets']==1
ok=[]
for i in range(3):
    x=['punt-'+str(i)]
    ok.append(check(f"body-{i}",x))
    if i!=2:ok.append(check(f"geared-{i}",x+['sweep-'+str(i)]))
if not all(ok):raise ValueError("Unattached shells")
