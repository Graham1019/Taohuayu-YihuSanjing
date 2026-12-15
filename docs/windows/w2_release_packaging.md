# W2 — Windows x64 internal acceptance package

Date: 2026-11-09 (Asia/Shanghai).

## Scope and Git baseline

Base: `fix/hw1-windows-release`, commit
`00dd2020c558b10e0c1689dd2afe11343e8186b1` (W1 PR #4, not merged).
Branch: `feat/hw1-windows-package`. Remote main remained
`9df95ee153e00e93e3a2782836ef9a90ddd06a1a`. Initial worktree was clean.
No HW2 changes, main edits, resets, forced pushes or merges.

The user subsequently clarified: prepare an internal course package and push the
source changes; do not publish a release. The earlier prohibition on committing
EXE/DLL/ZIP files remains in effect. `dist/` and build artifacts are ignored.
This is not the W4 report/Canvas submission bundle.

**Technical packaging checks: PASS. Public-distribution eligibility: NOT CONFIRMED.**
The user explicitly stated that their Visual Studio license eligibility is not yet
confirmed. Accordingly this document does not claim an unconditional W2 distribution
PASS. There is no GitHub Release, published binary or automatic merge.

## CRT strategy and official basis

Use the installed Microsoft Visual Studio 2022 x64 Redistributable files, unmodified:

`C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Redist\MSVC\14.44.35112\x64\Microsoft.VC143.CRT`

Packaged files: `msvcp140.dll`, `vcruntime140.dll`, `vcruntime140_1.dll`, all file
version **14.44.35211.0**, x64. PowerShell Authenticode verification returned Valid
with Microsoft Corporation certificates. Source/package SHA-256 values are identical.
These are the CRT components supplied with the installed v143 14.44 toolset; the
compiler is 19.44.35229. No `/MD`/`/MT` or triplet change was made.

[Microsoft's deployment documentation](https://learn.microsoft.com/en-us/cpp/windows/determining-which-dlls-to-redistribute?view=msvc-170)
permits local deployment from the Visual Studio Redist directories, requires compatible
toolset/runtime versions, and explains that Windows 10+ supplies UCRT as an OS component.
[The VS2022 redistribution list](https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution)
includes eligible unmodified VC/Redist files, excluding debug_nonredist, subject to a
valid Visual Studio license and its terms. The package includes these references and
an explicit eligibility-pending notice. The local app maintainer is responsible for
delivering runtime servicing updates. These sources establish the component/deployment
route, not the project owner's unconfirmed license eligibility.

No System32 DLL, UCRT DLL, API-set stub, debug runtime, redistributable installer,
compiler or developer PATH is included. App-local runtime readiness is supported by
architecture, import/export closure and CPU testing, not by a clean-machine test.
The host still has globally installed VC++ Runtime; absence of a global runtime has
**not** been tested. No claim of public redistribution authorization is made.

## DLL and symbol closure

| Consumer | Non-system imports |
| --- | --- |
| CGHomework1.exe | glfw3.dll, assimp-vc143-mt.dll, three CRT DLLs |
| assimp-vc143-mt.dll | poly2tri.dll, minizip.dll, z.dll, kubazip.dll, pugixml.dll, three CRT DLLs |
| minizip.dll | z.dll, vcruntime140.dll |
| glfw3.dll, kubazip.dll, z.dll | vcruntime140.dll |
| poly2tri.dll, pugixml.dll | three CRT DLLs |
| msvcp140.dll | vcruntime140.dll, vcruntime140_1.dll |
| vcruntime140_1.dll | vcruntime140.dll |
| vcruntime140.dll | OS/API-set imports only |

All 11 shipped PE files (one EXE and ten DLLs) are AMD64 PE32+, with no Debug DLLs.
The packager parses normal and delay-import tables for every binary, resolves named
and ordinal imports against packaged exports, follows export forwarders, and checks
OS imports through the host Windows loader restricted to System32. It rejects missing
non-system DLLs instead of finding them on PATH/System32. `dumpbin /DEPENDENTS` output
is also retained for every PE. There were no missing imports or symbols on this host.
System API availability on Windows 10 remains a W3 test, not an inference from Windows 11.

GLFW's source was additionally reviewed for dynamic loading: native WGL loads
`opengl32.dll`; Windows support probes user32, dinput8, XInput variants, dwmapi,
shcore and ntdll. XInput versions are fallbacks, not files to bundle. This application
uses native OpenGL, not the alternative EGL/GLES/OSMesa backends whose optional DLL
names also appear in GLFW. The GPU driver and its OpenGL implementation are OS/driver
prerequisites; W2 does not test context creation or dynamic driver behavior.

## W1 Assimp preservation and private PDB paths

Input Assimp is the patched W1 DLL, SHA-256:
`91c554ba3cca06db3bf067af7336d35efa45ac0bb9c1de3400fb3e154d24529f`.

The seven third-party DLLs embedded absolute developer PDB paths in CodeView RSDS
records. Packaging copies the files first, then replaces **only** those path bytes
with the PDB basename and zero padding. It preserves file length, machine code,
imports/exports, CodeView GUID and age. Original build DLLs are untouched. No PDB is
shipped. Microsoft's signed CRT files are never modified.

Therefore the packaged Assimp SHA-256 differs:
`74eb6a7c86a7a4cdffc52d47cc156cb9a308c79a79c5f05bfa18227c380821c8`.
The staged and extracted DLLs both recompute the exact authority signature
`fb6b52c057cb5717`. The package is not using stock Assimp 6.0.5. An input/output hash
map is retained in each run's evidence/result.json. ASCII/UTF-16 scans reject the
repository and user-profile absolute paths in all shipped files. Static path scans
are supplemented by isolated-directory CPU runs, not presented as a universal proof
of all future GUI path behavior.

## Package and commands

```text
dist/CGHomework1-Windows-x64/
  CGHomework1.exe
  [7 third-party DLLs + 3 Microsoft CRT DLLs]
  assets/                 (18 original files)
  licenses/               (17 notices/patch files)
  README-Windows.txt
  SHA256SUMS.txt
```

48 files total. SHA256SUMS.txt covers the other 47 files, deliberately excluding
itself. Full assets include all shaders, textures, GLB, authoritative anchors and
asset attribution. No diagnostic EXE is shipped, avoiding confusion with the main
program. An internal validation directory holds a separate diagnostic next to copies
of the package's exact DLLs and assets.

From the repository root in Windows PowerShell/PowerShell:

```powershell
./scripts/package_windows_release.ps1
# Optional explicit developer tool location:
./scripts/package_windows_release.ps1 -CMake C:/Qt/Tools/CMake_64/bin/cmake.exe -Python python
```

The existing configured W1 build is required. See w1_build_validation.md for first
configure and manifest installation; the Assimp overlay must remain enabled.
The wrapper locates VS2022, verifies official CRT signatures/version family, and
rebuilds Release. The Python stdlib helper creates a unique staging directory,
copies only allowlisted binaries/resources/notices, sanitizes PDB references,
checks closure and resources, runs CPU and regression gates, writes hashes, creates
a ZIP, re-extracts it, compares the entire inventory, and reruns CPU with extracted
DLLs. PATH contains only Windows/System32 for CPU subprocesses; cwd is unrelated to
the EXE/assets directory. Temporary extracted diagnostics are removed after testing.

Output publication occurs only after every technical gate passes. Earlier accepted
outputs are preserved inside the new run directory as backups. A failed invocation
prints FAILED and does not publish a new accepted ZIP; unique failed staging may
remain for diagnosis. There is no recursive deletion of user directories.
The ZIP has fixed entry timestamps/order, enabling repeatable bytes for identical
inputs. This does not promise identical compiler output after a rebuild/tool update.

Candidate ZIP:
`C:\Dev\CG-Homework1\dist\CGHomework1-Windows-x64-Release.zip`

SHA-256 (two consecutive successful packaging runs matched):
`5ce88b3e30719bf893d732812c29162906ef0853ff5bfe45155f39ee5bc91cd2`

Companion checksum: `dist/CGHomework1-Windows-x64-Release.zip.sha256`.
Latest tested evidence: `dist/w2-x916tkhv/evidence/` (local, ignored).
Independent extraction: `dist/w2-x916tkhv/extracted/CGHomework1-Windows-x64/`.

## Executed checks

| Check | Result |
| --- | --- |
| VS2022 x64 Release rebuild | BUILD PASS |
| PE architecture; recursive DLL and symbol closure | PASS, 11 shipped PEs |
| Official CRT provenance, x64, version family, signatures | PASS |
| Stock/patched Assimp identity | W1 patched input confirmed |
| Geometry | CPU TEST PASS, 28,835 vertices / 40,000 triangles / 120,000 indices |
| Signature and anchors | fb6b52c057cb5717, all 15 IDs 1–15, exit 0 |
| Original CPU regressions | CPU TEST PASS, all 18 |
| Resource inventory | PASS, all 18 SHA-256 values match source |
| ZIP CRC, independent extraction, full file hashes | PASS |
| CPU using extracted dependencies, no vcpkg PATH | CPU TEST PASS |
| Two successive packaging runs | PASS, identical ZIP SHA-256 |
| Missing DLL / missing export / x86 PE / changed resource negative gates | PASS, all 4 rejected |
| Private developer path scan | PASS after staging-only PDB path sanitization |
| Development-machine GUI | PASS, user manual confirmation (see below) |
| Extracted-package GPU GUI / Chinese paths / Windows 10 / clean machine | NOT TESTED |
| Public redistribution license eligibility | NOT CONFIRMED; user requests no release |

Protected hashes remained unchanged:
- GLB: `f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728`
- Anchors: `faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481`

Negative test command (developer environment only):

```powershell
python tests/windows_package_failures.py 'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64/dumpbin.exe'
```

## User GUI evidence and W3 handoff

The user reports manually opening `build/windows-x64/bin/Release/CGHomework1.exe`
on Windows 11 and finding no functional abnormality. Record **native GUI launch:
PASS (user confirmed)** and **scene display and tested interactions: PASS (user
confirmed)**. The user did not enumerate every tested key, so this is not evidence
that every authoring operation or edge case passed. It is not package GUI acceptance.

W3 manual steps, provided but not executed:
1. Extract the entire ZIP into a new writable folder, outside the repository.
2. Double-click the extracted root CGHomework1.exe without setting PATH.
3. Check tree, all 15 buds, growth/pause/replay/visibility, sky and ground textures.
4. Check WASD, right-drag, wheel, resize, ground double-click and keys 1/2/3, Esc.
5. Check B authoring, selection/direction controls, export and repeated export; ensure
   only anchor_candidates.txt changes and authoritative tree_anchors.txt stays intact.
6. Repeat in a Chinese/space-containing path, on Windows 10, and on a machine without
   development tools or a globally installed VC++ Runtime. Record each separately.

Remaining risks: narrow filename handling, writable authoring destination, repeated
candidate replacement, GPU/OpenGL driver support and older OS API availability.
No W3 actions, W4 report/Canvas bundle, or public binary publication were performed.
