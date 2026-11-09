# M1 验证记录

日期：2026-11-09，macOS Apple Silicon。基线 feat/homework2，SHA `9af3604d305d7eb5a0a2ce62280206ac5b2bc8f3`。开始时仓库工作区干净；PR #1 open、未合并，head 与 M0 一致。新分支 feat/hw2-m1-terrain，不修改 main/M0。M0 历史记录见 m0_validation.md。

## 修改范围

新增 include/src 下 HeightField、TerrainMesh、Terrain；新增 tests/terrain_check.cpp。本次修改 CMakeLists.txt、main.cpp 场景集成、PerformanceStats.cpp 场景三角形参考数量、README.md 和本阶段文档。原 Ground 保留但不编译；原 Picking、Camera、Mesh、ModelGeometry、模型导入、BudAnimation、权威资产、shader、Windows workflow、vcpkg baseline/dependencies 均未修改。

## 自动验证 PASS

实际执行：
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

两种构建成功；编译日志无 warning:/error:。新 CPU 测试两种配置通过，最终一次 Debug 约 0.38s、Release 约 0.02s（整个测试，不是生成/绘制单项基准）。otool 确认 TerrainCheck 仅 GLM、C++/系统动态依赖，无 OpenGL/GLFW。

测试实际遍历全部 66049 顶点与 131072 三角形：固定种子逐样本一致、换种子变化、合法数量/索引/单位朝上法线/有限值/面积/UV、每个三角形独立重心查询和全部顶点查询、种植区高差、全网格相邻连续性、边界与越界/NaN、12 类非法配置、sample 越界、损坏索引/退化面的验证拒绝、小网格配置。拾取测试包含上/下方、角点/边缘、斜射、水平山脊命中、平行/近乎平行未命中、反向、域外和零方向。Release 检查用显式异常，不依赖会被 NDEBUG 禁用的 assert。

原 HW1 两种配置的几何诊断及每种 18 项失败路径回归均 PASS。几何签名 fb6b52c057cb5717，15 anchors，IDs 1–15，测试规则未修改。

## GUI：Release 用户人工确认 PASS

实际原生启动 build/release/bin/CGHomework2 --performance。首次沙箱启动无法连接系统 XPC/LaunchServices；原生启动成功。日志 Apple M5 Pro、OpenGL 4.1 Metal / GLSL 4.10，1280×720 window / 2560×1440 framebuffer。三草地/天空加载、15 anchors/buds 和 7.37399 秒动画初始化成功。

用户对丘陵/中心缓坡、三草地及双击切换、天空、主树和 15 芽贴附及动画、相机、H/B、G/SPACE/R、缩放与 ESC 清单回复：“全部正常，已按 ESC 退出”。进程实际 exit=0，日志末尾 Window closed. GLFW terminated.。这些结果基于人工确认，不以 CPU 结果替代视觉判断。自动截图工具返回 Invalid app，未生成实际渲染截图。

人工验收运行后补充的 GPU 上传错误检查/失败清理及性能参考数字修正已重新构建；它们不改变正常绘制路径，但最终二进制未再次执行整套人工 GUI 清单。Debug GUI、作者 Q/E/F/[/]/Enter 专项未重测。

## 性能与限制

用户验收运行仅采样 429 帧、3.727 活动秒：平均 8.687 ms、中位 8.330 ms、p95 14.728 ms、平均 115.117 FPS；complete=no，未达到 30 秒。包含 VSYNC/swap/event，不是 GPU 耗时，不足以作为稳定性能结论。未观察到需要 LOD 的具体瓶颈。此次旧日志的 53218 三角形参考值已修正为 184288（地形增加 131070），draw calls 仍约 18。

网格初始化生成和上传一次；默认 vertex 数据 2113568 字节、index 1572864 字节，总 GPU 数据约 3.52 MiB；高度数据约 258 KiB。拾取 O(131072) 仅双击运行，尚未单独测时。没有 GPU profiler 或泄漏追踪器；资源释放经代码审查。

Windows M1 CI/GUI 未验证、不作为阻塞；未改任何 Windows workflow 或依赖，不能将历史下载 504 当成本次编译结论。独立发行留 M7。无已报告视觉缺陷；草地尚无光照/多材质，镜头可穿地，有限边缘和根部体积贴合属于已知局限。

## 资产与提交检查

SHA-256 与 M0 一致：
- Tree GLB：f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728
- tree_anchors.txt：faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481

受保护源码/资产/工作流相对 M0 的 diff 为空。git diff --check 通过，构建目录由 .gitignore 排除，不提交日志、构建产物或候选锚点。PR 以 feat/homework2 为 base，只创建、不合并；最终 commit/PR 标识见 Git 记录及任务交付回复。
