# M5 验证记录（2026-11-11）

状态：实现及自动检查完成，Draft 待人工 GUI 验收。不是完整人工 PASS；未进入最终打包或报告排版。

## Git 和保护

本机实际工作树为 CG-Homework1，干净且位于 M4 分支/47d25ce；未发现用户描述的 CG-Homework2-M4。从指定 M4 HEAD 建立独立 CG-Homework2-M5，分支 feat/hw2-m5-forest-wind。原目录未修改文件、未切分支或重置 main。PR #7 OPEN/Ready，Base=M3；#6 OPEN/Ready，Base=M2。远程 fetch 在沙箱 DNS 失败后提升权限成功。未合并任何 PR。

GLB SHA256: f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728

Anchors SHA256: faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481

几何签名: fb6b52c057cb5717。Windows workflow、vcpkg、打包脚本、导入代码、HeightField/TerrainMesh 和地形材质逻辑不变。Terrain GPU draw 仅加统计计数。

## 分阶段证据

A：Release 5/5 CPU 检查后启动真实 OpenGL；沙箱启动遇到窗口服务错误，沙箱外运行成功。75 花；首轮同侧花间距偏小，改为 0.30 后重新编译、测试和截图。近景确认连接存在，仍有局部遮挡。没有把截图当成 B 键事件验收。

B：新增 ForestCheck 后 Release 6/6；真实六树全密度全景和 30 秒性能通过基本观察。无规则排列，地形、天空保留，未见树干重叠；部分树因原模型较薄而呈现窄侧面。根中心按高度场落地，不保证宽树根沿斜坡完全贴合。全密度性能足够，未削减默认花数。

C：AmbientCheck 后 Debug/Release 7/7。真实最终树林开花阶段截图及 t≈20秒环境帧完成。静态帧不足以证明风自然、无闪烁或所有粒子都不穿地；未录制视频，完整动态观察待人工。

## 自动检查

两配置均通过 TerrainCheck、MaterialCheck、FlowerCheck、BloomCheck、ClusterCheck、ForestCheck、AmbientCheck。原测试未删改/放宽。两配置 geometry_check_failures.py 各 18/18（含有效输入 HW1 GeometryCheck 和几何签名）。

ClusterCheck：60 派生花、15 权威锚点、组合 ID 唯一、id=0 哨兵、固定 seed 一致/换 seed 有变化、枝根接点、花梗连续、平移跟随、Idle/成熟/重置。ForestCheck：固定布局、seed 差异、主树矩阵、有效域、坡度/间距、地形高度、背景延迟/完成/重置。AmbientCheck：风确定/有界、粒子来源 ID、确定性轨迹、年龄/容量、停止发射后全部回收、非法 dt、重置、未成熟禁止发射。M4 时间表继续由原 BloomCheck 验证。

局限：CPU 测试不是全树碰撞检测；没有覆盖每个键的 GLFW 实际事件，或证明 GPU 生命周期无泄漏。GPU 资源使用 RAII，正常 Release 退出已观察；未运行内存/GPU 分析器。ForestCheck 验证中途暂停时间冻结；实际按键中途行为仍需人工确认。

## 性能

macOS Apple Silicon，Release，2560×1440 framebuffer，VSync=1，H关闭；CPU 帧间隔包括 swap/event 等待，不是 GPU-only 时间。均30活动秒，含截图读回。

| 样本 | 机位/状态 | 平均 ms | P95 ms | FPS |
|---|---|---:|---:|---:|
| M4 历史基线 | scene/开花 | 8.581 | 14.240 | 116.541 |
| M5-A 首轮 | scene/开花，75花 | 8.437 | 13.801 | 118.525 |
| M5-B 朴素共享网格 | forest/成熟预览，450花 | 8.333 | 14.146 | 119.998 |
| M5-C 最终整体 | forest/开花+风+落瓣 | 8.523 | 14.281 | 117.336 |
| M5-C 成熟后 | 同一 forest 机位 | 8.338 | 14.125 | 119.933 |

A 性能在间距修正前采集，拓扑/数量不变但不冒充最终单树重测。B/C 相同分辨率/VSync/forest机位，状态不同；不能声称性能提升。启动前/开花中短样本分别 10.681/8.554 ms，P95 16.721/14.385 ms；不是30秒完整样本。

成熟计数 450 花、450 叶，无粒子 4,064 draws/4,487,988 triangles；实测含粒子 4,073–4,087 draws、4,492,308–4,499,028 triangles。主树无粒子679 draws。共享一份树 Mesh、五种花叶 Mesh、一份枝条 Mesh；固定160粒子槽，实际约10–23片。内存峰值未测。

## 真实画面和复现

所有证据均为实际 glReadPixels；PPM 使用 sips 转 PNG，无内容重绘。以下相对于 M5 工作树，M5-evidence 已忽略，不提交缓存：

- a-scene/stage-0..5.ppm：首轮主树开花前中后。
- a-close/mature.png：首轮过密近景；a-close/cluster.png：间距修正后的花簇近景。
- b-naive/forest.png：完整树林远景。
- c-forest/stage-0..5.ppm：最终树林阶段；本轮沿用近景采样时间 0/.15/.55/1.1/1.65/完成，后续复现已修正 forest 为 0/.15/2/4/6/完成。
- c-forest/ambient.png：t≈20秒的最终环境全景。
- c-close/ambient.ppm：最终主树环境近景。
- a-scene.log、b-naive.log、c-forest.log、debug-hw1.log、release-hw1.log：原始性能/验证日志。

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 8
ctest --test-dir build/release --output-on-failure
# 默认普通 GUI；不自动开花
build/release/bin/CGHomework2
# 森林阶段 + 后期环境帧（自动测试路径调用同一控制器，非按键测试）
build/release/bin/CGHomework2 --m3-view forest --m4-autostart --m4-captures M5-evidence/recheck --m5-late-capture M5-evidence/recheck/ambient.ppm --m3-seconds 43 --performance
# 修正后的单树密度静态近景
build/release/bin/CGHomework2 --single-tree --no-ambient --m3-view cluster --m3-seconds 5
```

## 人工待办与视觉局限

- 普通启动 B、重复 B、SPACE 中途暂停/恢复、R、P进出、原15芽苞交接，以及 T/K/L。
- G/H、编辑、数字键/双击纹理、WASD/右键/滚轮、resize/失焦/最小化、ESC。
- 主树全部锚点近景；不同旋转树的窄侧面；宽根在坡地上的局部悬空/埋入；枝叶与相邻花朵局部交叠。
- 风和落瓣短视频；K/L切换、P进出、暂停恢复的连续性；粒子与树枝未做碰撞，落地只检测高度场。
- Debug GUI 未运行人工验收；Release 实际渲染已运行，但不标完整人工PASS。
- M4 对照沿用历史 docs/hw2/m4_validation.md；没有本轮重拍 M4，也尚无专门树林中景和动态视频。

设计文档中的公式及实际截图可供后续报告引用。macOS Release 可执行文件已构建，可开始人工验收；尚未制作发行包，不修改 Windows 发行链路，不开始最终报告排版。
