# W1 — Windows native Release build validation

Validation date: 2026-11-09 (Asia/Shanghai). Scope: native environment, Release build,
CPU geometry regression, static resource review and DLL inventory. W2–W4 are not included.

## Git safety

Before changes, `main`, fetched `origin/main`, and the existing
`fix/hw1-windows-release` all pointed to
`9df95ee153e00e93e3a2782836ef9a90ddd06a1a`. Worktree was clean. The remote had no
branch of that name. No HW2 history was merged, no assets were modified, and main
was not edited. Initial sandbox fetch failed; an authorized elevated fetch succeeded.

## Environment and setup

- OS: Windows 11 Pro x64, 25H2, build 26200.9711. CIM reports Windows 11;
  the legacy registry ProductName misleadingly reports Windows 10 Pro.
- Git 2.49.0.windows.1: `C:\Program Files\Git\cmd\git.exe`.
- Python 3.13.1: `C:\Users\29830\AppData\Local\Programs\Python\Python313\python.exe`.
- Existing CMake 3.30.5: `C:\Qt\Tools\CMake_64\bin\cmake.exe`.
- Existing Ninja 1.12.1: `C:\Qt\Tools\Ninja\ninja.exe`; main project uses VS, not Ninja.
- No VS2022 installer/toolchain instance was initially found. Existing Windows Kits
  contained debugging/performance tools, not the required C++ SDK include/lib tree.
- User explicitly authorized minimal toolchain installation. Installed using:

```powershell
winget install --id Microsoft.VisualStudio.2022.BuildTools --exact --source winget --accept-source-agreements --accept-package-agreements --override "--quiet --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 --add Microsoft.VisualStudio.Component.Windows11SDK.26100"
```

Reused existing CMake/Ninja; no global PATH changes or existing vcpkg replacement.
Isolated vcpkg root: `C:\Dev\CG-Homework1\build\tools\vcpkg`.
Manifest and checkout baseline: `bf19794383e8fb95eba5aa553235bc8ec2271688`.
vcpkg tool: `2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b`.
Manifest pins GLFW 3.5.1, GLM 1.0.3, Assimp 6.0.5 (port revisions 0).

## Protected assets

Source files checked with Windows `Get-FileHash -Algorithm SHA256`:

| Asset | SHA-256 |
| --- | --- |
| `assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb` | `f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728` |
| `assets/config/tree_anchors.txt` | `faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481` |

Both match authoritative values. Anchors retain LF line endings in Git and the
worktree; header is `TREE_ANCHORS_V1 fb6b52c057cb5717`, with 15 records, IDs 1–15.
Header inspection alone is not a computed geometry signature test.

## Static Windows path review

- Both executables locate `assets` through `canonical(argv[0]).parent_path()`;
  no developer-specific absolute asset path is embedded. CMake copies the full
  asset directory beside the executables through the always-run `copy_assets` target.
- GUI requests OpenGL 3.3 Core and CMake requires C++17.
- Shader and anchor loading use `ifstream(filesystem::path)`.
- Texture loading converts to `path.string()` and calls `stbi_load`; the stb
  implementation does not enable `STBI_WINDOWS_UTF8`.
- Assimp loading converts to `path.string()` before `Importer::ReadFile`.
- Narrow `argv`, texture and Assimp interfaces remain Unicode/code-page risks;
  Chinese-path execution is NOT TESTED in W1. `/utf-8` compilation does not itself
  solve runtime filename encoding.
- Authoring writes beside the EXE to `assets/config/anchor_candidates.txt`, never
  the authoritative anchors. This requires write permission. Temporary creation
  uses narrow `fopen(..., "wbx")`; Unicode handling and repeated replacement via
  `filesystem::rename` require W3 runtime verification.
- Bare-name/PATH launch and arbitrary working-directory behavior require explicit
  verification; static inspection is not a general portability guarantee.

## Reproduction commands

Run from `C:\Dev\CG-Homework1` in PowerShell. Dependency installation needs network
access. All tool paths are explicit; no permanent environment changes are needed.

