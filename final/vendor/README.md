# 离线依赖与运行资产

构建要求为 C++17、CMake 3.20 以上和平台 OpenGL 开发环境。本轮 Windows x64 Release 从 macOS 用 LLVM-MinGW 20261215 UCRT 静态链接。工程保留 MSVC v143 的 x64、Release、静态运行库 /MT 构建入口。macOS 目标为 Apple Clang arm64。二者静态构建 GLFW 与 GLAD，GLM 和 stb_image 以头文件编译。最终目标不走 vcpkg，无需指定 triplet、baseline 或 overlay。旧版 vcpkg 配置与 Assimp 只用于还原 HW2。

| 包 | 版本和来源 | 随包内容 | SHA-256 |
|---|---|---|---|
| GLFW | [3.5.1](https://github.com/glfw/glfw/archive/refs/tags/3.5.1.tar.gz) | glfw-3.5.1.tar.gz，含 LICENSE.md | 5234f4f29473e9a06bc7847d8371858dd135d38466eeeaa652fdc9f8f9ff0c20 |
| GLM | [1.0.3](https://github.com/g-truc/glm/archive/refs/tags/1.0.3.tar.gz) | glm-1.0.3.tar.gz，含 copying.txt | 6775e47231a446fd086d660ecc18bcd076531cfedd912fbd66e576b118607001 |

- [GLAD 0.1.36 和 stb_image 2.30](../../third_party/README.md) 的源码、生成参数、固定提交和许可证位于 third_party。
- [四张 CC0 纹理](../../assets/ATTRIBUTION.md) 沿用 HW2。该历史清单还记载旧 GLB，最终程序不读它。实际运行的 57 个文件以 [SHA-256 清单](../assets.json) 为准。[创作目录](../catalog.json) 还逐组列出了程序几何、合成声音与环境参数的来源。
- 窗口文字来自 [Noto Sans SC 可变字体](https://raw.githubusercontent.com/google/fonts/main/ofl/notosanssc/NotoSansSC%5Bwght%5D.ttf)，源文件 SHA-256 为 a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da。Pillow 13.0.0 离线烘焙 52 像素、字重 520 的界面子集，输出 type.png、type.txt，附 [OFL 原文](../assets/OFL-NotoSansSC.txt)。仅重新烘焙文字时需要源字体。三字石刻采用项目独立绘制的向量轮廓。
- [石刻生成](../docs/stone.md) 仅供离线重建。Python 3.12.16、NumPy 2.3.5、SciPy 1.16.3、Pillow 13.0.0。常规构建直接使用已生成的网格。
- 迎薰阁东檐采用 [朱雀仿宋 v0.212](https://github.com/TrionesType/zhuque/releases/tag/v0.212)，原版 ZhuqueFangsong-Regular.ttf 的 SHA-256 为 558c62730844fe54ba220146ed62f859d4e2880188d92d985f8921c6e3743bc4。仅使用三个字的轮廓，运行时和从 Blender 重导均无需安装字体。附 [SIL OFL 1.1](../assets/OFL-Zhuque.txt)。
- 其余西湖匾额与钟铭使用 [霞鹜文楷 Medium](https://github.com/lxgw/LxgwWenKai)，字体文件的 SHA-256 为 f4b8a34d1f838fe411540cb7c97b1c384ac9738a876c4104500bc42508b2312a。[烘焙脚本](../tools/plaques.py) 从仓库根目录运行，参数为字体文件路径。附 [SIL OFL](../assets/OFL-WenKai.txt)。
- [西湖地形与月面数据](../assets/WestLake-credits.md) 分列 OpenStreetMap 贡献者、Copernicus DEM、NASA 与 LROC 的来源和使用范围。地形提取、调整及可再生成的中间数据见 [地理数据说明](../westlake/geo/README.md)。照片只用于观察、造型和实机对比，游戏运行不读取用户相册。
- [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) 的工具链归档 `llvm-mingw-20261215-ucrt-macos-universal.tar.xz` 校验值为 b4351e7d29b9b0a706802a29e9006b0c617e06608d8d781d521d463c783bf46c，附 [运行库声明](llvm-mingw)。二进制包不带编译器。应用图标见 [矢量原稿](../app/Emblem.svg)，[打包脚本](../app/emblem.cjs) 使用 Node.js 和 sharp。
- Windows 运行依赖系统 OpenGL 和显卡厂商驱动。无需编译器、网络、Python 或单独安装字体。AudioQueue 与 waveOut 播放同一组合成音源。虚拟平台的软件绘制组件仅用于测试，正式包不含替换系统 OpenGL 的 DLL。
