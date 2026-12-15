"""Internal Windows candidate packaging. Python stdlib only; never edits build inputs."""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

THIRD = 'assimp-vc143-mt.dll glfw3.dll poly2tri.dll minizip.dll z.dll kubazip.dll pugixml.dll'.split()
CRT = 'msvcp140.dll vcruntime140.dll vcruntime140_1.dll'.split()
SYSTEM = {'kernel32.dll', 'user32.dll', 'gdi32.dll', 'shell32.dll', 'advapi32.dll',
          'ole32.dll', 'ntdll.dll', 'ucrtbase.dll', 'bcrypt.dll', 'version.dll'}
PROTECTED = {
    'config/tree_anchors.txt': 'faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481',
    'models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb': 'f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728',
}

def require(ok, message):
    if not ok:
        raise RuntimeError(message)

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

class PE:
    """Read x64 PE imports (including delay imports), exports and debug records."""
    def __init__(self, path):
        self.path = path
        self.data = path.read_bytes()
        self.pe = self.u32(0x3c)
        require(self.data[:2] == b'MZ' and self.data[self.pe:self.pe+4] == b'PE\0\0', f'Invalid PE: {path}')
        require(self.u16(self.pe+4) == 0x8664 and self.u16(self.pe+24) == 0x20b, f'Not x64 PE+: {path}')
        self.opt = self.pe+24
        self.sections = []
        start = self.opt+self.u16(self.pe+20)
        for i in range(self.u16(self.pe+6)):
            off = start+i*40
            vs, va, size, raw = struct.unpack_from('<IIII', self.data, off+8)
            self.sections.append((va, max(vs, size), raw))

    def u16(self, off): return struct.unpack_from('<H', self.data, off)[0]
    def u32(self, off): return struct.unpack_from('<I', self.data, off)[0]
    def u64(self, off): return struct.unpack_from('<Q', self.data, off)[0]
    def offset(self, rva):
        for va, size, raw in self.sections:
            if va <= rva < va+size: return raw+rva-va
        raise RuntimeError(f'Invalid RVA {rva:x}: {self.path}')
    def string(self, rva):
        off = self.offset(rva)
        return self.data[off:self.data.index(b'\0', off)].decode('ascii')
    def directory(self, index):
        return struct.unpack_from('<II', self.data, self.opt+112+8*index)
    def imports(self):
        result = {}
        for directory, stride in [(1, 20), (13, 32)]:
            rva, size = self.directory(directory)
            if not rva: continue
            for off in range(self.offset(rva), self.offset(rva)+size, stride):
                if not any(self.data[off:off+stride]): break
                if directory == 1:
                    thunk, _, _, name, iat = struct.unpack_from('<IIIII', self.data, off)
                    thunk = thunk or iat
                else:
                    attrs, name, _, iat, thunk, _, _, _ = struct.unpack_from('<IIIIIIII', self.data, off)
                    require(attrs & 1, 'Unsupported VA-based delay import')
                    thunk = thunk or iat
                symbols = result.setdefault(self.string(name).lower(), [])
                pos = self.offset(thunk)
                while self.u64(pos):
                    value = self.u64(pos)
                    symbols.append(value & 0xffff if value >> 63 else self.string(value+2))
                    pos += 8
        return result
    def exports(self):
        rva, size = self.directory(0)
        if not rva: return {}
        off = self.offset(rva)
        base, count, names, funcs, strings, ords = struct.unpack_from('<IIIIII', self.data, off+16)
        exports = {}
        for i in range(count):
            address = self.u32(self.offset(funcs)+i*4)
            if address:
                exports[base+i] = self.string(address) if rva <= address < rva+size else True
        for i in range(names):
            name = self.string(self.u32(self.offset(strings)+i*4))
            ordinal = base+self.u16(self.offset(ords)+i*2)
            if ordinal in exports: exports[name] = exports[ordinal]
        return exports
    def sanitize_pdb(self):
        """Only zero-pad the private CodeView PDB path; leave code, GUID and age intact."""
        rva, size = self.directory(6)
        if not rva: return
        data = bytearray(self.data)
        for off in range(self.offset(rva), self.offset(rva)+size, 28):
            kind, length, _, raw = struct.unpack_from('<IIII', data, off+12)
            if kind == 2:
                require(data[raw:raw+4] == b'RSDS', 'Unsupported CodeView record')
                start = raw+24
                end = data.index(0, start, raw+length)
                basename = bytes(data[start:end]).replace(b'\\', b'/').rsplit(b'/', 1)[-1]
                data[start:end] = basename+b'\0'*(end-start-len(basename))
        self.path.write_bytes(data)

