# 离线依赖与运行资产

构建要求为 C++17、CMake 3.20 以上和平台 OpenGL 开发环境。正式 Windows 目标使用 MSVC v143、x64、Release、静态运行库 /MT。macOS 目标为 Apple Clang arm64。二者静态构建 GLFW 与 GLAD，GLM 和 stb_image 以头文件编译。最终目标不走 vcpkg，无需指定 triplet、baseline 或 overlay。旧版 vcpkg 配置与 Assimp 只用于还原 HW2。

| 包 | 版本和来源 | 随包内容 | SHA-256 |
|---|---|---|---|
| GLFW | [3.5.1](https://github.com/glfw/glfw/archive/refs/tags/3.5.1.tar.gz) | glfw-3.5.1.tar.gz，含 LICENSE.md | 5234f4f29473e9a06bc7847d8371858dd135d38466eeeaa652fdc9f8f9ff0c20 |
| GLM | [1.0.3](https://github.com/g-truc/glm/archive/refs/tags/1.0.3.tar.gz) | glm-1.0.3.tar.gz，含 copying.txt | 6775e47231a446fd086d660ecc18bcd076531cfedd912fbd66e576b118607001 |

- [GLAD 0.1.36 和 stb_image 2.30](../../third_party/README.md) 的源码、生成参数、固定提交和许可证位于 third_party。
- [四张 CC0 纹理](../../assets/ATTRIBUTION.md) 沿用 HW2。该历史清单还记载旧 GLB，最终程序不读它。实际运行的 25 个文件以 [SHA-256 清单](../assets.json) 为准。[创作目录](../catalog.json) 还逐组列出了程序几何、合成声音与环境参数的来源。
- 窗口文字来自 [Noto Sans SC 可变字体](https://raw.githubusercontent.com/google/fonts/main/ofl/notosanssc/NotoSansSC%5Bwght%5D.ttf)，源文件 SHA-256 为 a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da。Pillow 13.0.0 离线烘焙 52 像素、字重 520 的界面子集，输出 type.png、type.txt，附 [OFL 原文](../assets/OFL-NotoSansSC.txt)。仅重新烘焙文字时需要源字体。三字石刻采用项目独立绘制的向量轮廓。
- [石刻生成](../docs/stone.md) 仅供离线重建。Python 3.12.16、NumPy 2.3.5、SciPy 1.16.3、Pillow 13.0.0。常规构建直接使用已生成的网格。
- Windows 运行依赖系统 OpenGL 和显卡厂商驱动。无需编译器、网络、Python 或单独安装字体。软件渲染测试在独立临时目录使用 Mesa 26.3.1，仅限 CI。音频采用系统 AudioQueue 或 waveOut，合成器无外部音频依赖。发行目录只放程序、assets 和四份第三方声明。
