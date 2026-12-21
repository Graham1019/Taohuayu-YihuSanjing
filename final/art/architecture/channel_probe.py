"""Build or read the auxiliary OpenGL coverage probe.

Use the isolated checks/ CMake project, or the build subcommand with a
macOS Unix Makefiles release. The original binary, shaders and repository
C++ stay untouched. Queries force GPU stalls.
Do not use this executable for performance or interactive visits.
"""
from pathlib import Path
import csv
import re
import shlex
import subprocess
import sys
from hashlib import sha256

ROOT=Path(__file__).resolve().parents[3]
INCLUDES=r"""
#include <fstream>
#include <string>
#include <vector>
"""
COUNTER=r"""
    unsigned probeFrame=0;
    void probeBuffer(const char *name,int width,int height,bool depthOnly) {
        const int channels=depthOnly?1:3;
        std::vector<float> values(size_t(width)*height*channels);
        glReadPixels(0,0,width,height,depthOnly?GL_DEPTH_COMPONENT:GL_RGB,GL_FLOAT,values.data());
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL probe readback");
        auto path=std::to_string(probeFrame)+"-"+name+".pfm";
        std::ofstream f(path,std::ios::binary);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        // PFM and OpenGL both start at the lower left. Mac arm64 is little-endian.
        f<<(depthOnly?"Pf\n":"PF\n")<<width<<" "<<height<<"\n-1.0\n";
        f.write(reinterpret_cast<const char*>(values.data()),std::streamsize(values.size()*sizeof(float)));
        f.close();
    }
"""
QUERY=r"""
                const bool measure=b.label&&frame.hideSelection&&
                    (std::string(b.label)=="summit-tea"||std::string(b.label)=="qy.terrace"||
                     std::string(b.label)=="moon-terrace"||std::string(b.label)=="moon-hall");
                GLuint query=0;
                if(measure){
                    glGenQueries(1,&query);
                    glBeginQuery(GL_SAMPLES_PASSED,query);
                }
                u.draw(stats,pass,false);
                if(measure){
                    glEndQuery(GL_SAMPLES_PASSED);
                    GLuint count=0;
                    glGetQueryObjectuiv(query,GL_QUERY_RESULT,&count);
                    glDeleteQueries(1,&query);
                    std::cout<<"arch-draw "<<probeFrame<<' '<<pass<<' '<<b.label<<' '
                             <<u.count/3<<' '<<count<<'\n';
                }
"""


def change(code,source,replacement):
    if code.count(source)!=1:
        raise ValueError('Renderer interface changed. Inspect '+source)
    return code.replace(source,replacement)


def sources(scratch,sea=False):
    scratch.mkdir(parents=True,exist_ok=True)
    src=ROOT/'final'/'src'
    (scratch/'Renderer.cpp').write_text(INCLUDES+(src/'Renderer.cpp').read_text(encoding='utf-8'),encoding='utf-8')
    gpu=(src/'WestGPU.inl').read_text(encoding='utf-8')
    # Isolate both CPU expressions from the actual current source. Keep the
    # cascades' origin formulas in sync even if the light is tuned later.
    def span(first,end):
        i=gpu.index(first)
        return gpu[i:gpu.index(end,i)]
    focus=span('    struct ShadowFocus','    void cameras(')
    near=span('        auto focus=shadowFocus','        float reach=')+span('        sunOrigin=eye+','        sunlight=ortho')
    far=span('        float tele=1.f-smoothstep(.105f','        float limit=radius*')+span('        distantOrigin=eye+','        distantLight=ortho')
    expressions=(near+far).replace('*f.west,','w,').replace('f.west->','w.')
    (scratch/'focus.inl').write_text(focus,encoding='utf-8')
    (scratch/'centres.inl').write_text(expressions,encoding='utf-8')
    if sea:
        # Historical projection control. Keep the actual renderer, survey
        # stations, shaders and asset set, restoring the old cascade centres and near extent.
        gpu=change(gpu,span('        auto focus=shadowFocus','        float width=clamp('),
                   '        ShadowFocus focus{};\n        float height=eye.y;\n')
    gpu=change(gpu,'    void submit(const Frame& frame,',COUNTER+'    void submit(const Frame& frame,')
    gpu=change(gpu,'                u.draw(stats,pass,false);',QUERY)
    gpu=change(gpu,'        architectureLevels(frame);','        if(frame.hideSelection)++probeFrame;\n        architectureLevels(frame);')
    for part,anchor,w,h,depth in (
            ('near','submit(frame,day,work,0,sunlight,sunOrigin,empty);','size','size','true'),
            ('far','submit(frame,day,work,3,distantLight,distantOrigin,empty);','farMapSize','farMapSize','true'),
            ('mirror','submit(frame,day,work.reflected,1,reflection,eye*vec3(1,-1,1),empty);','mirror.w','mirror.h','false')):
        gpu=change(gpu,anchor,anchor+f'\n        if(frame.hideSelection)probeBuffer("{part}",{w},{h},{depth});')
    (scratch/'WestGPU.inl').write_text(gpu,encoding='utf-8')


