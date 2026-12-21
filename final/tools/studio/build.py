"""Evaluate the saved Blender masters, cook and test a standalone runtime tree.

Default to a clean output directory. Nothing in final/assets is modified
unless --install is explicit. Use the Blender executable, not a pip bpy.
"""
import argparse,hashlib,json,os,shutil,subprocess,sys,time
from pathlib import Path
from collections import Counter
from tempfile import NamedTemporaryFile

here=Path(__file__).resolve().parent
final=here.parents[1]
repo=final.parent
art=final/'art'
installed=final/'assets'

def digest(p):
    d=hashlib.sha256()
    with p.open('rb') as src:
        for b in iter(lambda:src.read(1<<20),b''):d.update(b)
    return d.hexdigest()
def checked_blender(cli):
    choices=[cli,os.environ.get('BLENDER'),shutil.which('blender'),
             '/Applications/Blender.app/Contents/MacOS/Blender',
             str(Path.home()/'Applications/Blender.app/Contents/MacOS/Blender')]
    choices.extend(sorted(Path(os.environ.get('ProgramFiles','C:/Program Files')).glob(
        'Blender Foundation/Blender */blender.exe'),reverse=True))
    for path in choices:
        if path and Path(path).is_file():return Path(path).resolve()
    raise FileNotFoundError('Pass the installed Blender executable with --blender')
def replace(src,dst):
    dst.parent.mkdir(parents=True,exist_ok=True)
    if dst.is_file() and digest(dst)==digest(src):return
    with NamedTemporaryFile(dir=dst.parent,prefix='.studio-',delete=False) as tmp:
        with src.open('rb') as f:shutil.copyfileobj(f,tmp)
    os.replace(tmp.name,dst)
def ctool(build,name):
    for folder in ('','bin','Release','bin/Release'):
        path=build/folder/(name+('.exe' if sys.platform=='win32' else ''))
        if path.is_file():return path
    raise FileNotFoundError(str(build/name))
