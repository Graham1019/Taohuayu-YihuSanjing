# M0 基线冻结

日期：2026-11-09（Asia/Shanghai）。

## Git 与审查

工作目录起初是一个无提交、无 remote 的空 main 仓库，没有用户文件改动。为保护该目录，在其下新建 CG-Homework1 克隆，不修改外层 .git。
实际远程克隆取得 main / origin/main / HEAD 均为 `9df95ee153e00e93e3a2782836ef9a90ddd06a1a`，与历史 SHA 一致；克隆工作区 clean，远程只有 main，没有 feat/homework2。
随后从此 HEAD 创建 `feat/homework2`。本地 main 保持原 SHA，不 reset、不直接提交 main、不合并。
已阅读任务指定源码、头文件、配置、workflow 和历史文档，清点 include/、src/、assets/、tests/；仓库没有 AGENTS.md。

## 环境、目标与依赖

本机实际：macOS 26.5.1 (25F80)、arm64、Apple clang 21.0.0、CMake 4.4.3。
已安装 GLFW 3.5.1、GLM 1.0.3、Assimp 6.0.5（brew list 输出；同时出现 API 缓存写入受限提示，没有安装或更新包）。
CMake 最低 3.20、C++17 required/extensions off，非 MSVC 为 -Wall -Wextra -Wpedantic，MSVC /W4；GUI 保留 GLFW_INCLUDE_NONE 与 Apple GL_SILENCE_DEPRECATION。
目标为 CGHomework2、CGHomework1GeometryCheck、cg_geometry、glad、copy_assets。诊断直接链接 cg_geometry，其内含 ModelGeometry、BudAnchors、CandidateExport，无 OpenGL 上下文依赖。
GLAD v0.1.36 和 stb_image 为 vendored，版本归属见 third_party/README.md。GLFW 请求 3.3 Core，GLSL 330 Core 保持不变。
vcpkg baseline `bf19794383e8fb95eba5aa553235bc8ec2271688` 和三个 overrides（上述版本，port-version 0）逐项未变。

## 继承和保护

保留 HW1 天空球、草地纹理及双击、相机、真实树木、15 枝条锚点、芽几何/渲染/自动错峰生长、作者队列/拾取/候选安全导出、性能统计和 CPU 诊断。
源资产修改前后 SHA-256 均为：

| 资产 | SHA-256 |
|---|---|
| tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb | f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728 |
| config/tree_anchors.txt | faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481 |

两配置真实 Assimp 导入得到签名 `fb6b52c057cb5717`，1 mesh / 28835 vertices / 120000 indices / 40000 triangles，15 个 IDs 1–15 全部通过求值。
未修改导入六项 flags、遍历顺序、FNV 算法、树变换、BudAnimation、BudGeometry、BudRenderer、AuthoringInput 或任一资产。
资源仍由 canonical(argv[0]).parent_path()/assets 定位；两个程序位于同一输出目录、共享相同只读资产。候选单独导出，诊断不写配置。

## 本次范围及平台能力

仅工程/GUI/window 身份更名、vcpkg 项目身份、Windows GUI 路径和 artifact 名称、H 接管调试、B 边沿提示，以及文档。
当前 macOS 构建、CPU 回归、Release 初始化和用户 GUI 验收为本次实际结果，详见 m0_validation.md。
历史 HW1 Stage5A 人工验收及 Windows run 39113639329 编译成功只按历史记录保留；不是新 M0 Windows 验收。本次提交前 Windows CI NOT RUN；Windows GUI、Unicode 和独立发行未验证。
M1–M7 的丘陵、桃花、叶、B 开花、树林/风场/粒子、发布包均未实现。

## 风险与回滚

改动面小，但 GPU 交互仍须真实验收。macOS 依赖本机 Homebrew dylib，不能称独立包；PATH 裸名称启动限制和 Windows Unicode/候选替换风险沿用历史记录。
copy_directory 不清旧资源；不能将运行目录直接当干净发布包。
通过 M0 独立提交可 revert 工程变化；历史 main 与 README_HW1.md 保持可追踪。不要通过 reset 或覆盖资产回滚用户工作。
