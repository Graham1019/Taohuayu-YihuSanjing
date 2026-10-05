# Computer Graphics Homework 1

当前状态：Stage 3A。真实天空球、三种草地及双击拾取；Assimp 导入真实无叶树，使用简单棕色光照。尚无芽苞。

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
仅验证 Debug；Release 尚未验证。Windows build is designed but not verified.
GLAD 来源、生成参数和许可证见 third_party/README.md。

Stage 1C：半径 50、64×32 分段，2145 顶点、12288 索引。球体朝内，绘制时开启背面剔除并关闭深度写入，随后恢复状态绘制地面。天空 view 去掉平移，随相机移动。用户已确认天空内侧、南北极、接缝、地面、相机操作与 resize 正常；进程退出码 0。详见 docs/report_notes.md。

Stage 1D 天空图片位于 `assets/textures/sky/sky_panorama.jpg`，来源和 CC0 授权见 `assets/ATTRIBUTION.md`。每次构建由 copy_assets 复制到可执行文件旁；操作方式保持不变。Texture2D 和 stb_image 均随项目源码构建，无新增 Homebrew 包。

草地图片位于 `assets/textures/grass/grass_01.jpg`、`grass_02.jpg`、`grass_03.jpg`，均为 1K CC0 diffuse JPG；详细来源见 `assets/ATTRIBUTION.md`。三张图片在初始化时加载一次，切换只绑定已有纹理。

Stage 3A 新增 Assimp 6.0.5（本机 Homebrew 安装）；CMake 使用 `find_package(assimp CONFIG REQUIRED)` 和 `assimp::assimp`，不硬编码 include/lib 路径。缺少时使用 `brew install assimp`。
树文件位于 `assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb`，按同一 copy_assets 机制复制。模型来源和 CC0/text-to-3D 说明见 attribution。控制不变；地面拾取仍忽略树遮挡。树内嵌纹理暂不支持，使用统一树皮色。
