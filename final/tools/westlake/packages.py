#!/usr/bin/env python3
"""Build checked desktop packages from two clean Release builds on a Mac."""
from pathlib import Path
import argparse, hashlib, json, os, plistlib, re, shutil, subprocess, sys, zipfile
HERE = Path(__file__).resolve()
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parents[1]))
from assets import check
from check_pe import examine

NAME = '桃花源·壶中西湖'
ROOT = HERE.parents[3]
APP = 'CGFinalProject'
HEAD = '''桃花源 · 壶中西湖
亭中一壶茶，容得湖山十景。

'''
VISIT = '''
按 B 唤花，按 Y 到亭内。鼠标停在壶身，看到金色高亮后轻点左键。
茶杯、手柄中间的空洞和倒影不触发过渡。古树下的题石仍通往桃花林。
轻点桌上的书或按 U 展开游湖图，按 Z 选天气与时段。再按一次收起面板。
按 1 至 0 选十景，I 应用意境，N 看近景，J 到步道，O 登舟，G 就近上岸，V 飞行。
在西湖按 P，点「曲院近观」选机位，再按 P 收起。半角分号和单引号可逐处前后切换。
按 F7 看秋杉，从高梢到低枝和根脚。按 F6 看夏季的迎薰阁、门环、匾额和灰瓦。
按 6 后轻点近水看鱼群，按 9 再按 N 到钟楼，靠近时按 F 撞钟。
F4 游十景，F9 推进当前镜头，F10 随白鹭飞行。移动或拖动可以自行接管。
左拖环顾，右拖送风，WASD 移动，滚轮推拉，Shift 加滚轮变焦。
F1 说明，F2 统计，K 切换艺术与均衡，F5 到 F8 选择春夏秋冬，空格暂停。
H 隐藏界面，X 保存 PNG 和机位数据到个人目录 Pictures/壶中西湖。
M 静音，减号与等号控制音量。Esc 结束。F3 进入独立压力场，1 返回发起处。
回岛时按 Y 回到茶席再点壶身，也能在 Z 面板点“归桃花屿”。

地形和建筑供艺术游览，不能用于现实导航。数据包含 © OpenStreetMap contributors（ODbL）、
Copernicus DEM 和 NASA / LROC 月面。资料及来源见 assets/WestLake-credits.md，
字体许可在 assets 内，库许可在 Licenses 内。相应提取数据及加工脚本随源码提供。

'''
def ensure(ok, message):
    if not ok:
        raise ValueError(message)

def call(*args):
    return subprocess.check_output(list(map(str,args)), text=True, stderr=subprocess.STDOUT).strip()

def digest(file):
    h = hashlib.sha256()
    with file.open('rb') as f:
        for block in iter(lambda:f.read(1048576),b''):
            h.update(block)
    return h.hexdigest()

def record(file, data):
    file.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

