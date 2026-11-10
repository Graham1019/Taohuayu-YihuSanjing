# M3 验证记录

2026-11-10，macOS Apple Silicon。基线 `00035ebdb0cb26d439fe3045c656d1e21863ecda`，分支 `feat/hw2-m3-procedural-blossoms`。本地初始工作区干净；main未修改。祖先链：main 9df95ee → M0 9af3604 → M1 bbf251a → M2 00035eb。Git fetch 遇到 github.com:443 网络超时；通过 GitHub API 独立确认远端 M2 SHA 与本地一致。PR #1/#2/#3 均 OPEN，依次基于 main / M0 / M1。

## 自动验证

实际执行 Debug 与 Release 配置、构建，以及各配置 CTest：TerrainCheck、MaterialCheck、FlowerCheck 均 PASS（3/3）。新增检查用异常报告而非 assert，Release 不会跳过。首次 FlowerCheck 发现花瓣 UV 超界，修正归一化后重新通过。

FlowerCheck 实际覆盖：五瓣、257顶点/480三角形的花瓣拓扑、所有属性有限、单位法线、UV范围、索引范围、面积和法线方向；基部原点、真实缺口；24根花丝和花药中心连接；短花梗、花托、五花萼；披针形长宽比、20个以上真实边缘极值、中脉抬升；相同seed全部顶点/法线/UV/索引一致，不同seed花丝受控变化；非法分段/数量/姿态/树矩阵被拒绝；15权威锚点有效姿态，非均匀树缩放、平移跟随，三个开放角度下枢轴固定和矩阵有效。

Debug/Release HW1 GeometryCheck 均 PASS，15 anchors / IDs 1–15，几何签名 fb6b52c057cb5717。两配置各运行 geometry_check_failures.py，18/18路径 PASS。没有改动原检查规则。最终构建无新增编译警告；早期重复链接 cg_geometry 警告已消除。

复现：

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel 8
ctest --test-dir build/debug --output-on-failure
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 8
ctest --test-dir build/release --output-on-failure
build/debug/bin/CGHomework1GeometryCheck
build/release/bin/CGHomework1GeometryCheck
python3 tests/geometry_check_failures.py build/debug/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
python3 tests/geometry_check_failures.py build/release/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
```

## GUI 与图像证据

Release 在真实 macOS OpenGL 窗口实际运行并编译 GLSL；2560×1440 framebuffer。通过 glReadPixels 实际导出 PPM，再由 macOS sips 无内容改动转 PNG。图片保存在仓库旁 `../M3-evidence/`，不把临时截图缓存提交到 Git。

- m3-front.png：五瓣、粉色梯度、花丝、花药清晰。初次图发现下缘枝条穿插，花梗由0.055调整为0.08后该处消失。
- m3-side.png：三维弯曲、花丝厚度、短花梗连续连接枝条可见。
- m3-leaf.png：叶尖、真实锯齿、中脉、花瓣背面及绿色花萼可见；叶根部分被枝条遮挡。
- m3-scene.png：整棵树、15锚点花叶分布与丘陵/天空同框，兼作全树和完整场景证据。

用户针对 P切换、H/G/SPACE/R、B占位、数字键/草地双击、相机、ESC 清单回复：**“已检查，无异常”**。交互回归 PASS 基于该用户确认，非 CPU 测试推断。自动取景图没有替代用户交互验收。Debug 构建/CPU PASS；Debug GUI 曾因沙箱窗口服务连接挂起，已终止，不将其记为 Debug GUI PASS。Release 非沙箱窗口正常退出。

## 资产保护

SHA-256：
- Tree GLB：`f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728`
- Anchors：`faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481`
- 导入几何签名：`fb6b52c057cb5717`

权威文件、Assimp参数、HeightField/TerrainMesh、M2 shader、BudAnimation、Windows workflow和依赖均未修改。M3只提交新模块、花叶shader、CMake、main集成、CPU测试和文档；不提交build或截图缓存。Git提交/PR见最终交付，PR base为M2；不合并，不进入M4。

## 性能与局限

Release，VSYNC=1，固定完整场景机位：3515 frames / 30.009 active seconds / 8.537 ms mean / 8.264 ms median / 14.164 ms p95 / 117.133 FPS，complete=yes。含 swap/event/VSYNC 和一次截图读取，非 GPU-only；与M2的87.338 FPS机位和采样条件不同，不宣称性能提升。最初32秒墙钟采样因失焦仅27.906活动秒，complete=no，未将该样本当作30秒结果。

花叶135 draw calls，替换15个芽苞draw，场景约138次（无debug markers）。PerformanceStats原有“mature normal scene reference 18 draws”仅描述原芽苞场景，不是花叶预览的计数。五份共享网格初始化上传，花丝/花药分别合并；没有逐帧顶点生成或上传。姿态每帧重新求值以跟随treeModel，M5可缓存/实例化。

已知外形局限：15朵视觉较稀疏；近景边缘有低多边形感，暗面颜色偏灰；局部枝条遮挡叶根，未做全树碰撞证明。当前五瓣与24花蕊可辨，不是平面广告牌。M4前可改善花萼曲率与瓣间过渡，并评估收拢碰撞；未实现时间线、风、树林、粒子或Windows发行。