def audit(folder, dumpbin, log):
    binaries = sorted(list(folder.glob('*.dll'))+list(folder.glob('*.exe')))
    pes = {p.name.lower(): PE(p) for p in binaries}
    exports = {name: pe.exports() for name, pe in pes.items()}
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.LoadLibraryExW.argtypes = [ctypes.c_wchar_p, ctypes.c_void_p, ctypes.c_uint32]
    kernel.LoadLibraryExW.restype = ctypes.c_void_p
    kernel.GetProcAddress.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    kernel.GetProcAddress.restype = ctypes.c_void_p
    loaded = {}
    def symbol(dll, name, seen=()):
        require((dll, name) not in seen, 'Export forwarder cycle')
        if dll in pes:
            target = exports[dll].get(name)
            require(target is not None, f'Missing export {dll}!{name}')
            if isinstance(target, str):
                module, forwarded = target.rsplit('.', 1)
                symbol(module.lower()+'.dll', int(forwarded[1:]) if forwarded.startswith('#') else forwarded, seen+((dll, name),))
        else:
            require(dll in SYSTEM or dll.startswith(('api-ms-win-', 'ext-ms-win-')), f'Missing non-system DLL: {dll}')
            if dll not in loaded:
                loaded[dll] = kernel.LoadLibraryExW(dll, None, 0x800)  # SYSTEM32 only
            require(loaded[dll], f'OS dependency unavailable: {dll}')
            arg = ctypes.c_void_p(name) if isinstance(name, int) else ctypes.cast(ctypes.c_char_p(name.encode()), ctypes.c_void_p)
            require(kernel.GetProcAddress(loaded[dll], arg), f'Missing OS export {dll}!{name}')
    report = {}
    with log.open('w', encoding='utf-8') as output:
        for name, pe in pes.items():
            require(not re.search(r'(?:140d|mtd)\.dll$', name), f'Debug DLL: {name}')
            imports = pe.imports()
            report[name] = {dll: len(names) for dll, names in imports.items()}
            for dll, names in imports.items():
                for entry in names: symbol(dll, entry)
            result = subprocess.run([str(dumpbin), '/DEPENDENTS', str(pe.path)], capture_output=True, check=True)
            output.write(result.stdout.decode(errors='replace'))
    print(f'DLL/IMPORT SYMBOL PASS: {len(pes)} x64 binaries')
    return report

def assets(source, destination):
    original = {p.relative_to(source).as_posix(): sha(p) for p in source.rglob('*') if p.is_file()}
    copied = {p.relative_to(destination).as_posix(): sha(p) for p in destination.rglob('*') if p.is_file()}
    require(len(original) == 20 and {"shaders/flower.vert", "shaders/flower.frag"} <= original.keys() and original == copied, 'Asset inventory/hash mismatch')
    for name, digest in PROTECTED.items(): require(copied.get(name) == digest, f'Protected hash mismatch: {name}')

def run_cpu(exe, root, cwd, log, regression=None):
    env = dict(os.environ, PATH=os.environ['SystemRoot']+'\\System32;'+os.environ['SystemRoot'])
    model = root/'assets'/next(k for k in PROTECTED if k.endswith('.glb'))
    anchors = root/'assets/config/tree_anchors.txt'
    cmd = [str(exe)]
    if regression:
        cmd = [sys.executable, str(regression), str(exe), str(model), str(anchors)]
    env['PYTHONIOENCODING'] = 'utf-8'
    result = subprocess.run(cmd, cwd=cwd, env=env, capture_output=True, encoding='utf-8', timeout=180)
    log.write_text(f'{subprocess.list2cmdline(cmd)}\ncwd={cwd}\nPATH={env["PATH"]}\nexit={result.returncode}\n'+result.stdout+result.stderr, encoding='utf-8')
    require(result.returncode == 0, f'CPU FAILED: {log}\n{result.stdout}\n{result.stderr}')
    require(('All 18 CPU diagnostic cases passed' if regression else 'Geometry/anchors status=PASS') in result.stdout, 'Missing CPU success marker')
    print('18 REGRESSIONS PASS' if regression else 'GEOMETRY PASS: fb6b52c057cb5717, anchors 1-15')

