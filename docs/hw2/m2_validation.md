# M2 验证记录

2026-11-09，macOS Apple Silicon / Apple M5 Pro。实际仓库工作区开始时干净，分支 feat/hw2-m1-terrain，HEAD=bbf251a1501de384d268292582b56be02c383c43。fetch 后远端 M1 和 main 未变；从该提交新建 feat/hw2-m2-terrain-materials。PR base 为 feat/hw2-m1-terrain，不修改 main 或历史。

## 自动验证 PASS

实际执行以下命令，Debug / Release 均成功，构建输出没有 warning/error：

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
ctest --test-dir build/debug --output-on-failure
ctest --test-dir build/release --output-on-failure
build/debug/bin/CGHomework1GeometryCheck
build/release/bin/CGHomework1GeometryCheck
python3 tests/geometry_check_failures.py build/debug/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
python3 tests/geometry_check_failures.py build/release/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
```

CTest 每配置 2/2 PASS：原 M1 TerrainCheck 未删改；MaterialCheck 对 Shader 原文函数检查非负、和约 1、有限极端高度／水平坡面、确定性、所有 smoothstep 阈值附近连续性、密集输入采样、M1 全部顶点与种植区基础层占比。显式异常保证 Release 不会因 NDEBUG 跳过断言。CPU GLM 测试不保证 GPU 浮点位级一致；真实驱动编译由 Release 启动验证。

HW1 GeometryCheck 两配置 PASS，signature=fb6b52c057cb5717；15 anchors，IDs 1–15。每配置 18 项失败路径回归 PASS。

## Release GUI 用户人工验收 PASS

实际启动 `./build/release/bin/CGHomework2 --performance`。OpenGL 4.1 Metal - 90.5、GLSL 4.10，GLSL 330 shader 实际编译链接成功。初始窗口 1280×720 / framebuffer 2560×1440。三张草地与天空加载完成，树、15 锚点及芽苞动画初始化成功。

本轮向用户提供完整清单：丘陵光照／柔和材质、平缓种植区、天空、树与15芽苞、1/2/3及草地双击、G/SPACE/R、H/B、相机移动与resize、ESC退出。用户明确回复：**“全部正常，已按 ESC 退出”**。以上视觉／操作 PASS 基于用户本轮人工确认，不是由 CPU 测试推断。日志包含 resize、地形双击命中、动画完成；最终 Window closed. GLFW terminated.，进程 exit=0。人工验收后没有改动渲染代码。

截图工具尝试直接访问该原生程序路径，返回 Invalid app，无法自动取得实际渲染截图；没有伪造截图，也未以示意图代替。截图待办：用户补充 (1) 树和15芽苞与种植区全景；(2) 向光／背光丘陵和高处稀疏材质；(3) 同机位草地1/2/3对照；(4) 旋转或resize后的天空地平线。截图材料仍未完成。

Debug GUI、作者 Q/E/F/[/]/Enter 专项未重测；Windows 和跨系统发行不在此次验证范围，未修改工作流。

## 性能和视觉局限

30.010 活动秒、2621 帧：平均 11.450ms、中位 11.009ms、p95 17.069ms、平均 87.338FPS，complete=yes。含 swap/event/VSYNC，不是 GPU-only 或最大吞吐量，没有同条件 M1 对照，因此不声称性能提升。

用户没有报告视觉缺陷。仍存在有限地形边界、重复纹理、极陡坡 XZ UV 拉伸及无投影阴影的设计局限；相机可穿地。没有增加雾、LOD、PBR 或新资产。资源生命周期与纹理状态恢复经代码检查，没有运行 GPU 泄漏分析器。

## 资产保护与提交检查

SHA-256 与 M1 完全一致：
- Tree GLB：`f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728`
- Anchors：`faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481`
- 几何签名：`fb6b52c057cb5717`

检查完整 diff、git diff --check；受保护资产、HeightField、TerrainMesh、Assimp 导入和签名源码、Windows workflow 与依赖未修改。构建产物、生成测试头文件和日志位于忽略目录，不提交。只创建 M2 PR，不合并；提交和 PR 标识以 Git 历史和交付回复为准。M2 后停止，M3 未开始。
