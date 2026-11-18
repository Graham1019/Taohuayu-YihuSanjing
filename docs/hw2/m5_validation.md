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

# M5.1 修订验证（2026-11-12）

继续同一M5工作树、分支及PR #8，修订基线c34810e。原HW1目录无文件变更；PR保持Draft。Windows CI已知Assimp问题未尝试绕过。

## 实现及自动检查

Debug/Release各7/7 CTest通过，两配置HW1有效GeometryCheck和18项失败路径全部通过，原测试未删减。GLB/anchors哈希及fb6b52c057cb5717签名同上。没有修改基础花叶网格、FlowerAnimation/BudAnimation、HeightField/TerrainMesh、地形shader、粒子模型、Windows/vcpkg/发行链路。

ForestCheck新增：实际模型树冠确定性候选yaw、投影宽度、位置/缩放不变、主树矩阵不变、原花ID/附着点的背景变换一致性、全时间序列的芽苞mask与flowerVisible互斥、暂停/重置/active=false冻结语义。CPU检查验证变换及可见性数学，不能代替真实芽苞网格视觉检查或P键事件。ClusterCheck新增实际6单位主树的最小间距、每个修正枝条末端环中心与tip一致；原60派生ID/花梗连续测试保留。最小派生相关花心距0.293193。

背景树冠投影宽度（世界单位，统一展示右轴）：

| Tree ID | 原宽度 | 修订宽度 |
|---|---:|---:|
| 0 | 4.893 | 4.893 |
| 1 | 1.889 | 4.331 |
| 2 | 1.691 | 4.715 |
| 3 | 1.353 | 5.024 |
| 4 | 3.337 | 5.395 |
| 5 | 4.657 | 5.004 |

## 构图和证据

旧全景eye=(29,17,38)、target=(0,3,-12)。新forest约eye=(18.78,9.65,19.83)、target=(5.11,3.88,-16.16)；新hero约eye=(6.68,6.87,15.33)、target=(-2.59,2.97,-9.06)。位置随实际包围盒/窗口宽高比计算，数值仅为16:9参考。截图预设固定45°FOV，防止滚轮污染拟合结果；普通GUI不锁相机/FOV，原M4近景参数不改。hero保留丘陵/天空并突出前景三树，外围树可部分出画，主树后方仍有投影重叠。

真实glReadPixels证据保存在忽略目录M5-evidence/m51/：

1. before.ppm：原c34810e、旧森林机位。
2. after-same.png：修订后同一旧机位。
3. forest.png：新六树全景。
4. hero-fixed.png：最终45°hero成熟近景。
5. cluster.png：主树修正花簇近景。
6. buds.png：开花前六树90芽苞（复用原芽苞长大后抓图）。
7. final-hero/stage-0..5.ppm：最终hero开花前、0.15/2/4/6秒及成熟。
8. final-forest/stage-0..5.ppm：最终六树全景同一组阶段。

首轮hero-final截图出现主树裁切：截图视图固定但仍使用自由相机滚轮FOV。现已将森林截图预设FOV固定45°，该轮图不作最终构图证据。另一轮accepted-hero因频繁失焦只推进约2.4秒，亦不作完整开花证据。

新增显式 --m51-evidence 仅供自动截图：允许Bud/Bloom在失焦时推进，普通GUI及原--m4-autostart单独使用的焦点行为不变。性能仍只统计active窗口，不把失焦采样混入指标。该测试开关不模拟按键，不能证明真实SPACE/P/失焦事件正确。P的代码仍通过静态预览绕过芽苞绘制，并冻结真实Bloom。

```sh
build/release/bin/CGHomework2 --m3-view forest-hero --m4-autostart --m51-evidence --m4-captures M5-evidence/m51/final-hero --m3-seconds 14
build/release/bin/CGHomework2 --m3-view forest --m51-buds --m3-capture M5-evidence/m51/buds.ppm --m3-seconds 10 --performance
```

## 性能与局限

2560×1440、VSync=1；同机位成熟预览比较使用原M5旧forest与修订后的forest-legacy。初始45°FOV，最终截图预设强制45°。由于窗口频繁失焦，本轮样本没有全部达到30活动秒，不能作为长期稳定性或性能提升结论。首轮hero曾受滚轮FOV影响，不用其数字代表最终机位。

| 样本/日志 | 活动秒 | 平均ms | P95 ms | FPS |
|---|---:|---:|---:|---:|
| M5旧机位 before-perf |18.628|8.395|13.765|119.122|
| 修订旧机位 accepted-legacy |29.360|8.336|13.947|119.961|

成熟静态仍4064 draws/4,487,988 triangles；六树90芽苞阶段104 draws/441,408 triangles。芽苞新增上限75次背景绘制；成熟后全部跳过，不增加成熟提交。没有新增GPU Mesh、buffer或逐帧网格生成。朝向/间距搜索仅初始化运行；取景拟合处理少量包围盒角点，不重建模型。性能是CPU帧间隔，非GPU计时；当前采样未见明显回退，但完整30秒同机位稳定性可在人工验收时补测。

仍有局部枝叶遮挡、原模型内在枝形问题、树冠投影重叠、坡地宽根贴合误差；近似花球间距不是全姿态碰撞求解。背景芽苞尺寸继承M4，远景较小，不为显眼而放大。75/450花数不变。

