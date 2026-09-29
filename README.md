# Computer Graphics Homework 1

当前状态：Stage 1A。仅实现 GLFW/OpenGL 窗口、深度测试、Retina viewport、ESC 退出与环境信息输出。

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
输出为原生 arm64 可执行文件。窗口标题为 CG Homework 1，背景为蓝灰色；ESC 关闭窗口。

实际程序输出：

```text
OpenGL Vendor: Apple
OpenGL Renderer: Apple M5 Pro
OpenGL Version: 4.1 Metal - 90.5
GLSL Version: 4.10
Window size: 1280 x 720
Framebuffer size: 2560 x 1440
```

用户已人工确认蓝灰色窗口实际出现，按 ESC 正常关闭。GUI 自动化工具无法定位未打包的可执行文件；未自动截图。
仅验证 Debug；Release 尚未验证。Windows build is designed but not verified.
GLAD 来源、生成参数和许可证见 third_party/README.md。