```powershell
git clone https://github.com/microsoft/vcpkg.git build/tools/vcpkg
git -C build/tools/vcpkg checkout --detach bf19794383e8fb95eba5aa553235bc8ec2271688
& build/tools/vcpkg/bootstrap-vcpkg.bat -disableMetrics
$env:VCPKG_DISABLE_METRICS = '1'
$env:VCPKG_MAX_CONCURRENCY = '4'
& build/tools/vcpkg/vcpkg.exe install --triplet x64-windows --host-triplet x64-windows --x-manifest-root=C:/Dev/CG-Homework1 --x-install-root=C:/Dev/CG-Homework1/build/windows-x64/vcpkg_installed
& C:/Qt/Tools/CMake_64/bin/cmake.exe -S . -B build/windows-x64 -G 'Visual Studio 17 2022' -A x64 -DCMAKE_TOOLCHAIN_FILE=C:/Dev/CG-Homework1/build/tools/vcpkg/scripts/buildsystems/vcpkg.cmake -DVCPKG_INSTALLED_DIR=C:/Dev/CG-Homework1/build/windows-x64/vcpkg_installed -DVCPKG_TARGET_TRIPLET=x64-windows -DVCPKG_HOST_TRIPLET=x64-windows -DVCPKG_MANIFEST_INSTALL=OFF '-DCMAKE_CXX_FLAGS_INIT=/utf-8'
& C:/Qt/Tools/CMake_64/bin/cmake.exe --build build/windows-x64 --config Release --parallel 4 -- /nodeReuse:false
& ./build/windows-x64/bin/Release/CGHomework1GeometryCheck.exe
python tests/geometry_check_failures.py build/windows-x64/bin/Release/CGHomework1GeometryCheck.exe assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
```

Check `$LASTEXITCODE` after every native command; stop on failure. Skip cloning if
the isolated checkout already exists, and verify its HEAD instead of replacing it.
The first configure receives the toolchain, matching the repository Windows workflow.
Dependency/configure/build/CPU logs are retained under ignored `build/windows-x64`.

Verified installation: VS2022 Build Tools 17.14.44 (17.14.37827.9), toolset directory
14.44.35207, x64 compiler 19.44.35229.0 at
`C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x64\cl.exe`.
Windows SDK include/lib version 10.0.26100.0 at
`C:\Program Files (x86)\Windows Kits\10`. Installer exited successfully.
vcpkg downloaded its own CMake 4.4.3 under its tools directory for dependency builds;
the project generator uses the existing CMake 3.30.5.

## Failures and repairs

1. Toolchain initially absent: installed the authorized minimal VS2022 tools and SDK.
2. Sandboxed MSBuild stalled at `Checking Build System`, spawning worker nodes without
   compiling. Interrupted that invocation and repeated outside the sandbox with
   `/nodeReuse:false`; build succeeded. This was not a C++ compiler error.
3. Stock Assimp 6.0.5 imported one mesh, 28,835 vertices, 120,000 indices and 40,000
   triangles, but computed `f954c61c132a8f04`; GeometryCheck correctly exited 1.
   The original regression script stopped at `valid input`. A sandbox temp-cleanup
   permission failure was separate; the unsandboxed rerun confirmed the signature
   failure without the cleanup error.
4. A separate, ignored MSVC probe imported with the same flags except pretransform,
   then applied the original node matrix and inverse-transpose normal matrix. Ordinary
   arithmetic reproduced `f954c61c132a8f04` exactly. Explicit fused multiply-add
   for the vector products and normal squared length reproduced `fb6b52c057cb5717`
   exactly with the same mesh/index order. The source quaternion is
   `(x,y,z,w)=(0.7071068286895752,0,0,0.7071068286895752)`; no matrix correction was needed.
   This isolates the difference to floating-point contraction/rounding in Assimp's
   vector transforms and normalization, not asset corruption or anchor IDs.
5. Added a baseline-derived Assimp overlay selected by `vcpkg-configuration.json`.
   Three vector functions now explicitly use `std::fma`, including squared length
   `fma(z,z,fma(x,x,y*y))`. No fast-math or AVX architecture flag is used. The first
   draft patch had incorrect diff hunk counts and was rejected before compilation;
   corrected counts applied successfully. Neither protected asset, signature value,
   signature algorithm nor assertions changed.
6. After the geometry fix, the regression harness passed its first two cases but
   Windows CreateProcess could not locate the bare EXE using the child environment's
   PATH. The harness now resolves that PATH with `shutil.which` on Windows and passes
   `executable=` while retaining the original command/argv[0]. All original assertions
   and all 18 cases remain enabled; the complete suite now passes.

The build reports two C4996 warnings in existing CandidateExport.cpp (`strerror`,
`fopen`); no compiler errors. They were not suppressed or refactored in W1.
The CMake pthread probes fail on Windows but `Found Threads: TRUE` follows; this is
normal platform detection, not a Configure failure.

## DLL inventory and W2 requirements

Measured with the installed x64 `dumpbin.exe /DEPENDENTS` for both EXEs and every
adjacent third-party DLL. Full output is in `build/windows-x64/audit.log`.

