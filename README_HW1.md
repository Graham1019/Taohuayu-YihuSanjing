# Computer Graphics Homework 1

当前状态：Stage 1–4B 已完成；Stage 5A 的本机 macOS Release 构建、完整人工回归、性能、失败路径及异目录启动检查均已通过。Stage 5B-2 的 Windows Release 编译和资源完整性 CI 已通过；当前 5B-3A 新增 CPU 几何诊断，本机已验证，Windows 几何等待新 CI。Stage 5C/5D 尚未开始。

## 开发环境

macOS 26.5.1 / Apple Silicon，Apple clang 21.0.0，C++17。
已验证依赖：CMake 4.4.3、GLFW 3.5.1、GLM 1.0.3；项目内 GLAD v0.1.36。

## 构建与运行

在项目根目录执行。以下命令已实际配置、编译并启动程序：

```sh
/opt/homebrew/bin/cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
/opt/homebrew/bin/cmake --build build/debug --parallel
./build/debug/bin/CGHomework1
```

上述 CMake 路径是本机工具位置，不是程序运行时资源路径；CMake 已加入 PATH 时可直接使用 `cmake`。
CMake 使用 find_package 查找依赖，未硬编码 Homebrew include/lib 路径。
输出为原生 arm64 可执行文件。窗口标题为 CG Homework 1，真实全景天空球内显示草地纹理地面。
操作：W/S 沿视线前后移动，A/D 左右移动；按住右键拖动旋转；滚轮调整 FOV；ESC 关闭。
正式交互：在草地上左键双击，循环切换三种纹理；单击、天空或地面范围外双击不切换。
调试／直接选择键：1 / 2 / 3，仅按下边沿切换。双击阈值为 0.30 秒、8 个逻辑像素。
CMake 自动复制 assets 到可执行文件旁。请使用带相对或绝对路径的可执行文件启动命令；本阶段不支持通过 PATH 裸名称启动。修改 shader 后请重新构建以更新副本。

实际程序输出：

```text
OpenGL Vendor: Apple
OpenGL Renderer: Apple M5 Pro
OpenGL Version: 4.1 Metal - 90.5
GLSL Version: 4.10
Window size: 1280 x 720
Framebuffer size: 2560 x 1440
```

阶段 1B 的 shader 加载和程序启动成功；用户已人工确认地面透视、W/A/S/D、右键拖动及自由鼠标、滚轮、resize 比例与 ESC。Shader 缺失/编译/链接失败均实测明确报错并退出；从其他工作目录启动也能加载资源。GUI 自动化工具无法定位未打包应用，未自动截图。
Debug 和本机 macOS arm64 Release 已构建运行；详细结果见 docs/stage5a_validation.md。Windows MSVC x64 Release 编译和资源检查已在 run 39113639329 通过；Windows GUI、独立发行包和本次新 CPU 几何检查仍未验证。
GLAD 来源、生成参数和许可证见 third_party/README.md。

Stage 1C：半径 50、64×32 分段，2145 顶点、12288 索引。球体朝内，绘制时开启背面剔除并关闭深度写入，随后恢复状态绘制地面。天空 view 去掉平移，随相机移动。用户已确认天空内侧、南北极、接缝、地面、相机操作与 resize 正常；进程退出码 0。详见 docs/report_notes.md。

Stage 1D 天空图片位于 `assets/textures/sky/sky_panorama.jpg`，来源和 CC0 授权见 `assets/ATTRIBUTION.md`。每次构建由 copy_assets 复制到可执行文件旁；操作方式保持不变。Texture2D 和 stb_image 均随项目源码构建，无新增 Homebrew 包。

草地图片位于 `assets/textures/grass/grass_01.jpg`、`grass_02.jpg`、`grass_03.jpg`，均为 1K CC0 diffuse JPG；详细来源见 `assets/ATTRIBUTION.md`。三张图片在初始化时加载一次，切换只绑定已有纹理。

Stage 3A 新增 Assimp 6.0.5（本机 Homebrew 安装）；CMake 使用 `find_package(assimp CONFIG REQUIRED)` 和 `assimp::assimp`，不硬编码 include/lib 路径。缺少时使用 `brew install assimp`。
树文件位于 `assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb`，按同一 copy_assets 机制复制。模型来源和 CC0/text-to-3D 说明见 attribution。控制不变；地面拾取仍忽略树遮挡。树内嵌纹理暂不支持，使用统一树皮色。

## 枝条锚点调试

