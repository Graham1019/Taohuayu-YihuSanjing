"""Build a disposable GL coverage experiment, separate from the timed viewer."""
import argparse
import csv
import shutil
import subprocess
import sys
from pathlib import Path

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
import retake
roots={
    'dawn':(-1655.48,-892.718), 'reed':(-1657.32,-898.72),
    'flare':(-1657.643,-907.021), 'lee':(-1661.23,-911.77),
    'arch':(-1696.761,-903.77), 'ridge':(-1733.186,-908.257),
    'hollow':(-1728.5,-907.5), 'brink':(-1726.23,-909.0),
    'willow':(-1644.16174,-855.81018),
    'fork':(-1724.25,-899.75), 'bent':(-1727.5,-894.25),
}
templates=('final/src','final/include','final/westlake','final/app','final/vendor','final/tests','final/tools',
           'third_party','include','assets','src','cmake')


def before(source,anchor,insertion):
    if source.count(anchor)!=1:
        raise ValueError(f'Expected exactly one anchor: {anchor!r}')
    return source.replace(anchor,insertion+anchor)


def build(a):
    out=a.work.resolve()
    out.mkdir(parents=True,exist_ok=True)
    src=out/'instrumented'
    src.mkdir()  # refuse a second patch or any in-place edit
    shutil.copy2(a.source/'CMakeLists.txt',src)
    for rel in templates:
        if (a.source/rel).is_dir():
            shutil.copytree(a.source/rel,src/rel)
    shutil.copytree(a.assets or a.source/'final/assets',src/'final/assets')
    gpu=src/'final/src/WestGPU.inl'
    cpp=gpu.read_text()
    sample='msaa&&u.shoots' in cpp
    exchange='exchangeCrown(' in cpp
    control=(here/'coverage.cpp.in').read_text()
    control=control.replace('@ROOTS@',','.join(f'{{{x:.4f}f,{y:.4f}f}}' for x,y in roots.values()))
    control=control.replace('@PROGRAM@','instanceProgram(u)' if 'auto instanceProgram=' in cpp else 'shader')
    split="""
                                auto slots=wl::lodSamples(u.exchange,samples);
                                if(u.exchange!=0)draws=int(slots.fixed!=0)+int(slots.split!=0);
                                auto weighted=[&](){
                                    if(u.exchange==0){one();return;}
                                    if(samples>1)glEnable(GL_SAMPLE_MASK);
                                    if(slots.fixed){
                                        if(samples>1)glSampleMaski(0,slots.fixed);
                                        one();
                                    }
                                    if(slots.split){
                                        if(samples>1)glSampleMaski(0,slots.split);
                                        program->setFloat("lodExchange",slots.fraction);
                                        one();
                                        program->setFloat("lodExchange",0);
                                    }
                                    if(samples>1){glSampleMaski(0,~0u);glDisable(GL_SAMPLE_MASK);}
                                };"""
    control=control.replace('@SPLIT@',split if exchange else 'auto weighted=one;')
    for key,fn in (('ENABLE','glEnable'),('DISABLE','glDisable')):
        control=control.replace(f'@{key}@',f'if(msaa&&u.shoots){fn}(GL_SAMPLE_ALPHA_TO_COVERAGE);' if sample else '')
    cpp=before(cpp,'    std::unique_ptr<Shader> solid,','    std::unique_ptr<Shader> leafFootprint;\n')
    cpp=before(cpp,'    WestUnit()=default;', '    std::vector<unsigned> surveyIndices[2];\n')
    # The material is flat, read from the provoking vertex. Reuse the original
    # VBO and instance data in all six measurements. No instrumented change to
    # the alpha or depth path can perturb the driver’s derivative selection.
    cpp=before(cpp,'            nearD=b.near;',"""
            if(plants){
                for(size_t t=0;t+2<m.indices.size();t+=3){
                    int kind=int(m.vertices[m.indices[t+2]].kind+.5f);
                    if(kind<33||kind>43)continue;
                    auto& dest=surveyIndices[kind==43];
                    dest.insert(dest.end(),m.indices.data()+t,m.indices.data()+t+3);
                }
            }
""")
    cpp=before(cpp,'            }\n        }\n\n        if(!casting){',control)
    gpu.write_text(cpp)
    directory=src/'final/assets/shaders'
    shader=(directory/'westSurface.glsl').read_text()
    exposure=(here/'coverage.glsl.in').read_text().replace('@CUT@','crownCut();' if exchange else '')
    code=before(shader,'    plantFragment(c,tex,id.x,id.y,world,objectInfo.xy);',exposure)
    (directory/'westFootprint.glsl').write_text(code)
    (directory/'plantFootprint.frag').write_text((directory/'plant.frag').read_text()
                                                .replace('westSurface.glsl','westFootprint.glsl'))
    subprocess.run(['cmake','-S',src,'-B',out/'build','-DCMAKE_BUILD_TYPE=Release','-DBUILD_TESTING=OFF'],check=True)
    subprocess.run(['cmake','--build',out/'build','--config','Release','--target','CGFinalProject',
                    '--parallel',str(a.threads)],check=True)


