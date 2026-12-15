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

## 本机交付记录

| 检查 | 2026-11-20 结果 |
| --- | --- |
| 打包版本 | `ba14fdba409031bd55035007426a605ed858f5b9`，assets 树 `0fad26cd97c5b03380e00697288a93f99fede1c2` |
| ZIP | 33,368,070 字节，SHA-256 `2d5e23f28477b05923839566ed9d6c175d74f4560c91b17c24ae4fa058e866c6` |
| 文件完整性 | 50 个文件解压回读完全一致，其中 20 个 assets 全部逐项与源文件匹配 |
| DLL | 11 个 AMD64 PE 的递归导入与符号均解析成功。7 个第三方 DLL 的输入与本次安装一致，3 个微软签名 CRT 为 14.44.35211.0 |
| 打包负测 | 缺 GLFW、缺导出符号、x86、资源哈希错误四项均被拒绝 |
| 外部目录 | Windows TEMP 下中文含空格路径。从独立 cwd 运行，子进程 PATH 仅 System32 与 Windows。默认资源几何诊断退出 0 |
| 实际 OpenGL | Intel RaptorLake-S Mobile Graphics Controller，OpenGL 3.3.0。天空与三种草地纹理加载成功。观察到地形、树林、树体和花叶，从 B 开花到成熟且 P 关闭时树旁出现散落花瓣；T、2、P、R 有可见响应，Esc 关闭窗口 |
| 定时图形复验 | 解压版内置捕获模式运行 15 秒，生成六张开花阶段帧，正常退出 0 |
| NOT TESTED | Windows 10、无开发工具与全局 CRT 的新机器、资源管理器双击手势、全部相机与交互组合 |

打包脚本、四项负测及定时 GUI 复验均退出 0。本机证据在 `dist/w2-vyjzdevo/evidence/`。GUI 日志为 `gui.log`、`gui-timed.log`、`gui-timed-result.txt`；后者含实际命令、cwd、PATH、退出码及回读计数，六张原始帧在 `frames/`。交互运行仅确认 Esc 关闭，独立的定时运行记录了数值退出码。打包脚本的 result.json 记录 CPU/PE 自动门槛；GUI 在其后执行。ZIP 本身及本机运行证据仅保留本地。