B：开关 Anchor Debug（按下边沿触发）。调试 ON 时左键单击真实树表面新增候选，暂停草地双击；OFF 时标记隐藏且草地双击恢复。右键/WASD/滚轮不变。
Q / E：当前绿色方向绕蓝色法线旋转 −10° / +10°；F：反向；[ / ]：选择前后锚点（较大的黄色十字）；Backspace：删除当前选中候选；Enter：导出候选到运行副本 `assets/config/anchor_candidates.txt`。
黄色十字是表面点、蓝箭头是法线、绿箭头是切向提示。初始绿色方向不代表正确的枝条方向，必须人工调整和多角度检查。
最终配置读取 `assets/config/tree_anchors.txt`。候选导出不会自动覆盖最终配置或源 assets；审核后将导出数据复制为源配置，再构建更新运行副本。数据格式与几何签名见 `assets/config/README.md`。

### 选点和修改点的操作流程

1. 在项目根目录构建并运行程序，按 B 开启调试。按住右键转动视角，用 WASD / 滚轮靠近清晰枝条；不要把草地或天空当作树表面。
2. 单击枝条表面新增一个候选。黄色十字表示附件位置，蓝箭头是表面法线，绿色箭头是待调整的枝条方向；新点自动成为当前点，黄色十字稍大。终端打印其 ID、三角形和局部坐标。未命中不创建点。
3. 用 Q / E 每次旋转 −10° / +10°，使绿色箭头沿该枝条朝外端；若朝向相反，按 F。初始箭头只是提示，不能跳过检查。
4. 重复选点，覆盖左右不同枝条、不同高度、中段与近枝梢，避免基部、交叉处和聚集。建议约 12 个，最终允许 8–15 个。按 Enter 时终端会打印实际 count，以此核对数量。
5. 修改已有点：用 [ / ] 循环选择，核对终端 ID 和较大的黄色十字，再用 Q / E / F 调整。**再次点击会新增点，不是选择或移动旧点。**
6. 要修改位置：先选中旧点，Backspace 删除，再单击新的真实表面位置，重新调整方向。删除后不能自动恢复；新点使用新 ID。此工具不支持拖拽 3D 点。
7. 从正面、侧面、相反侧和近处检查贴附、向外法线、朝枝梢的方向及邻点间距。正常深度测试会遮住背后的标记，需转动相机查看；B 关闭可检查普通场景与草地双击，再开启继续编辑。
8. 满意后在调试 ON 时按 Enter，查看导出路径和 count。数据只写入 `build/debug/bin/assets/config/anchor_candidates.txt`，**不会自动覆盖最终配置或源文件**。继续修改后必须再按 Enter，否则导出还是旧版本。未导出的修改在退出后丢失。
9. 审阅后按 ESC 关闭，在项目根目录执行以下命令固化和更新运行副本：

```sh
cp build/debug/bin/assets/config/anchor_candidates.txt assets/config/tree_anchors.txt
cmake --build build/debug --parallel
./build/debug/bin/CGHomework1
```

10. 重启后先查看 `Anchor configuration validated` 的 count，按 B 显示已保存锚点，重新核对同一位置和方向。仅 Enter 导出而没有固化为 `tree_anchors.txt` 时，重启不会自动恢复候选。

之后继续编辑会先加载最终锚点；导出仍写入候选文件，满意后重复步骤 8–10。若模型、导入标志或几何顺序变化导致 signature mismatch，停止使用旧配置并重新选点/验证，不手工跳过签名检查。

### Stage 3B 清理：输入顺序和安全导出

作者输入在 GLFW 回调中记录到同一有序队列，左键保留当时的逻辑坐标和时间，主循环按收到顺序处理。点击后 Enter 会包含新点；Enter 后点击则先导出旧集合。B 与点击也遵守同一顺序。失焦取消未消费的点击/编辑并清除未完成双击；恢复焦点后只接受新输入。
Enter 先验证数据，在候选文件同目录创建独占临时文件，完整写入、flush、close 全部成功后才 rename 替换。在当前 macOS 上已验证可安全替换已有文件。导出失败会显示路径和原因，窗口、候选、选中点和模式保留，修正路径/权限等问题后可再次 Enter。
临时文件清理仅针对本次创建的文件，不先删除旧候选；最终 `tree_anchors.txt` 始终单独保留，固化流程不变。Windows 临时文件创建/已有目的文件替换尚未实测；不支持或失败时没有删除目的文件的回退操作。

## Stage 4A 静态芽苞（历史阶段，当前已有生长动画）

G：静态芽苞 ON/OFF（默认 ON，按下边沿触发）；B 仍为原锚点调试模式。最终配置的 ID 1–15 各显示一颗静态芽。可用 B 定位，G 比较有芽／无芽；尺寸、色调和绕主轴角度仅有基于 ID 的确定性小幅变化。
静态芽使用通过签名验证的最终 `tree_anchors.txt`。作者工具持有独立工作副本；点击/调整临时候选不实时改动芽苞。候选须按既有导出、审核、手工提升与重启流程成为权威配置。Stage 4A 当时没有增长计时；当前 Stage 4B 已实现生长，仍无风动、叶或花。


