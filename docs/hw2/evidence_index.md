# M6 展示证据索引

静态图均来自应用的 OpenGL framebuffer，原始分辨率 2560×1440。报告版统一等比缩至 1600×900，以 JPEG（质量 91、4:4:4）保存，保留完整画幅。视频为独立窗口实时录制。以下路径相对本文，所有精选文件均随仓库提交。

| 代码版本 | 完整提交 | 用途 |
|---|---|---|
| M3 | `0899abfb2eceb5408d5363f7fc344d4f6e10d461` | 历史花叶构造特写 |
| M5.2 | `46cb4fa0cb43bc0b5288ada772f3b747cd656e6b` | 复用最终曲枝全景与接头图 |
| M6 | `05d6719b2fa73ba8bdb76f9b0ec8233c161ec106` | 按目标花取帧、纹理对照、录像及独立性能样本 |

| 图号及路径 | 版本 / 机位 | 可观察内容及状态 |
|---|---|---|
| [1](figures/forest.jpg) | M5.2 / forest | 六树、丘陵、天空，成熟预览；M6 以风关、粒子关复拍得到逐字节相同的 PPM |
| [2a](figures/grass-1.jpg) | M6 / forest-hero | 前景主树与背景中景，Leafy Grass |
| [2b](figures/grass-2.jpg) | M6 / forest-hero | 同机位 Sparse Grass，谷底基础层变暗 |
| [2c](figures/grass-3.jpg) | M6 / forest-hero | 同机位 Withered Grass，谷底转枯黄色 |
| [3](figures/flower.jpg) | M3 / front | 五瓣、瓣端缺口、立体花蕊，静态成熟形态；该阶段无风及粒子系统 |
| [4](figures/leaf.jpg) | M3 / leaf | 披针叶尖、锯齿轮廓及中脉；与图 3 相同状态 |
| [5](figures/junction.jpg) | M5.2 / twig | 成熟静态接头，单树，风关、粒子关，棕枝延伸至绿梗 |
| [6a](figures/stage-0.jpg) | M6 / twig | 开花前，目标位置仅见枝端 |
| [6b](figures/stage-1.jpg) | M6 / twig | 2.47174 s，目标进度 0.101231，瓣束出现 |
| [6c](figures/stage-2.jpg) | M6 / twig | 2.97309 s，0.351404，粉色外轮廓增宽 |
| [6d](figures/stage-3.jpg) | M6 / twig | 3.47506 s，0.601882，各瓣已明显分开 |
| [6e](figures/stage-4.jpg) | M6 / twig | 3.97339 s，0.850549，接近成熟姿态 |
| [6f](figures/stage-5.jpg) | M6 / twig | 8.09275 s，进度 1，控制器完成 |
| [视频 1](figures/forest-bloom.mp4) | M6 / forest-hero | 1280×720 MP4，18.10 s；自动开花，风开、落瓣开，H 关 |

图 2a–c 均为六树成熟预览、风关、落瓣关、调试关，45° 固定 FOV。图 6a–f 为单树、风关、落瓣关、调试关。阶段时间均取自主树开花时钟；程序启动至自动开花的等待另计。图 3、4 的原始来源见 [M3 记录](m3_validation.md)，图 1、5 的来源为 [M5.2 记录](m5_validation.md) 中的 m52/forest.png 与 junction.png。图 1 复拍的原始 PPM SHA-256 为 `99739de4c85a29ccf679d76b156e2b50bee74ce9fbfbda14e17263057690d51a`。

## 复拍

在对应版本的仓库根目录按 README 构建 Release，以下以 build/bin 为例。绝对时刻随实际帧率有一个渲染帧的取整差。

```sh
app=build/bin/CGHomework2
mkdir -p build/evidence
# 图 1、5，M5.2 或 M6
"$app" --m3-view forest --no-ambient --m3-capture build/evidence/forest.ppm --m3-seconds 3
"$app" --single-tree --no-ambient --m3-view twig --m3-capture build/evidence/junction.ppm --m3-seconds 3
# 图 2，M6
for grass in 1 2 3; do
  "$app" --m3-view forest-hero --no-ambient --grass "$grass" --m3-capture "build/evidence/grass-$grass.ppm" --m3-seconds 3
done
# 图 3、4，使用 M3 版本，避免引入后续阶段的邻花
for view in front leaf; do
  "$app" --m3-view "$view" --m3-capture "build/evidence/$view.ppm" --m3-seconds 3
done
# 图 6，M6
"$app" --single-tree --no-ambient --m3-view twig --m4-autostart --m51-evidence --m4-captures build/evidence/twig --m3-seconds 14
# 视频 1 的场景启动参数，窗口保持焦点
"$app" --m3-view forest-hero --m4-autostart --m3-seconds 24 --performance
```

录像使用 macOS ScreenCaptureKit 按进程及标题选择 CG Homework 2 单个窗口，含标题栏；目标 30 fps、无音轨。录像单独运行，与性能验收分开。抽解第 1、7、15 秒可见开花推进与成熟树林，成熟段提交计数从 4,074 到 4,084 次随活动花瓣变化。风摆幅度较小，宜播放原视频观察。