def read(path):
    with path.open(encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def collect(path):
    records=[]
    for batch in sorted(path.glob('*-*/survey.log')):
        stations=read(batch.with_name('stations.csv'))
        samples={}
        values={}
        for line in batch.read_text().splitlines():
            if line.startswith('METER '):
                frame,ms=map(int,line.split()[1:])
                samples[frame]=max(ms,1)
            elif line.startswith('COVER '):
                frame,target,part,*counts=map(int,line.split()[1:])
                values.setdefault((frame,target),[]).append(counts)
        # Renderer startup touches empty framebuffers and prewarms one view.
        # The survey then renders each row exactly once, through the last one.
        offset=len(samples)-len(stations)
        if offset<0 or any(f<offset for f,_ in values) or sorted(samples)!=list(range(len(samples))):
            raise ValueError((batch,len(samples),len(stations)))
        for frame,row in enumerate(stations,offset):
            ms=samples[frame]
            assert ms==max(1,int(row['msaa']))
            denom=ms*int(row['width'])*int(row['height'])
            for target,name in enumerate(roots):
                parts=values.get((frame,target),[])
                triangles,raw,cut,front,solid,visible,total=[sum(x) for x in zip(*parts)] if parts else (0,)*7
                if not (front<=cut<=raw<=total and visible<=solid):
                    raise ValueError((batch,frame,target,parts))
                records.append(dict(frame=row['frame'],plant=name,msaa=ms,screen_samples=denom,parts=len(parts),
                                    triangles=triangles,submitted=total,submitted_screens=round(total/denom,6),
                                    raster=raw,alpha=cut,depth=front,
                                    opaque_leaf=solid,opaque_depth=visible,
                                    raster_screens=round(raw/denom,6),alpha_screens=round(cut/denom,6),
                                    depth_screens=round(front/denom,6),opaque_screens=round(solid/denom,6),
                                    discard_fraction=round(1-cut/raw,6) if raw else '',
                                    layers_at_depth=round(cut/front,5) if front else ''))
    missing=set(roots)-{r['plant'] for r in records if r['raster']}
    if missing:
        raise ValueError('No representative samples for '+', '.join(sorted(missing)))
    with (path/'coverage.csv').open('w',newline='') as stream:
        writer=csv.DictWriter(stream,records[0].keys())
        writer.writeheader()
        writer.writerows(records)
    print(f'{len(records)//len(roots)} frames, {len(records)} tree observations')


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('step',choices=('build','capture','analyse'))
    cli.add_argument('work',type=Path)
    cli.add_argument('--source',type=Path,default=here.parents[3])
    cli.add_argument('--assets',type=Path)
    cli.add_argument('--threads',type=int,default=8)
    cli.add_argument('--eco',action='store_true')
    a=cli.parse_args()
    out=a.work/('eco' if a.eco else 'art')
    if a.step=='build':
        build(a)
        return
    if a.step=='capture':
        exe='CGFinalProject.exe' if sys.platform=='win32' else 'CGFinalProject'
        viewer=next((a.work/'build/bin').rglob(exe))
        out.mkdir(parents=True,exist_ok=True)
        slate=out/'poses.txt'
        keys=('flight shoulder bough up side back back2 root root-back peak frond blade-top '
              'lee-row lee-shape lee-rear lee-peak lee-path lee-shore lee-bough '
              'arch-view arch-rain row-over row-turn row-rear row-branch '
              'twin-edge twin-fork twin-gate curtain-gap curtain-air curtain-side').split()
        poses=(here/'stations.txt').read_text().splitlines()
        if set(keys)-{p.split()[0] for p in poses if p}:raise ValueError('Missing coverage pose')
        slate.write_text(''.join(p+'\n' for p in poses if p and p.split()[0] in keys))
        args=[sys.executable,here.parent/'retake.py',viewer,out,'K1A1566','quyuan-fir','K1A1558','K1A1575',
              '--slate',slate,'--trace']
        subprocess.run(args+(['--eco'] if a.eco else []),check=True,env=retake.viewer_env())
    collect(out)


if __name__=='__main__':
    main()
