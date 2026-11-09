# Computer Graphics Homework 2

当前 Milestone：**M2 — Terrain Materials, Lighting & Sky Integration**。
继承 [CG-Homework1](https://github.com/Graham1019/CG-Homework1) main `9df95ee153e00e93e3a2782836ef9a90ddd06a1a`，在 `feat/hw2-m2-terrain-materials` 继承 M1 开发，不合并 main。
原始 README 逐字节保留在 [HW1 历史说明](README_HW1.md)，其中旧程序名、B 键及阶段状态仅适用于历史版本。

## 已实现与边界

保留天空球、三种草地纹理和双击切换、树木模型、15 个权威枝条锚点、芽苞错峰自动生长、相机和锚点作者工具。
M0 仅迁移工程身份、预留输入、冻结资产并执行回归。**B 只是未来开花接口，目前没有实现 HW2 开花要求。**
M1 已实现程序化丘陵、平缓种植区、真实地形高度查询和双击拾取；算法见 [M1 设计](docs/hw2/m1_terrain_design.md)，验收见 [M1 验证](docs/hw2/m1_validation.md)。桃花、树叶、开花状态机、树林、风场、粒子和独立发行包尚未实现。

M2 增加高度／坡度平滑材质混合和与树木同方向的 Lambert 光照。1/2/3 与草地双击选择**基础草地层**；种植区完整显示选中纹理，高山和陡坡逐渐过渡为固定的丘陵植被与稀疏草土层。天空沿用原全景球。见 [M2 设计](docs/hw2/m2_material_lighting_design.md) 与 [M2 验证](docs/hw2/m2_validation.md)。

## 依赖与构建

CMake >= 3.20，C++17，OpenGL 3.3 Core / GLSL 330 Core；GLFW 3.5.1、GLM 1.0.3、Assimp 6.0.5；GLAD v0.1.36 与 stb_image 随源码提供。
macOS 使用已安装的依赖，通过 CMake find_package 查找；M0 不安装或升级依赖。Windows 使用 vcpkg.json 的固定 baseline/overrides。

在仓库根目录执行（CMake 须在 PATH）：

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel
./build/debug/bin/CGHomework2
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
./build/release/bin/CGHomework2
```

窗口标题为 `CG Homework 2`。可加 `--performance` 采样活动窗口帧间隔。
程序通过带路径的 argv[0] 定位相邻 assets；支持从其他工作目录用绝对路径启动，不支持 PATH 裸名称启动。当前依赖本机 Homebrew 动态库，不是独立发行包。

CPU 诊断保留原名，无需图形上下文：

```sh
./build/debug/bin/CGHomework1GeometryCheck
./build/release/bin/CGHomework1GeometryCheck
python3 tests/geometry_check_failures.py build/debug/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
```

Release 回归将命令中的 `build/debug` 替换为 `build/release`。完整命令和结果见 [M0 验证](docs/hw2/m0_validation.md)。

## 控制

| 输入 | 行为 |
|---|---|
| B | 按下时输出 Bloom animation is not implemented in M0，不切换调试、不启动开花 |
| H | Anchor Debug 开关；与点击/编辑保留同一有序事件队列 |
| G | 芽苞显示开关，不重置时间 |
| SPACE / R | 暂停或继续 / 从零重播原有芽苞生长 |
| Q / E / F | 调试中旋转方向 −10° / +10° / 反向 |
| [ / ] | 调试中选择前后锚点 |
| Backspace | 删除当前工作副本候选 |
| Enter | 导出候选到运行目录 assets/config/anchor_candidates.txt |
| 左键 | 调试中拾取树表面；普通模式草地双击循环纹理 |
| 1 / 2 / 3 | 直接选择草地纹理 |
| W / A / S / D | 相机移动 |
| 右键拖动 / 滚轮 | 相机旋转 / FOV |
| ESC | 退出 |

B/H/G/SPACE/R 和作者编辑仅处理 GLFW_PRESS，不处理 GLFW_REPEAT。
启动后仍自动播放原有 15 芽错峰生长；失焦、最小化时停止推进，恢复不追赶离开时间。
作者工具只修改内存工作副本和候选导出；**不要用候选覆盖权威 tree_anchors.txt**。详细历史作者操作见 README_HW1.md，但当前调试键已改为 H。

## 资源及平台状态

`assets/shaders/` 保存原始 shaders，`textures/` 保存天空与草地，`models/tree/` 保存原 GLB，`config/tree_anchors.txt` 保存权威 15 锚点。来源见 [素材说明](assets/ATTRIBUTION.md)。每次构建复制 assets 到两个 executable 共用的 bin/assets（Windows 为 bin/Release/assets）；不会清理旧候选，打包应使用干净 staging。

M2 macOS Debug/Release 构建、CPU 回归、Release GUI 用户人工验收通过；截图待补，具体证据见 M2 验证文档。Windows M0 CI 提交前 NOT RUN；本地 YAML 解析通过不代表 MSVC 或 Windows GUI 通过。CI 路径更新为 `build/windows-x64/bin/Release/CGHomework2.exe`，诊断仍为 `CGHomework1GeometryCheck.exe`。Windows GUI、Unicode 路径和独立依赖闭包尚待验证。CI 实时结果以 PR Checks 为准。

## 文档索引

- [M0 基线与工程边界](docs/hw2/m0_baseline.md)
- [M0 验证与人工步骤](docs/hw2/m0_validation.md)
- [M0–M7 路线图](docs/hw2/roadmap.md)
- [HW1 原始 README](README_HW1.md)
- [历史 macOS 验证](docs/stage5a_validation.md)、[历史 Windows 验证](docs/stage5b_validation.md)
- [历史打包边界](docs/release_packaging.md)、[锚点格式](assets/config/README.md)