def process(opt):
    t=time.monotonic()
    out=opt.out.resolve()
    if (final in out.parents or out==final or out==repo or
        (out.exists() and any(out.iterdir()))):
        raise ValueError('Choose a fresh build directory outside final/')
    out.mkdir(exist_ok=True,parents=True)
    commands=[]
    def run(label,*cmd):
        start=time.monotonic()
        log=out/(label+'.log')
        print(label,flush=True)
        with log.open('wb') as f:
            r=subprocess.run([str(x) for x in cmd],cwd=repo,stdout=f,stderr=subprocess.STDOUT,
                 env=dict(os.environ,PYTHONUTF8='1',PYTHONDONTWRITEBYTECODE='1'))
        commands.append(dict(step=label,seconds=round(time.monotonic()-start,3),code=r.returncode))
        if r.returncode:
            print(log.read_text(encoding='utf-8',errors='replace')[-1300:])
            raise RuntimeError(f'Check {log}')
    bl=checked_blender(opt.blender)
    cli=[bl,'--factory-startup','-b','-t','1','--disable-autoexec','--python-exit-code','1']
    python=[sys.executable,'-B']
    build=(opt.build or out/'native').resolve()
    staged=out/'assets'
    runtime=staged/'studio'
    audit=out/'audit'
    # Keep the pre-existing geodata and non-Blender layers as inputs.
    # Never inherit an old mesh or old material from the destination.
    def exclude(path,names):
        return {n for n in names if n.startswith('.') or
              (Path(path)==installed and n in ('studio','Skylight.bin'))}
    shutil.copytree(installed,staged,ignore=exclude)
    sources=sorted(f.relative_to(art).as_posix() for f in art.rglob('*.blend'))
    run('01-masters',*cli,'-P',here/'unpack_masters.py','--',art,out,*sources)
    run('02-geometry',*python,here/'cook.py',out/'interchange',runtime,audit)
    run('02-lettering',*python,here.parent/'imprint.py',installed/'plaques.png',
        runtime/'architecture/qy-board.wlm',staged/'plaques.png')
    notes=[json.loads(f.read_text(encoding='utf8')) for f in sorted((out/'masters').rglob('*.json'))]
    expected={name for m in notes for name in m['assets']}
    reports=[json.loads(f.read_text(encoding='utf8')) for f in sorted(audit.rglob('*.json'))]
    if (expected!={p['id'] for p in reports} or len(notes)!=len(sources) or
        len(expected)!=len(reports)):raise ValueError('Incomplete master inventory')
    totals={k:sum(item[k] for item in reports) for k in ('vertex_count','triangles',
        'degenerate_rejected','opposed_normals','coincident_triangles','uv_flat','uv_repaired')}
    if any(totals[k] for k in ['degenerate_rejected','opposed_normals','coincident_triangles','uv_flat']):
        raise ValueError('Inspect mesh audit before using this result: '+str(totals))
    tiles=sorted((art/'sources'/'samples').glob('*.blend'))
    paint=out/'paint'
    run('03-cycles',*cli,'-P',art/'sources'/'cast.py','--',paint,*tiles)
    run('04-coats',*python,here/'swatches.py',paint,runtime/'coats.bin',audit/'coats.json')
    run('05-fish',*cli,art/'lakeside'/'Carp.blend','-P',art/'lakeside'/'pondpaint.py','--',paint)
    shutil.copyfile(paint/'scales.bin',runtime/'scales.bin')
    shutil.copyfile(paint/'scales.json',audit/'scales.json')
    east=art/'sources'/'quyuan'
    run('05-bay',*cli,east/'BaySurfaces.blend','-P',east/'pack.py','--',
        runtime/'bay.bin',audit/'bay.json')
    run('05-shoots',*cli,art/'botany'/'LandingBed.blend','-P',east/'dawn.py','--',art/'botany'/'redwood',
        runtime/'dawn.bin',audit/'dawn.json')
    run('06-cmake','cmake','-S',repo,'-B',build,'-DCMAKE_BUILD_TYPE=Release','-DBUILD_TESTING=ON')
    run('07-tools','cmake','--build',build,'--config','Release','--parallel',opt.threads,'--target',
        'west_skylight','west_daylight','west_porch','studio_check','studio_payload_check','stage_probe')
    run('07-porch',ctool(build,'west_porch'),staged,runtime/'porch.bin',opt.threads)
    run('08-panel',ctool(build,'studio_check'),staged)
    run('09-stage',ctool(build,'stage_probe'),staged,out/'stage-measurements.csv')
    run('10-registration',*python,here/'stage_lens.py',out/'stage-measurements.csv',out/'stage-projections.csv')
    run('11-facade',*python,here/'balcony.py',out/'facade','--assets',runtime/'lakeside')
    if not opt.quick:
        args=[str(opt.cache.resolve())] if opt.cache else []
        if opt.cache:opt.cache.mkdir(exist_ok=True,parents=True)
        run('12-sky',ctool(build,'west_skylight'),staged,staged/'Skylight.bin',1024,opt.threads,*args)
        run('13-court',ctool(build,'west_daylight'),'--court',staged,runtime/'court.bin',448,opt.threads)
        run('13-transfer',ctool(build,'west_daylight'),staged,runtime/'daylight.bin',256,opt.threads)
    run('14-payload',ctool(build,'studio_payload_check'),staged,*(['--meshes-only'] if opt.quick else []))

    def outputs(path):
        items={f.relative_to(path).as_posix():digest(f) for f in (path/'studio').rglob('*')
               if f.is_file() and not f.name.startswith('.') and f.name not in ('daylight.bin','court.bin')}
        items['plaques.png']=digest(path/'plaques.png')
        if not opt.quick:
            for name in ['studio/daylight.bin','studio/court.bin','Skylight.bin']:
                if (path/name).is_file():items[name]=digest(path/name)
        return items
    before=outputs(installed);after=outputs(staged)
    delta=sorted(k for k in before.keys()|after.keys() if before.get(k)!=after.get(k))
    receipts=[f for f in audit.rglob('*.json')]
    changed=sorted(f.relative_to(audit).as_posix() for f in receipts
        if not (art/'audit'/f.relative_to(audit)).exists() or
        digest(f)!=digest(art/'audit'/f.relative_to(audit)))
    summary=dict(quick=opt.quick,versions=sorted(set(x['version'] for x in notes)),
        files=len(notes),editable_mesh_masters=sum(bool(x['assets']) for x in notes),
        meshes=len(reports),totals=totals,geometry_node_trees=sum(len(x['geometry_nodes']) for x in notes),
        shape_keys=sum(x['shape_keys'] for x in notes),packed_images=sum(len(x['packed_images']) for x in notes),
        modifiers=sum((Counter(x['modifiers']) for x in notes),Counter()),output_sha256=after,
        changed_runtime=delta,changed_mesh_and_material_receipts=changed,commands=commands)
    def save():
        summary['seconds']=round(time.monotonic()-t,3)
        (out/'result.json').write_text(json.dumps(summary,sort_keys=True,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    save()
    print('Masters',len(notes),'meshes',len(expected),'totals',totals,flush=True)
    print('Runtime differences',len(delta),delta[:12],'audit differences',len(changed),changed[:10],flush=True)
    if opt.compare and (delta or changed):raise ValueError('See result.json for comparison')
    if opt.install:
        missing=before.keys()-after.keys()
        if missing:raise ValueError('Review retired asset names before replacing the runtime: '+str(missing))
        for name in delta:
            if (installed/name).exists():replace(installed/name,out/'previous'/'assets'/name)
            replace(staged/name,installed/name)
        for name in changed:
            if (art/'audit'/name).exists():replace(art/'audit'/name,out/'previous'/'audit'/name)
            replace(audit/name,art/'audit'/name)
        run('15-registry',*python,final/'tools'/'assets.py','--refresh')
        run('16-program','cmake','--build',build,'--config','Release','--parallel',opt.threads,'--target',
            'CGFinalProject')
        save()
    print('Audit',out/'result.json',flush=True)
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('out',type=Path,help='new scratch folder, e.g. build-studio/recook')
    ap.add_argument('--blender',type=Path)
    ap.add_argument('--build',type=Path,help='reuse a native CMake build tree')
    ap.add_argument('--threads',type=int,default=min(10,os.cpu_count() or 1))
    ap.add_argument('--cache',type=Path,help='optional spatial cache for sky pages')
    ap.add_argument('--quick',action='store_true',help='skip the sky, daylight and courtyard bakes')
    how=ap.add_mutually_exclusive_group()
    how.add_argument('--install',action='store_true',help='replace changed payloads after checks and rebuild CGFinalProject')
    how.add_argument('--compare',action='store_true',help='fail for any byte difference from installed resources')
    opt=ap.parse_args()
    if opt.quick and opt.install:ap.error('Install a complete payload including illumination')
    if not 1<=opt.threads<=64:ap.error('threads must be 1..64')
    process(opt)