| Binary | Third-party DLL imports |
| --- | --- |
| CGHomework1.exe | glfw3.dll, assimp-vc143-mt.dll |
| CGHomework1GeometryCheck.exe | assimp-vc143-mt.dll |
| assimp-vc143-mt.dll | poly2tri.dll, minizip.dll, z.dll, kubazip.dll, pugixml.dll |
| minizip.dll | z.dll |
| glfw3.dll, poly2tri.dll, kubazip.dll, pugixml.dll, z.dll | No additional third-party DLLs |

All seven third-party DLLs were actually copied beside the EXEs by vcpkg app-local
deployment, and all direct imports resolved either there or in System32 on this host.
GLM is static here; GLAD and cg_geometry are built as static libraries.
The `mt` text in Assimp's filename does **not** prove static CRT linkage: its PE imports
include MSVCP140.dll, VCRUNTIME140.dll and VCRUNTIME140_1.dll.

This build's patched Assimp DLL SHA-256:
`91c554ba3cca06db3bf067af7336d35efa45ac0bb9c1de3400fb3e154d24529f`.
This identifies the observed binary, not a reproducible-build checksum requirement.

MSVC runtime imports across the closure: **MSVCP140.dll, VCRUNTIME140.dll,
VCRUNTIME140_1.dll**, plus `api-ms-win-crt-*` API sets for runtime, heap, math, string,
stdio, filesystem, convert, locale, time and utility. The three MSVC runtime DLLs are
currently supplied by System32 (14.50.35719.0), not copied beside the EXEs.
W2 must choose and verify an allowed app-local runtime deployment or redistributable
installation; today's CPU result does not establish clean-machine readiness.

Direct system imports include KERNEL32.dll; GLFW additionally imports USER32.dll,
GDI32.dll and SHELL32.dll. OpenGL is loaded at runtime by GLFW/GLAD: absence of
OPENGL32.dll from the EXE import table does not eliminate the Windows OpenGL driver
requirement. Do not bundle Windows system DLLs or API-set stubs.

W2 must retain the patched Assimp DLL (stock 6.0.5 fails the signature), all seven
third-party DLLs, the full assets tree, appropriate license notices, and a verified
MSVC runtime solution. A ZIP, clean-machine test and extraction test are outside W1.

## Native result status

| Check | Final result |
| --- | --- |
| VS2022 x64 Configure | PASS, exit 0 |
| MSVC Release build, C++17 | BUILD PASS, exit 0 |
| CGHomework1.exe and CGHomework1GeometryCheck.exe | Generated; both PE machine 0x8664 |
| All 18 copied asset files | Byte-identical to source |
| GeometryCheck with patched Assimp 6.0.5 | CPU TEST PASS, exit 0 |
| Geometry | 1 mesh, 28,835 vertices, 120,000 indices, 40,000 triangles |
| Calculated / expected signature | `fb6b52c057cb5717` / `fb6b52c057cb5717` |
| Anchors | 15 valid records, IDs 1–15 |
| Original CPU regression suite | CPU TEST PASS, all 18 cases |
| Source GLB and anchors after tests | Original SHA-256 values unchanged |
| CPU default resources, cwd C:\Windows\Temp, PATH only System32/Windows | PASS, exit 0 |

Final executables and assets reside in
`C:\Dev\CG-Homework1\build\windows-x64\bin\Release`.
The isolated-PATH test ran the EXE by absolute path with no explicit resource arguments;
it confirms this CPU launch does not need the repository working directory or vcpkg
PATH. System-installed MSVC runtime was still present, so this is not an extraction
or clean-machine test. Neither GUI portability nor Windows 10 compatibility is claimed.

GPU GUI TEST: **NOT TESTED**. No Windows OpenGL window or interactive acceptance
was performed in W1. Manual acceptance must check tree and 15 buds, growth behavior,
camera WASD/right-drag/wheel, resize, ground texture switching, anchor debug and
candidate export, and normal exit. CPU import success cannot prove rendering.

Chinese-path GUI/CPU execution: **NOT TESTED** (W3). Windows 10 runtime and a clean
machine without developer tools: **NOT TESTED**. W2 packaging may begin only after
the final CPU signature and original regressions pass; release readiness additionally
requires GUI, runtime closure, extraction and path acceptance.

W1 decision: **ready to start W2 packaging work**, with the above runtime and GUI
acceptance conditions still open. W1 stops here; no formal ZIP or W2 deployment is made.

Installation component reference: [Microsoft VS2022 Build Tools component IDs](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools?view=vs-2022).