def build(directory):
    if sys.byteorder!='little' or sys.platform!='darwin':
        raise RuntimeError('This diagnostic targets the macOS release build')
    directory=directory.resolve()
    target=directory/'CMakeFiles'/'CGFinalProject.dir'
    original=directory/'bin'/'CGFinalProject'
    if not original.is_file():
        raise FileNotFoundError(original)
    scratch=directory/'architecture-channels'
    scratch.mkdir(exist_ok=True)
    src=ROOT/'final'/'src'
    sources(scratch)
    flags=(target/'flags.make').read_text()
    options=[]
    for key in ('CXX_DEFINES','CXX_INCLUDES','CXX_FLAGS'):
        options+=shlex.split(re.search('^'+key+r' = (.*)$',flags,re.M).group(1))
    # Recompile one translation unit using the build's own flags. Link
    # against exactly the other object files already used by the program.
    command=shlex.split((target/'link.txt').read_text())
    obj=scratch/'Renderer.cpp.o'
    subprocess.run([command[0],*options,'-I',str(src),'-c',str(scratch/'Renderer.cpp'),'-o',str(obj)],
                   cwd=directory,check=True)
    original_obj='CMakeFiles/CGFinalProject.dir/final/src/Renderer.cpp.o'
    if command.count(original_obj)!=1 or command.count('bin/CGFinalProject')!=1:
        raise ValueError('Unsupported CMake configuration')
    command[command.index(original_obj)]=str(obj)
    command[command.index('bin/CGFinalProject')]='bin/ArchChannelCheck'
    subprocess.run(command,cwd=directory,check=True)


def read(results,output):
    import numpy as np
    def rows(path):
        return list(csv.DictReader(path.open(encoding='utf-8-sig')))
    overall={row['frame']:row for row in rows(results/'stations.csv')}
    recorded=[]
    for folder in sorted(results.glob('*x*-*')):
        if not folder.is_dir():continue
        stations=rows(folder/'stations.csv')
        log=(folder/'survey.log').read_text()
        assert 'GL_errors=0' in log
        matches=re.findall(r'^arch-draw (\d+) (\d+) ([.\w-]+) (\d+) (\d+)$',log,re.M)
        for i,station in enumerate(stations,1):
            frame=station['frame']
            row=overall[frame]
            assert sha256((results/(frame+'.png')).read_bytes()).hexdigest()==row['sha256']
            label='qy.terrace' if frame.startswith('K1A') else 'moon-terrace' if frame.startswith('O03') else 'summit-tea'
            for code,channel in enumerate(('near','mirror','main','far')):
                size=''
                digest=row['ppm']
                if channel!='main':
                    raw=(folder/f'{i}-{channel}.pfm').read_bytes()
                    magic,dimensions,scale,body=raw.split(b'\n',3)
                    assert scale==b'-1.0' and magic==(b'PF' if channel=='mirror' else b'Pf')
                    w,h=map(int,dimensions.split())
                    values=np.frombuffer(body,dtype='<f4')
                    assert values.size==w*h*(3 if magic==b'PF' else 1) and np.isfinite(values).all()
                    if magic==b'Pf':
                        assert values.min()>=0 and values.max()<=1 and values.min()<1
                    size=f'{w}x{h}'
                    digest=sha256(raw).hexdigest()
                else:
                    size=row['width']+'x'+row['height']
                hits=[(int(n),int(k)) for j,p,b,n,k in matches if int(j)==i and int(p)==code and b==label]
                recorded.append([frame,channel,label,size,len(hits),sum(n for n,_ in hits),sum(k for _,k in hits),digest])
    assert len(recorded)==len(overall)*4
    with output.open('w',newline='') as f:
        out=csv.writer(f,lineterminator='\n')
        out.writerow(['frame','channel','batch','size','submitted_layers','submitted_triangles','samples_passed','sha256_pfm_or_main_ppm'])
        out.writerows(recorded)
    print(f'{len(overall)} stations, {len(recorded)} pass records')


if __name__=='__main__':
    if sys.argv[1]=='build':build(Path(sys.argv[2]))
    elif sys.argv[1]=='sources':sources(Path(sys.argv[2]),'--sea' in sys.argv)
    elif sys.argv[1]=='read':read(Path(sys.argv[2]),Path(sys.argv[3]))
    else:raise ValueError('Use build CMAKE_DIR, sources SCRATCH_DIR [--sea] or read RETAKE_DIR OUTPUT_CSV')
