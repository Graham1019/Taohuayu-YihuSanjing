"""Negative gates for the internal packager; production assets remain read-only."""
import importlib.util
from pathlib import Path
import shutil
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('packager', repo/'scripts/windows_package.py')
packager = importlib.util.module_from_spec(spec)
spec.loader.exec_module(packager)
package = repo/'dist/CGHomework2-Windows-x64'
dumpbin = Path(sys.argv[1])

def rejected(label, action, expected):
    try:
        action()
    except RuntimeError as error:
        if expected not in str(error): raise
        print('PASS rejected:', label)
    else:
        raise AssertionError('Gate accepted invalid input: '+label)

with tempfile.TemporaryDirectory(prefix='package-negative-', dir=repo/'build') as directory:
    root = Path(directory).resolve()
    assert root.is_relative_to((repo/'build').resolve())
    binaries = root/'bin'
    binaries.mkdir()
    for file in package.iterdir():
        if file.suffix.lower() in ('.exe','.dll'): shutil.copyfile(file, binaries/file.name)
    (binaries/'glfw3.dll').unlink()
    rejected('missing GLFW', lambda: packager.audit(binaries, dumpbin, root/'audit.log'), 'Missing non-system DLL')
    shutil.copyfile(package/'glfw3.dll', binaries/'glfw3.dll')
    exe = binaries/'CGHomework2.exe'
    original = exe.read_bytes()
    assert b'glfwCreateWindow\0' in original
    exe.write_bytes(original.replace(b'glfwCreateWindow\0', b'glfwCreateWindoX\0'))
    rejected('missing imported symbol', lambda: packager.audit(binaries, dumpbin, root/'audit.log'), 'Missing export')
    data = bytearray(original)
    pe = int.from_bytes(data[0x3c:0x40], 'little')
    data[pe+4:pe+6] = b'\x4c\x01'
    exe.write_bytes(data)
    rejected('wrong architecture', lambda: packager.PE(exe), 'Not x64')
    shutil.copytree(repo/'assets', root/'assets')
    (root/'assets/config/tree_anchors.txt').write_bytes(b'invalid')
    rejected('changed resource', lambda: packager.assets(repo/'assets', root/'assets'), 'Asset inventory/hash mismatch')
print('All 4 packaging failure gates passed.')