## Stage 4B-1 生长播放
启动自动播放 15 芽错峰生长，约 7.374 秒动画时间后保持 Stage 4A 成熟状态。
SPACE 暂停／继续；完成后 SPACE 不改变成熟状态。R 从零重播并开始播放，在暂停或完成时也可用。G 仅改变可见性，不重置时间；隐藏时仍按播放状态推进。B 和作者工具不变。
失焦、最小化时暂停时间推进但不改变播放状态；恢复后不补算离开期间的时间。单帧最大推进 0.1 秒，因此系统卡顿可能延长实际播放耗时。生长时由稍贴近枝条的初始方向，以 smoothstep + quaternion slerp 小幅向外展开，成熟姿态和颜色保持 Stage 4A。


## macOS Release 与可选性能统计（Stage 5A）

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
./build/release/bin/CGHomework1
# 可选：前台采样 30 秒，仅输出一次帧间隔统计
./build/release/bin/CGHomework1 --performance
```

统计默认关闭，不修改 VSYNC 或动画。包含 swap/event 等待，排除失焦及零 framebuffer；不是 GPU 耗时或最大 FPS 测试。完整采样及验收清单见 [Stage 5A 验证记录](docs/stage5a_validation.md)。当前 executable 动态依赖本机 Homebrew GLFW/GLM/Assimp，不是可脱离依赖环境的独立发行包。
构建复制不会清理旧运行资源；作者导出可能留在运行目录中，最终打包必须用干净 staging 并排除候选文件。权威配置维持经验证的 15 个 ID 1–15，删除后新增的其他 ID 不能直接提升替代它们。


## Stage 5B 平台评估

Stage 5A 已提交；5B-1 评估已完成，5B-2 的固定依赖 Windows x64 Release CI 已成功执行，详见 [验证记录](docs/stage5b_validation.md)。当前 macOS arm64 executable 仍依赖 Homebrew GLFW/GLM/Assimp，executable 和三个 dylib 的最低系统标记均为 macOS 26.0；不能声称支持更早系统或无 Homebrew 的干净 Mac。
Stage 5B-2 的 Windows x64 Release 编译和资源完整性为 PASS（run 39113639329）。Stage 5B-3A 的 macOS Debug/Release CPU 诊断已通过，新增 Windows CPU 诊断尚未在新 CI 执行；Windows 几何签名、GUI、Unicode 路径和独立发行包均 NOT TESTED。尚未开始 5B-3B 打包，不提前声明跨平台交付完成。


### Windows Release CI（5B-2 已通过；5B-3A 新诊断待执行）

工作流为 `.github/workflows/windows-release.yml`，使用 windows-2022 / VS2022 / MSVC x64，固定 vcpkg commit 与 manifest：GLFW 3.5.1、GLM 1.0.3、Assimp 6.0.5。GLM 按头文件数学接口使用，所选 Windows port 强制静态链接，不要求 GLM DLL。现有 macOS 构建方式不变，未启用 vcpkg toolchain 时仍使用 Homebrew。
既有 5B-2 CI 已完成安装依赖、configure、Release build、核对 x64 PE 和复制资源，并上传构建产物/日志，生成 `build/windows-x64/bin/Release/CGHomework1.exe`。具体命令和固定 SHA 见 [Stage 5B 记录](docs/stage5b_validation.md)。新增的 5B-3A 工作流将在提交推送后运行 CPU 诊断，实际计算 Assimp 导入几何签名；它不启动 OpenGL。构建产物不是已验收发行包；Windows GUI、几何签名、Unicode 路径和 DLL 独立分发仍未验证。


## CPU 几何兼容诊断（5B-3A）

`CGHomework1GeometryCheck` 不创建窗口或 OpenGL 对象，与 GUI 共用 CPU Assimp 导入、原有 FNV-1a 几何签名和锚点求值。构建后执行：

```sh
./build/debug/bin/CGHomework1GeometryCheck
./build/release/bin/CGHomework1GeometryCheck
```

默认读取可执行文件旁的 assets；输出 Assimp 版本、统计、AABB、计算签名、15 个锚点和退出状态。预期签名为 `fb6b52c057cb5717`；不匹配直接失败，不重写配置。也支持两个显式路径参数：`CGHomework1GeometryCheck model.glb anchors.txt`；显式模式不解析 argv[0]，从其他目录经 PATH 调用时可传入两个绝对资源路径。默认无参数模式仍要求带路径启动，不承诺 PATH 裸名称支持。
临时副本失败测试：`python3 tests/geometry_check_failures.py build/debug/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt`。
Windows CI 将构建并真实执行该诊断；新 workflow 尚未提交运行，不能将既有编译 PASS 当作几何 PASS。当前未开始依赖打包或 ZIP 生成；详见 `docs/stage5b_validation.md`。