人工待验收：普通GUI的B/SPACE/R/P/T/G完整组合、旧15芽苞交接、K/L风粒子连续性、WASD/右键/滚轮、Resize、草地双击/纹理切换、H编辑、失焦/最小化恢复与ESC。本次真实渲染和自动状态检查均不冒充人工交互PASS。建议人工确认后再把PR #8标Ready；当前保持Draft，不进入M6或最终打包。

最终固定45°hero独立采样（final-hero.log，显式证据模式）：13.954活动秒，平均8.391 ms，P95 14.224 ms，119.180 FPS。短样本包含开花前/中/成熟，不能与纯成熟旧机位直接归因比较。

# M5.2 验证（2026-11-14）

基线3fb325b，同一M5工作树/分支/PR #8。API确认远程已含M5.1提交（旧PR说明的未推送提示已过时）。原工作目录不改。

Debug/Release各7/7 CTest通过；两配置HW1 GeometryCheck与18项失败路径通过。ClusterCheck新增：Bézier端点、解析末端切向与花梗轴dot>0.99999、共享环拓扑数、连续/正交/有限框架、正半径与单调收细、非退化三角形、向外法线/一致绕序、末端环中心与tip一致。已有ID、数量、seed、平移跟随、间距、动画检查保留；ForestCheck等全部旧检查保留。未改FlowerPlacement、FlowerAnimation、ForestLayout或原始几何/锚点。

额外参考验证：从git读取M5.1原生成器，在临时独立CPU诊断程序中对seed29/31/83共180花心与新版逐项比较。最大漂移2.38419e−7；组合ID、delay全部一致。诊断输出M5-evidence/m52/layout-reference.log。此参考诊断不冒充已加入CTest的固定回归fixture。

GLB SHA256 f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728；Anchors SHA256 faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481；签名fb6b52c057cb5717均不变。Windows workflow/vcpkg/纹理地形/粒子/核心调度不改。

## 真实画面

M5-evidence/m52/（忽略目录，不提交图片缓存）：before.png/after.png为同一cluster机位，关闭风/落瓣的M5.1/M5.2真实glReadPixels近景；junction.png为新增twig接头机位；tree.png为主树全景；forest.png为六树全景。PPM由sips转PNG，无生成式图像。

已观察：原两段直管的硬折线变成逐段弧形，接头处棕色枝条沿绿色花梗方向延伸，没有该接头的可见空隙；八边形和七段纵向轮廓在极近景仍可辨认。花心主体分布一致，少量派生花姿态略倾斜。枝条在投影中穿过其他花朵/叶片的局部遮挡仍存在；没有全树碰撞求解，不宣称所有姿态零穿模。材质接头仍有棕/绿颜色边界；微弯花梗和树枝截面未焊接，存在极细接缝可能性。完整动态和人工键盘验收仍待用户，不标人工PASS。

## 几何与性能

共享辅助枝条：1440→3840顶点，1920→6720三角形；单树成熟draw仍679，六树成熟draw仍4064（无落瓣/debug）。单树全场提交860638→865438三角形；六树理论4487988→4516788。仅初始化生成/上传，无逐帧mesh或buffer更新。

Release /2560×1440/VSync=1/同cluster机位/无风落瓣：M5.1 before.log活动11.672秒，平均8.337ms/P95 13.965ms/119.948FPS；M5.2首轮after.log活动2.697秒，平均8.377ms/P95 14.349ms/119.377FPS。频繁失焦造成样本不足30秒，尤其新版首轮不足三秒，不能据此保证长期稳定或声称加速。

复现：
```sh
build/release/bin/CGHomework2 --single-tree --no-ambient --m3-view cluster --m3-capture M5-evidence/m52/after.ppm --m3-seconds 35 --performance
build/release/bin/CGHomework2 --single-tree --no-ambient --m3-view twig --m3-capture M5-evidence/m52/junction.ppm --m3-seconds 3
```

保持Draft；不合并、不进入下一阶段。人工验收重点为曲线与主树根部接触、极近接缝、其他视角/开花姿态碰撞及动态稳定性。

新版补测after-repeat.log：3.134活动秒，平均8.335ms/P95 14.435ms/119.976FPS，仍因失焦为短样本；不能作为30秒稳定60FPS验收。另有bloom/stage-0..5真实六树开花阶段帧（--m51-evidence），自动路径不代表实际按键验收。

## 2026-11-18 验收更新

M5.2 已推送，PR #8 的远程 head 为 `46cb4fa0cb43bc0b5288ada772f3b747cd656e6b`。上文的待推送、待人工验收描述为当时状态。

- **用户人工验收**。用户确认本地 GUI 无异常，并认可辅助枝条曲化效果。
- **静态代码审查**。ChatGPT 已读取该提交，未发现阻塞继续开发的问题。
- **自动检查与性能**。CPU 检查见 M5.2 原记录。11.672、2.697 和 3.134 活动秒的近景样本仍为短样本。M6 的独立成熟树林测量另见 [M6 验证](m6_validation.md)。

PR #8 保持 Draft、未合并。Ready 与合并由后续审查分别决定。