def pack(folder, output, prefix=''):
    with zipfile.ZipFile(output, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for p in sorted(folder.rglob('*')):
            name = prefix+p.relative_to(folder).as_posix()
            if p.name=='.DS_Store' or p.name.startswith('._'):
                continue
            if p.is_symlink():
                ensure(os.readlink(p)=='../Resources/assets','unexpected alias')
                i=zipfile.ZipInfo(name)
                i.create_system=3
                i.external_attr=0o120777<<16
                z.writestr(i,os.readlink(p).encode('utf-8'))
            elif p.is_file():
                z.write(p,name)
    with zipfile.ZipFile(output) as z:
        ensure(z.testzip() is None and len(z.infolist())==len(set(z.namelist())),output)
        ensure(all(not Path(n).is_absolute() and '..' not in Path(n).parts for n in z.namelist()),output)

def verify_tree(source, extracted):
    def files(root):
        return {p.relative_to(root).as_posix():digest(p) for p in root.rglob('*') if p.is_file() and p.name!='.DS_Store'}
    expected=files(source)
    ensure(expected==files(extracted),'uncompressed file mismatch')
    return expected

def prepare(folder, revision, source, win=False):
    exe=source/(APP+('.exe' if win else ''))
    ensure(revision.encode('ascii') in exe.read_bytes(),'source revision absent from '+str(exe))
    check(source/'assets')
    for file in ['GLAD.txt','GLFW.md','GLM.txt','stb_image.txt']:
        ensure((source/'Licenses'/file).is_file(),file)
    if win:
        ensure(not list(source.glob('*.dll')), 'unexpected release DLL')
        ensure((source/'Licenses/llvm-mingw/LLVM.txt').is_file(),'missing UCRT toolchain notices')
        spec=examine(exe)
        desktop=folder
        binary=desktop/exe.name
        start='Windows x64  •  Release\n解压整个 WestLake 文件夹，双击 CGFinalProject.exe。请保留同一目录的资源与许可文件。\n需要支持 OpenGL 3.3 Core 的显卡驱动。Windows 版本使用系统 UCRT。程序未经代码签名。\n'
    else:
        app=folder/(NAME+'.app')
        desktop=app/'Contents/Resources'
        binary=app/'Contents/MacOS'/APP
        start='macOS  •  Apple Silicon\n请在访达解压并打开“'+app.name+'”。部分键盘使用 fn 配合功能键。\n本地临时签名，未做 Apple 公证。另一台机器可能阻止首次打开。请勿移出包内资源。\n'
    binary.parent.mkdir(parents=True)
    shutil.copy2(exe,binary)
    for d in ['assets','Licenses']:
        shutil.copytree(source/d, desktop/d)
    notes=HEAD+start+VISIT+'源代码提交 '+revision+'\n'
    (folder/'打开说明.txt').write_bytes(notes.replace('\n','\r\n').encode('utf-8-sig'))
    if not win:
        (binary.parent/'assets').symlink_to('../Resources/assets',target_is_directory=True)
        shutil.copy2(ROOT/'final/app/WestLake.icns',desktop)
        meta={'CFBundleExecutable':APP,'CFBundleIdentifier':'org.taohuayuan.westlake',
              'CFBundleName':NAME,'CFBundleDisplayName':NAME,'CFBundlePackageType':'APPL',
              'CFBundleVersion':'1.2.0','CFBundleShortVersionString':'1.2',
              'CFBundleIconFile':'WestLake.icns','NSHighResolutionCapable':True,
              'SourceRevision':revision}
        (app/'Contents/Info.plist').write_bytes(plistlib.dumps(meta))
        call('codesign','-f','--sign','-','--timestamp=none',app)
        call('codesign','--verify','--deep','--strict',app)
        spec=dict(signature='local ad hoc',notarized=False)
    spec.update(source_revision=revision,original_sha256=digest(exe),executable_sha256=digest(binary))
    return spec

def main():
    ap=argparse.ArgumentParser()
    for name in ('mac','windows','out','work'):
        ap.add_argument('--'+name,type=Path,required=True)
    ap.add_argument('--revision',required=True)
    ap.add_argument('--windows-revision',help='separate 40-digit identity for a Windows-only patch')
    ap.add_argument('--check-draw',action='store_true',help='render a relative-path survey in a new folder')
    opt=ap.parse_args()
    ensure(re.fullmatch(r'[0-9a-f]{40}',opt.revision),'invalid source revision')
    winrev=opt.windows_revision if opt.windows_revision is not None else opt.revision
    ensure(re.fullmatch(r'[0-9a-f]{40}',winrev),'invalid Windows source revision')
    work=opt.work.resolve()
    base=opt.out.resolve()
    proof=base/'验证记录/平台'
    proof.mkdir(parents=True,exist_ok=True)
    work.mkdir(parents=True)
    mac=work/'Apple'
    win=work/'Win'
    m=prepare(mac,opt.revision,opt.mac)
    w=prepare(win,winrev,opt.windows,True)
    mz=base/'WestLake_macOS_arm64.zip'
    wz=base/'WestLake_Windows_x64.zip'
    pack(mac,mz)
    pack(win,wz,'WestLake/')
    launch=base/'本机游览'
    ensure(not launch.exists(),'choose a fresh output folder')
    call('ditto','-x','-k',mz,launch)
    bundle=launch/(NAME+'.app')
    binary=bundle/'Contents/MacOS'/APP
    m['verification']=call('codesign','--verify','--deep','--strict','--verbose=2',bundle)
    ensure(os.readlink(binary.parent/'assets')=='../Resources/assets','invalid resource link')
    ensure(os.access(binary,os.X_OK),'missing execute bit')
    m['arch']=call('lipo','-archs',binary)
    ensure(m['arch']=='arm64',m['arch'])
    m['system_libraries']=[s.strip().split(' (')[0] for s in call('otool','-L',binary).splitlines()[1:]]
    ensure(all(s.startswith(('/System/Library/','/usr/lib/')) for s in m['system_libraries']),'non-system import')
    m['zip_sha256']=digest(mz)
    m['members']=verify_tree(mac,launch)
    check(binary.parent/'assets')
    call(binary,'--verify-assets',proof/'Apple-assets.txt')
    target=work/'解压 Windows'
    with zipfile.ZipFile(wz) as z:
        z.extractall(target)
    wx=target/'WestLake'
    ensure(examine(wx/(APP+'.exe'))['sha256']==w['sha256'],'Windows image changed')
    if opt.check_draw:
        cwd=work/'相对路径复验'
        cwd.mkdir()
        (cwd/'lens.txt').write_text("moon santan 2 0 2 0 3\n",encoding='ascii')
        args=[str(binary),'--hidden','--no-vsync','--width','960','--height','540',
              '--clean','--slate','lens.txt','--survey','记录']
        run=subprocess.run(args,cwd=cwd,check=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                           text=True,timeout=100)
        ensure('GL_errors=0' in run.stdout and opt.revision in run.stdout,'bad output or revision')
        ensure((cwd/'记录/stations.csv').is_file() and (cwd/'记录/moon.ppm').stat().st_size>960*540*3,
               'relative survey output did not land in the caller directory')
        ensure(verify_tree(mac,launch)==m['members'],'signed contents changed during survey')
        m['after_draw']=call('codesign','--verify','--deep','--strict','--verbose=2',bundle)
        m['relative_survey']=digest(cwd/'记录/moon.ppm')
        (proof/'Apple-survey.txt').write_text(run.stdout,encoding='utf-8')
    w['zip_sha256']=digest(wz)
    w['members']=verify_tree(win,wx)
    check(wx/'assets')
    record(proof/'Apple-arm64.json',m)
    record(proof/'Windows-x64.json',w)
    print(binary)
    print(wx)
    print(mz.name,mz.stat().st_size,m['zip_sha256'])
    print(wz.name,wz.stat().st_size,w['zip_sha256'])

if __name__=='__main__':
    main()
