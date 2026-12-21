"""Single-threaded sequential scene evaluation with a fresh depsgraph per file."""
import sys,json,bpy
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import export,inspect_master
def expand(source,out,files):
    seen={}
    for name in files:
        print('OPEN',name,flush=True)
        bpy.ops.wm.open_mainfile(filepath=str(source/name),load_ui=False,use_scripts=False)
        report=out/'masters'/Path(name).with_suffix('.json')
        inspect_master.main(report)
        keys=json.loads(report.read_text(encoding='utf8'))['assets']
        if not name.startswith(('survey/','sources/')):
            for key in keys:
                if key in seen:raise ValueError(f'Asset {key} owned by both {name} and {seen[key]}')
                seen[key]=name
            export.main(out/'interchange')
if __name__=='__main__':
    s=sys.argv[sys.argv.index('--')+1:]
    expand(Path(s[0]).resolve(),Path(s[1]).resolve(),s[2:])
