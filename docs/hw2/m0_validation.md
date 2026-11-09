# M0 实际验证记录

日期：2026-11-09（Asia/Shanghai）。基线与环境见 [m0_baseline.md](m0_baseline.md)。

## 构建和 CPU 回归：PASS

实际在新克隆根目录执行：

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
cmake --build build/debug --target CGHomework1GeometryCheck --parallel
./build/debug/bin/CGHomework1GeometryCheck
./build/release/bin/CGHomework1GeometryCheck
```

两种全新配置均构建成功，GUI 为 bin/CGHomework2，诊断为 bin/CGHomework1GeometryCheck。构建日志无 warning:/error:，诊断单独目标构建成功。
两次诊断 exit=0，Assimp 6.0.5，计算签名 fb6b52c057cb5717；1 mesh、28835 vertices、120000 indices、40000 triangles，锚点 count=15、IDs 1–15。
`otool -L build/release/bin/CGHomework1GeometryCheck` 确认直接依赖 GLM/Assimp/系统库，没有 GLFW/OpenGL。

以下矩阵实际全部执行（每种配置各普通 Python 和 -O）：

```sh
for config in debug release; do
  python3 tests/geometry_check_failures.py build/$config/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
  python3 -O tests/geometry_check_failures.py build/$config/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
done
```

四组各 18 用例 PASS：合法输入、默认模式、异目录 PATH+显式绝对资源路径、两种错误参数数量、缺失/非法 GLB、缺失配置、非法 schema/条目、header 签名、mesh/triangle 越界、重心权重、锚点数量/ID集合/重复ID、实际修改临时 GLB 几何的签名错误。成功 exit=0，预期失败 exit=1；临时测试输入已清理，原测试脚本未修改。
本机原始日志位于临时目录，文件前缀 cghw2-，包含 debug/release 的 configure、build、geometry、tests、tests-optimized；这些不是长期发布产物，不提交包含本机路径的原始日志。

## 资源与静态检查：PASS

修改前后 `shasum -a 256 assets/models/tree/*.glb assets/config/tree_anchors.txt` 与基线表完全匹配。
Python 逐字节比较 source assets 与 Debug/Release bin/assets：两组各 18 文件一致，shader 和纹理完整。正式锚点没有被候选导出覆盖。
README_HW1.md 与基线 README 的 git blob 逐字节一致。历史内容里的旧命令和路径只作为存档；新 README 使用当前目标及可移植命令。
审查 diff：源码只修改 main.cpp 的标题、B 提示、H 映射；所有其余图形/导入/作者代码及 assets 未变。
JSON 解析和固定 baseline/dependencies/overrides 比较通过；Ruby YAML.safe_load 解析工作流通过。
Windows workflow 仅三处名称替换：GUI exe、两个 artifact 名；所有 PowerShell 控制逻辑、退出码判断、资源 hash、CPU 目标和输出目录保持不变。
`git diff --check` 通过；没有新增构建文件、缓存、候选或硬编码本机源码路径。

## Release GUI：PASS（本次用户人工确认）

从非项目 cwd（系统临时目录）用绝对路径启动 build/release/bin/CGHomework2。
首次沙箱启动出现系统 XPC/LaunchServices 连接错误，未得到 OpenGL 初始化；该任务进程已终止。随后使用已获准的非沙箱执行启动成功。
实际日志：Apple / Apple M5 Pro / OpenGL 4.1 Metal - 90.5 / GLSL 4.10；1280×720 window、2560×1440 framebuffer；天空与三草地纹理加载、树导入、15 anchors、15 buds、7.37399 秒生长日程初始化成功。
UI 自动化无法绑定未打包 executable（Invalid app），因此没有自动视觉截图。
用户先确认“CGHW2窗口渲染正常”，随后对以下清单回答“全部正常，已按 ESC 退出”：

- 天空、草地、树与 15 芽渲染、枝条贴附、错峰生长。
- H 切换 Anchor Debug；B 仅未实现提示、不切换调试、长按不刷屏。
- G/SPACE/R；WASD、右键旋转、滚轮 FOV。
- 草地双击切换、窗口缩放、ESC 退出。

程序真实退出码 0，日志末尾 Window closed. GLFW terminated.；日志记录 resize 和交互事件。此 PASS 基于本轮 Release 的用户人工确认，不以 CPU 测试替代。
窗口标题源码为 CG Homework 2，渲染窗口已人工确认；没有自动读取标题栏。
未观察到项目资源加载或已有 OpenGL 检查报错；系统 TSM/IMK 消息存在，未导致功能失败。不声称使用了全帧 OpenGL 错误追踪器。

## 仍待检查

| 项目 | 状态 |
|---|---|
| Windows M0 MSVC / CPU CI | 提交前 NOT RUN；推送 PR 后以 Checks 的实际结果为准 |
| Windows GUI / Unicode / 作者导出 | NOT TESTED |
| 本机 PowerShell 执行、actionlint | NOT TESTED（工具未安装）；仅 YAML 解析及差异审查 |
| macOS Debug GUI | NOT TESTED；本次人工验收使用 Release |
| Q/E/F、[/]、Enter 作者工具专项重测 | NOT TESTED；实现逐字节未变，未覆盖权威配置 |
| 独立发行、干净机器、DLL/dylib 闭包 | NOT TESTED，留 M7 |

补验作者工具：H 开启后选点或使用现有工作副本，[/] 切换，Q/E/F 观察方向；Enter 仅写 anchor_candidates.txt，核对正式 tree_anchors.txt 哈希不变；不提升候选、不覆盖源文件。Windows 应重复本页全部场景/交互清单，并检查 Unicode 路径、导出失败保留数据和依赖闭包。
M0 本地工程、资产保护及回归已完成；Windows 结果和上述专项不得标 PASS。M1 开始前保留本记录，跟进 PR CI；不在本任务实施 M1。
