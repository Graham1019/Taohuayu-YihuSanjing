# M6 验收记录 · 2026-11-18

## 版本与范围

以 PR #8 的 M5.2 精确提交 `46cb4fa0cb43bc0b5288ada772f3b747cd656e6b` 建立独立 CG-Homework2-M6 工作树，分支 feat/hw2-m6-final-validation-report，PR base 为 feat/hw2-m5-forest-wind。实际 CG-Homework1 工作树在 M4 的 47d25ce，CG-Homework2-M5 在 46cb4fa，两者开始时均干净。M6 代码提交 `05d6719b2fa73ba8bdb76f9b0ec8233c161ec106`，后续文档提交复用该可执行程序。

## 各类证据

| 类型 | 对象与结果 |
|---|---|
| 用户人工验收 | 2026-11-18，用户确认 M5.2 本地 GUI 无异常，认可曲化效果。未另行宣称逐键重测 M6 |
| 静态代码审查 | ChatGPT 已审查实际 M5.2 提交，未发现阻塞继续开发的问题 |
| 自动 CPU 验证 | M6 macOS Debug、Release 均构建成功。TerrainCheck、MaterialCheck、FlowerCheck、BloomCheck、ClusterCheck、ForestCheck、AmbientCheck 各配置 7/7；HW1 几何诊断各配置 18/18，覆盖正常输入与失败路径 |
| 实际渲染 | Release 运行 OpenGL，取得完整六阶段 twig 输出、三张同机位纹理图、独立窗口录像。全景复拍与基线原始帧 SHA-256 一致 |
| 性能 | 固定成熟树林预览独立采样达到 30 活动秒，见下表 |

## 修正与实拍核对

twig 镜头观察簇内第一朵花，属于父 ID 1。旧中间帧最晚在 1.65 秒，父花在 2.10 秒才启动，子花延迟另为 0.168872 秒。M6 用与实际绘制相同的 clusterProgress 取样，四个阈值为 0.10、0.35、0.60、0.85；末帧等待主控制器 Finished。首帧在自动启动前写出，低帧率也先保存开花前画面。静态 twig 仍使用原取景与成熟预览。新增可选 --grass 1/2/3 初始化已有基础纹理选择，便于同机位复拍；键盘与双击继续写入同一选择状态。

逐帧观察固定接头，阶段 0 枝端尚无花，阶段 1 与 2 出现收拢并渐宽的粉色瓣束，阶段 3 出现明显分离的花瓣，阶段 4 接近成熟，阶段 5 花蕊展开。原始进度及每张图片见[证据索引](evidence_index.md)。自动启动调用同一个开花控制器，GUI 交互结论仍以用户人工验收为据。

## 成熟树林性能

在 macOS 26.5.1 arm64 / Apple M5 Pro 上单独启动 Release，以 1280×720 窗口、2560×1440 framebuffer、forest 固定 45° 机位、VSync=1 运行。密集六树成熟预览，450 花、450 叶；风关、落瓣关、H 关，无截图读回、无交互操作、无录屏。统计器仅接受有焦点、可绘制、非最小化且未重置时间差的帧，达到 30 活动秒即停止收样。

| 进程墙钟 / 场景运行设置 | 实际纳入统计 | 平均 / P95 帧间隔 | 平均 FPS | 每帧 draws / 提交三角形 | 完成标志 |
|---|---|---|---:|---|---|
| 42.81 s / 40 s | 30.010 s，3,584 帧 | 8.373 / 14.195 ms | 119.425 | 4,064 / 4,516,788 | complete=yes |

```sh
mkdir -p build/evidence
/usr/bin/time -p build/bin/CGHomework2 --m3-view forest --no-ambient --performance --m3-seconds 40 >build/evidence/performance.txt 2>&1
```

[原始计时与提交日志](measurements/m6-forest-release.txt) 中取 Overall 行。成熟预览绕过开花状态机，因此三个分状态统计器没有样本；墙钟还包括初始化、统计完成后继续显示及退出。CPU 帧间隔包含 swap、event 和 VSync 等待。M5.2 历史近景仍是短样本，M6 没有同条件的新旧分支性能对照。

## 资产与交付边界

| 核对项 | 本轮实际值 |
|---|---|
| Tree GLB SHA-256 | `f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728` |
| tree_anchors.txt SHA-256 | `faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481` |
| 导入几何签名 / 权威 ID | `fb6b52c057cb5717` / 1–15 |
| 每树 / 六树成熟花数 | 75 / 450 |

报告与精选文件位于 [report.md](report.md) 和 [figures](figures)。全树碰撞、焊接接头、GPU-only 时间与显存峰值均无验证结论。姓名、学号待填；Windows 适配与发行、M7 打包另行安排。M6 停在 Draft PR 审查阶段。