def inventory(root):
    return {p.relative_to(root).as_posix(): sha(p) for p in sorted(root.rglob('*')) if p.is_file()}

def main():
    parser = argparse.ArgumentParser()
    for flag in ('repo', 'build', 'crt', 'dumpbin'): parser.add_argument('--'+flag, required=True, type=Path)
    args = parser.parse_args()
    repo, build, crt = args.repo.resolve(), args.build.resolve(), args.crt.resolve()
    require(os.name == 'nt', 'Windows required')
    require('VC/Redist/MSVC/' in crt.as_posix() and crt.as_posix().endswith('/x64/Microsoft.VC143.CRT'), 'Use official VS x64 Redist CRT')
    status = subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal'], cwd=repo)
    require(not status.strip(), 'Commit the package inputs before recording the source revision')
    cache = (build/'CMakeCache.txt').read_text(encoding='utf-8')
    def cache_path(key):
        match = re.search(r'^' + key + r':[^=]+=(.+)$', cache, re.MULTILINE)
        require(match, f'Missing {key} in CMake cache')
        return Path(match[1]).resolve()
    require(cache_path('CMAKE_HOME_DIRECTORY') == repo, 'Build belongs to a different checkout')
    triplet = cache_path('VCPKG_INSTALLED_DIR')/'x64-windows'
    src = build/'bin/Release'
    for name in ['CGHomework2.exe','CGHomework1GeometryCheck.exe', *THIRD]:
        require((src/name).is_file(), f'Missing Release input: {name}')
    assets(repo/'assets', src/'assets')
    dist = repo/'dist'
    dist.mkdir(exist_ok=True)
    name = 'CGHomework2-Windows-x64'
    # Unique staging; old accepted candidates are not overwritten on failure.
    work = Path(tempfile.mkdtemp(prefix='w2-', dir=dist))
    package = work/name
    package.mkdir()
    evidence = work/'evidence'
    evidence.mkdir()
    provenance = {}
    for filename in ['CGHomework2.exe', *THIRD, *CRT]:
        origin = crt/filename if filename in CRT else src/filename
        shutil.copyfile(origin, package/filename)
        if filename in THIRD: PE(package/filename).sanitize_pdb()
        provenance[filename] = {'input_sha256': sha(origin), 'packaged_sha256': sha(package/filename)}
    for filename in THIRD:
        require(sha(src/filename) == sha(triplet/'bin'/filename),
                f'App-local DLL differs from manifest installation: {filename}')
    revision = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=repo, text=True).strip()
    asset_tree = subprocess.check_output(['git', 'rev-parse', 'HEAD:assets'], cwd=repo, text=True).strip()
    shutil.copytree(src/'assets', package/'assets')
    shutil.copyfile(repo/'packaging/windows/README-Windows.txt', package/'README-Windows.txt')
    with (package/'README-Windows.txt').open('a', encoding='utf-8') as readme:
        readme.write(f'\nSource commit: {revision}\nGit assets tree: {asset_tree}\n')
    licenses = package/'licenses'
    licenses.mkdir()
    share = triplet/'share'
    for port in ['assimp','glfw3','glm','jhasse-poly2tri','kubazip','minizip','polyclipping','pugixml','rapidjson','stb','utfcpp','zlib']:
        shutil.copyfile(share/port/'copyright', licenses/(port+'.txt'))
    for lib in ['glad','stb']: shutil.copyfile(repo/'third_party'/lib/'LICENSE', licenses/(lib+'-bundled.txt'))
    shutil.copyfile(repo/'packaging/windows/Microsoft-Runtime.txt', licenses/'Microsoft-Runtime.txt')
    shutil.copyfile(repo/'vcpkg-overlay/assimp/LICENSE.vcpkg.txt', licenses/'vcpkg.txt')
    shutil.copyfile(repo/'vcpkg-overlay/assimp/deterministic-vector-math.patch', licenses/'deterministic-vector-math.patch')
    # Every candidate is for internal course acceptance, not a public release.
    closure = audit(package, args.dumpbin, evidence/'dumpbin.log')
    assets(repo/'assets', package/'assets')
    for file in package.rglob('*'):
        if file.is_file():
            data = file.read_bytes().lower()
            for value in [str(repo), str(repo).replace('\\','/'), os.environ['USERPROFILE']]:
                for encoding in ['utf-8','utf-16le']:
                    require(value.lower().encode(encoding) not in data, f'Developer path leak: {file}')
    # Internal-only diagnostic copy next to the exact package DLLs and assets.
    validation = work/'validation'
    shutil.copytree(package, validation)
    shutil.copyfile(src/'CGHomework1GeometryCheck.exe', validation/'CGHomework1GeometryCheck.exe')
    audit(validation, args.dumpbin, evidence/'diagnostic-dependencies.log')
    run_cpu(validation/'CGHomework1GeometryCheck.exe', validation, work, evidence/'geometry.log')
    run_cpu(validation/'CGHomework1GeometryCheck.exe', validation, work, evidence/'regression.log', repo/'tests/geometry_check_failures.py')
    entries = inventory(package)
    (package/'SHA256SUMS.txt').write_text(''.join(f'{digest}  {path}\n' for path, digest in entries.items()), encoding='utf-8')
    entries = inventory(package)
    archive = work/(name+'-Release.zip')
    with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for relative in entries:
            info = zipfile.ZipInfo(name+'/'+relative, date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, (package/relative).read_bytes())
    digest = sha(archive)
    extracted = Path(tempfile.mkdtemp(prefix='CGHomework2 中文验收 '))
    with zipfile.ZipFile(archive) as z:
        require(z.testzip() is None, 'ZIP CRC failure')
        z.extractall(extracted)
    restored = extracted/name
    require(inventory(restored) == entries, 'ZIP round-trip content mismatch')
    require(sha(archive) == digest, 'ZIP changed during extraction')
    assets(repo/'assets', restored/'assets')
    audit(restored, args.dumpbin, evidence/'extracted-dependencies.log')
    # Verify extracted DLL bytes via a temporary diagnostic beside those files.
    diagnostic = restored/'CGHomework1GeometryCheck.exe'
    shutil.copyfile(src/diagnostic.name, diagnostic)
    try:
        run_cpu(diagnostic, restored, work, evidence/'extracted-geometry.log')
    finally:
        diagnostic.unlink()
    require(inventory(restored) == entries, 'Extraction changed after diagnostic')
    report = {'technical_status':'PASS', 'distribution_license':'NOT CONFIRMED; internal candidate only',
              'gpu_gui_package':'NOT TESTED', 'unicode_cpu_path':str(restored), 'clean_machine':'NOT TESTED',
              'file_count':len(entries), 'zip_sha256':digest, 'closure':closure, 'provenance':provenance}
    (evidence/'result.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    checksum = work/(archive.name+'.sha256')
    checksum.write_text(f'{digest}  {archive.name}\n', encoding='ascii')
    # Publish only after all gates. Fixed outputs are moved into the unique run as backups.
    published, backups = [], []
    try:
        for source in (package, archive, checksum):
            target = dist/source.name
            require(not target.is_symlink(), 'Refusing linked output target')
            if target.exists():
                backup = work/('previous-'+target.name)
                target.rename(backup)
                backups.append((backup, target))
            source.rename(target)
            published.append((target, source))
    except Exception:
        for target, source in reversed(published):
            target.rename(source)
        for backup, target in reversed(backups):
            backup.rename(target)
        raise
    final = dist/archive.name
    print(f'PACKAGE TECHNICAL PASS: files={len(entries)} ZIP={final} SHA256={digest}')
    print(f'EVIDENCE: {evidence}')
    print('PUBLIC DISTRIBUTION: NOT AUTHORIZED / license eligibility unconfirmed')
    print('PACKAGE GUI / WINDOWS 10 / CLEAN MACHINE: NOT TESTED')

if __name__ == '__main__':
    try: main()
    except Exception as error:
        print(f'FAILED: {error}', file=sys.stderr)
        sys.exit(1)
