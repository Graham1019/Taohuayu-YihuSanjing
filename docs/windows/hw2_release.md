# HW2 Windows x64 内部验收

2026-11-20 在 Windows 11 x64（10.0.26200）构建。基线为 `27aeabdf627900bef249009b37a33b36c0602cf3`。使用 MSVC 19.44.35229、v143 14.44.35207、SDK 10.0.26100.0、CMake 3.30.5、PowerShell 7.6.9 和 Python 3.13.1。历史 macOS 数据见 HW2 报告。

## 从干净 checkout 构建

在仓库根目录打开 PowerShell。将 `VCPKG_ROOT` 指向已 bootstrap 的 microsoft/vcpkg checkout，CMake 和 Python 使用 PATH 或完整路径。使用空的 HW2 构建目录。以下命令适用于 VS2022 x64 和 PowerShell 7。

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$v = (Resolve-Path $env:VCPKG_ROOT).Path
if ((git -C $v rev-parse HEAD) -ne 'bf19794383e8fb95eba5aa553235bc8ec2271688') { throw 'vcpkg baseline mismatch' }
$c = (Get-Command cmake).Source
$b = (New-Item -Type Directory -Force build/windows-hw2-x64).FullName
$env:VCPKG_BINARY_SOURCES = 'clear'
& "$v/vcpkg.exe" install --triplet x64-windows --host-triplet x64-windows "--x-install-root=$b/vcpkg_installed" `
    "--x-buildtrees-root=$b/bt" "--x-packages-root=$b/packages" 2>&1 | Tee-Object "$b/dependencies.log"
& $c -S . -B $b -G 'Visual Studio 17 2022' -A x64 "-DCMAKE_TOOLCHAIN_FILE=$v/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_MANIFEST_INSTALL=OFF -DVCPKG_TARGET_TRIPLET=x64-windows
& $c --build $b --config Release --parallel 6 -- /nodeReuse:false
& (Join-Path (Split-Path $c) ctest.exe) --test-dir $b -C Release --output-on-failure
$s = "$b/bin/Release"
& "$s/CGHomework1GeometryCheck.exe"
$model = (Resolve-Path assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb).Path
python tests/geometry_check_failures.py "$s/CGHomework1GeometryCheck.exe" $model (Resolve-Path assets/config/tree_anchors.txt)
./scripts/package_windows_release.ps1 -BuildDirectory $b -CMake $c
```

## 构建与运行验证

本机 vcpkg 工具版本为 2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b。依赖安装日志包含 `Applying patch deterministic-vector-math.patch`。该 overlay 为 Assimp 6.0.5 的矩阵向量运算和长度平方指定浮点舍入顺序。GLFW 3.5.1 和 GLM 1.0.3 同样来自固定清单。

Release 全目标构建退出 0。Terrain、Material、Flower、Bloom、Cluster、Forest 和 Ambient 七项 CTest 全部通过。几何诊断及 18 项回归退出 0。模型有 1 个 mesh、28835 个顶点、120000 个索引、40000 个三角形，导入签名为 `fb6b52c057cb5717`，锚点 ID 为 1–15。

原程序在中文目录读取 GLB 时 Assimp 返回 Unable to open file（退出 1）。修复后默认资源模式在同一目录退出 0。Windows 从 GetModuleFileNameW 定位 EXE；诊断接受宽字符路径参数，Assimp 和 stb_image 通过 UTF-8 接口打开 Windows 文件。构建日志、CTest、geometry、regression 和 unicode-before/after 日志保存在本机构建目录。

## 内部包与证据

脚本在 `dist/` 下生成目录、ZIP 和伴随的 SHA-256 文件。`dist/w2-*/evidence/` 保存各次 PE 检查、输入和打包 DLL 的哈希、CPU 输出及解压位置。README-Windows.txt 记录源码提交、Git assets 树和交互操作。SHA256SUMS.txt 覆盖包中其他文件。CI 上传的 Release-build 是编译产物；本地 ZIP 另经正式打包脚本校验。

解压到可写目录后双击 CGHomework2.exe。在真实开花至成熟后检查风摆与落瓣，观察落瓣前退出 P 预览。Windows 10、无全局 VC Runtime 的干净机器单独验收。
