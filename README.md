# CG Homework 2 · 程序化桃花林

在 macOS 上运行交互式 OpenGL 场景。启动后六棵树的芽苞自动生长；按 **B** 观察桃花依次开放，成熟后可见轻风与落瓣。M6 已整理算法初稿、真实渲染图版和独立性能样本。[算法报告](docs/hw2/report.md) · [证据索引与复拍命令](docs/hw2/evidence_index.md) · [验收记录](docs/hw2/m6_validation.md)

| 阶段 | 场景实现 |
|---|---|
| M1 | 确定性丘陵、平缓种植区、与渲染三角形一致的高度查询及射线拾取 |
| M2 | 高度与坡度控制三层材质混合；草地基础层可切换 |
| M3 | 五瓣桃花、花梗、花蕊和锯齿叶片按程序生成，以三角形锚点附着 |
| M4 | 15 个权威锚点错峰开花，支持暂停、重置和成熟预览 |
| M5 | 每树 15 朵原花加 60 朵派生花，六树共 450 花；加入风和落瓣 |
| M5.2 | 辅助枝条沿三次 Bézier 曲线收细，通过运输截面和末端切向对齐花梗 |

## macOS 构建、运行与检查

需要 CMake ≥3.20、C++17、OpenGL 3.3 Core、GLFW、GLM 和 Assimp。GLAD 与 stb_image 随仓库提供。从仓库根目录执行：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
build/bin/CGHomework2
ctest --test-dir build --output-on-failure
build/bin/CGHomework1GeometryCheck
python3 tests/geometry_check_failures.py build/bin/CGHomework1GeometryCheck assets/models/tree/*.glb assets/config/tree_anchors.txt
```

Debug 可将配置改为 Debug，使用独立目录 build/debug。资源随构建复制到 bin/assets，程序按可执行文件位置查找。Windows 依赖与打包由独立分支处理；M7 发行另行安排。[资产来源](assets/ATTRIBUTION.md) · [HW1 历史说明](README_HW1.md)

## 操作

| 输入 | 普通 GUI 中的行为 |
|---|---|
| B | Idle 或 Finished 时从零开花；进行中或暂停中重复按键不会重启 |
| SPACE | 开花中暂停或恢复开花；其余状态控制芽苞生长暂停 |
| R | 重置芽苞生长和开花控制器，退出成熟预览；再按 B 启动新一轮 |
| P | 切换成熟预览。显示成熟花叶，冻结真实开花时间，隐藏芽苞与粒子；退出后回到原进度 |
| T | 切换树林与仅主树显示 |
| G | 切换尚未交接的原芽苞显示，涵盖背景树 |
| H | 切换主树锚点作者模式及调试标记 |
| K / L | 分别切换花叶风摆、落瓣模拟与显示 |
| 1 / 2 / 3 | 选择 Leafy / Sparse / Withered Grass 基础层 |
| 左键 | 普通模式双击地形命中后循环纹理；作者模式单击主树表面添加候选 |
| [ / ] | 作者模式选择上一个 / 下一个候选 |
| Q / E / F | 作者模式将枝向旋转 −10° / +10° / 反向 |
| Backspace / Enter | 作者模式删除所选候选 / 导出到 bin/assets/config/anchor_candidates.txt |
| W / S / A / D | 相机前进 / 后退 / 左移 / 右移 |
| 右键拖动 / 滚轮 | 调整相机方向 / 视场角 |
| Esc | 退出 |

作者工具编辑内存副本。运行时附着仍取权威文件 tree_anchors.txt。普通 GUI 失焦时冻结动画推进，恢复时丢弃离开期间的时间差。

## 抓取阶段图与测量

```sh
build/bin/CGHomework2 --single-tree --no-ambient --m3-view twig --m4-autostart --m51-evidence --m4-captures build/evidence/twig --m3-seconds 14
build/bin/CGHomework2 --m3-view forest --no-ambient --performance --m3-seconds 40
```

第一条写出六张 framebuffer PPM；第二条须保持窗口焦点，以日志中的活动秒数及 complete=yes 判定完成。[完整同机位纹理与视频复现条件](docs/hw2/evidence_index.md)
