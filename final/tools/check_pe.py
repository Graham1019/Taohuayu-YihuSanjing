"""Read the ordinary import directory of a PE32+ Release. No developer PATH required."""
import hashlib, json, struct, sys
from pathlib import Path
from assets import check

SYSTEM = set(("kernel32 user32 gdi32 shell32 opengl32 advapi32 psapi ole32 oleaut32 winmm "
              "comdlg32 comctl32 shlwapi imm32 dwmapi uxtheme setupapi ws2_32 version bcrypt "
              "secur32 crypt32 ntdll dbghelp rpcrt4 wintrust msvcrt hid cfgmgr32").split())
def examine(path):
    data=path.read_bytes()
    def at(fmt,offset):return struct.unpack_from("<"+fmt,data,offset)
    pe=at("I",60)[0]
    if data[:2]!=b"MZ" or data[pe:pe+4]!=b"PE\0\0":raise ValueError("invalid PE")
    machine,n=at("HH",pe+4)
    opt=pe+24
    if machine!=0x8664 or at("H",opt)[0]!=0x20b:raise ValueError("expected AMD64 PE32+")
    if at("H",opt+68)[0]!=2:raise ValueError("expected Windows GUI subsystem")
    table=opt+at("H",pe+20)[0]
    sections=[at("IIII",table+i*40+8) for i in range(n)]
    def offset(addr):
        for size,rva,raw,ptr in sections:
            if rva<=addr<rva+min(size,raw):return ptr+addr-rva
        raise ValueError("unmapped import entry")
    names=[]
    for directory,stride,nameidx in [(1,20,12),(13,32,4)]:
        rva,length=at("II",opt+112+directory*8)
        if not rva:continue
        start=offset(rva)
        for i in range(start,start+length,stride):
            name=at("I",i+nameidx)[0]
            if not name:break
            j=offset(name)
            names.append(data[j:data.index(b"\0",j)].decode("ascii").lower())
    if not names:raise ValueError("empty import list")
    for dll in names:
        if not (dll.endswith(".dll") and (dll[:-4] in SYSTEM or dll.startswith(("api-ms-win-","ext-ms-win-")))):
            raise ValueError("unresolved non-system import: "+dll)
    return {"machine":"AMD64","subsystem":"Windows GUI","sha256":hashlib.sha256(data).hexdigest(),
            "system_imports":sorted(names),"non_system_dlls":[]}
if __name__=="__main__":
    folder=Path(sys.argv[1])
    if list(folder.glob("*.dll")):raise ValueError("static build unexpectedly includes DLLs")
    if any(not (folder/"Licenses"/name).is_file() for name in ("GLM.txt","GLFW.md","GLAD.txt","stb_image.txt")):
        raise ValueError("missing third-party notices")
    result=examine(folder/"CGFinalProject.exe")
    check(folder/"assets")
    print(json.dumps(result,indent=2))
    if len(sys.argv)>2:Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
