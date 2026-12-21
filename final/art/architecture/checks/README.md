# 建筑复查与异机复拍

[复查记录](../Review.md) 说明每个镜头想看什么。相机表、程序源、母文件、转换记录及运行资源都在本工程内。可先做无窗口检查，再决定是否重放整组。首次部署的程序及其配套资产只在重拍旧画面时需要。试制中间版本和原始照片无需装入程序。

下文命令从工程根目录执行，示例使用 macOS 的 POSIX shell、Blender 5.3.1、CMake 3.20 或更高版本、能构建本工程的 C++17 环境和装有 NumPy、Pillow 的 Python 3。保留 Python 断言。每轮使用新的空目录，避免混用两次复拍的数据。多配置生成器的程序一般在 bin/Release。Windows 另需按本机配置改用 .exe 路径及对应 shell 语法。已实测 Apple arm64，其他平台的构建与驱动结果待核实。

```sh
D=build-architecture-review
A=final/art/architecture
C="$A/checks"
T=final/tools/studio
BL=/Applications/Blender.app/Contents/MacOS/Blender
mkdir -p "$D/wlx"
python3 -B "$C/verify.py"
python3 -B "$A/replay.py" unused "$D/plan" --plan
```

[verify.py](verify.py) 核对 531 个拍摄口令、画幅、相机方向、关游客状态与记录格式。92 个机位来自[首轮机位表](../../survey/baseline.csv)，另核对 B5 的 245 个新增机位和塔顶补拍的 14 个口令。它也比较 [修正前](../evidence/channels.csv)和[修正后](../evidence/channels-fixed.csv)的通道记录。计划模式只生成 14 份按阶段、画幅分组的口令文件。图片摘要需使用原图另验。

## 从母文件复算

```sh
for f in "$A"/*.blend
do
  "$BL" -b "$f" -t 1 --python-exit-code 1 -P "$T/export.py" -- "$D/wlx" || exit 1
done
python3 -B "$T/cook.py" "$D/wlx" "$D/studio" "$D/audit"
for f in final/assets/studio/architecture/*.wlm
do
  cmp "$f" "$D/studio/architecture/$(basename "$f")" || exit 1
done
for f in final/art/audit/architecture/*.json
do
  cmp "$f" "$D/audit/architecture/$(basename "$f")" || exit 1
done
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/check_buildings.py" -- "$D/physical.json"
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/check_quyuan.py" -- "$A" "$D/validation.json"
python3 -B "$A/lights.py" "$D/wlx" "$D/light-sources.csv"
python3 -B "$A/registration.py" "$D/photo-controls.csv" --slates "$D/slates"
python3 -B "$C/tile_sections.py" "$D/studio/architecture" "$D/rolls.csv"
```

- 单线程导出降低倒角求值时 UV 末位变化的概率。cmp 检查同版本同环境下的字节一致性。Blender、NumPy、CPU 或换行约定发生变化时，先按层复核差异来源。未编辑的 .blend 摘要应当与审计表相符。
- [check_buildings.py](../check_buildings.py) 读取工程内实际发布的 60 份 WLM 和审计表，在 Blender 中构建 BVH，抽查 72 组实体与开口。它独立检查源文件和转换文件摘要。曲院的可走面、遮雨及碰撞代理另由 [check_quyuan.py](../check_quyuan.py) 读取 Blender 与 C++ 比较。
- [tile_sections.py](tile_sections.py) 直接截取 S 层板面和 D 层瓦垄。边缘高差为正表示悬空，负值表示进入板面。检查包含相交线内点。沿每层一个 45° 扇区实测，八方共用同一份局部网格。旧试制若仍保留 build-studio/arch/b5/lf06/cook/architecture，可用同样的命令指定该目录并加 --historical 读取有缺陷的网格。正式网格不加此选项。
- 如需回到建模控制点，可批量生成新的可编辑初稿。手工修改优先从现有母文件继续。下列命令只写新目录。改动步面、墙柱、屋盖时，要将生成的 .inc 参数与建筑源码中保留的手工代理对照，再重验行走、遮雨并刷新烘焙与运行资源。详见[曲院实例](../Quyuan.md)。

```sh
for item in quyuan pinghu liulang leifeng pagoda_quay jiuyao fuxing jingci
do
  "$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/$item.py" -- "$D/new-$item" || exit 1
done
```

## 机位来源

补机位按场景轴线与相对尺寸计算。[原始角度目录](../angles)中其余文本为直接给定的复拍口令，含灯具、塔尖、塔基、山顶和门楼光线试验。下列命令可从 [O09 的人工读点](../angles/forecourt.py) 重建净慈寺门楼的另组视点和像素误差。np-controls.csv 中 ref_x、ref_y 是照片坐标，project_x、project_y 是程序相机投影，delta_px 是欧氏距离。几何拟合保留不确定性，原 O09 仍参与复拍。

```sh
python3 -B "$A/angles/sights.py" "$D/angles"
python3 -B "$A/angles/forecourt.py" "$D/angles"
python3 -B "$A/angles/gate_views.py" > "$D/angles/views.txt"
python3 -B "$A/angles/jyroom.py" > "$D/angles/jyroom.txt"
cat "$D/angles/gate.txt" "$D/angles/views.txt" > "$D/angles/approach.txt"
for f in moon.txt tower.txt hills.txt jyroom.txt approach.txt np-controls.csv
do
  cmp "$A/angles/$f" "$D/angles/$f"
done
```

## 构建六个独立检查程序

[CMakeLists.txt](CMakeLists.txt) 使用现有工程的引擎库与资产复制目标。在输出目录生成临时的渲染器源码供通道检查。调试开关、读回和查询均留在检查程序内。下列四个 CPU 检查不创建 GL 窗口。最后两行另构建正式程序用于复拍，也可指定已有的发行程序。

```sh
cmake -S "$C" -B "$D/check-build" -DCMAKE_BUILD_TYPE=Release -DPython3_EXECUTABLE="$(command -v python3)"
cmake --build "$D/check-build" --config Release --parallel 2
Bin="$D/check-build/bin"
"$Bin/ArchWalk" "$Bin/assets" "$D/route.csv"
"$Bin/ArchFabric" "$Bin/assets" "$D/fabric"
"$Bin/ArchStiles" > "$D/stiles.csv"
python3 -B "$C/motion_inputs.py" "$D/angles.dat"
"$Bin/ArchMotion" "$Bin/assets" "$D/angles.dat" "$D/land.csv" "$D/shadow-motion.csv"
cmake --build "$D/check-build" --target CGFinalProject --config Release --parallel 2
EXE="$Bin/CGFinalProject"
```

| 工具 | 复核要点 |
| --- | --- |
| [ArchWalk](../architecture_walk.cpp) | [通行记录](../evidence/route.csv) 逐段调用原世界的移动与高度逻辑。reverse 为 0 或 1 表示两个通行方向，−1 为定点遮雨与地面检查。visitors 是旧内部状态，测试结束后不写回用户状态。 |
| [ArchFabric](fabric.cpp) | 检查当前已装配的建筑和别业批次，输出 fabric.csv、short_faces.csv、coincident.csv。按世界坐标排序后在批次内严格判重。面积列为双倍面积，低于 1e-9 m² 单列记录，至多 1e-12 m² 记作退化。批次顺序随模型拆分而变。 |
| [ArchStiles](stiles.cpp) | 保留首轮的 28 处立料相接轴线。用同样的变换链重算左右挺最大角点偏差。对应[旧批次表](../shared-edges.csv)、[定位说明](../SharedEdges.md)及[坐标表](../evidence/stiles.csv)。 |
| [ArchMotion](shadow_motion.cpp) | 从当前 WestGPU.inl 抽取投影中心公式。筛查首轮 364 条与 B5 前 287 条观测姿态，输出海面、地形、屋盖近似与权重。后加的 16 条灯具和 4 条水面通道机位不计入这组 651 条。 |

[运动结果](../evidence/shadow-motion.csv) 每条有 400 步。variant 为 0 时向下分量从 0.142 变至 0.364，1 和 2 分别沿世界 X 与 Z 平移 ±16 m。检查中心取整前相邻两步位移不超过 3 m，权重变化不超过 0.02。固定太阳方向后还会核对山体阴影数组未随相机改变。阈值用于发现跳变，无法保证所有观察方向完全消除闪烁。

## 在 OpenGL 程序中复拍

需有可创建本工程 GL 上下文的桌面会话，窗口隐藏。旧版也应支持本工程的拍摄口令，保留各自的 assets 目录。修改 OLD 为首轮可执行文件的路径即可生成双端图像和 paired.csv。只有新版时去掉 --before 及其参数，仍会核对机位并输出原始 PNG、日志与图像摘要。

```sh
OLD=build-studio/B0/bin/CGFinalProject
python3 -B "$A/replay.py" "$EXE" "$D/new" K1A1575 PH-side-day LL-entry-night LL-entry-day LL-entry-rain LF-cross-sunset NP-axis-day hip-over hip-front hip-back --before "$OLD"
python3 -B "$C/samples.py" gate "$D/new" "$D/lanterns.csv" before/B5-1920x1080 after/B5-1920x1080
python3 -B "$C/samples.py" tower "$D/new" "$D/tower.csv" before/B5-1920x1080 after/B5-1920x1080
python3 -B "$A/replay.py" "$EXE" "$D/complete" --stage B5
python3 -B "$T/retake.py" "$EXE" "$D/upper" --slate "$A/angles/upper-check.txt" --trace
```

- 省略 --stage B5 和帧名即可重放全部 531 个机位。输出在 after 和 before 的各画幅目录下。图片按程序读回值无损保存，跨机器比较先看机位、画幅和提交变化。驱动与光照缓存均可能改变图像摘要。塔顶补拍 14 帧单列，含高位近裁面 0.85 m 的贴坡检查。
- [samples.py](samples.py) 只读原尺寸 1920 × 1080 的 RGB，核对每张 PNG 对应的 SHA-256。门楼的 8 个区域以左上为原点，按归一化边界乘画幅后取整，Y′ = 0.2126 R + 0.7152 G + 0.0722 B。塔尖区采用 312 < y < 365 且 abs(x−960) < 0.34(y−296)，共 1,502 像素，标记 R > G + 11 且 G > B 的像素。该值仅用于同一晚霞镜头检查红衬穿坡。
- [灯位试验](../evidence/lanterns.csv)与[瓦面试验](../evidence/tower.csv)的 series 列保留当轮目录。若有原始工作树，可把上面的采样根目录换成 build-studio/arch/b5，按 series 列传入各目录，复算中间版。塔尖 814 个偏红像素出现在 lf05 试制版，重新采拍首轮程序得到的值应单独标注。[compare.py](../compare.py) 仅在留有两轮原始截图目录时使用，执行 python3 -B "$A/compare.py" "$D/stations.csv" 可重验图片摘要、相机和状态字段，重建历史索引。

## 阴影、倒影和主通道

同一次构建中的 ArchSeaCheck 恢复旧海面中心与旧影图范围，ArchChannelCheck 使用现行投影。两次都在本次程序中绘制相同资产与光照。保留约 2.2 GiB 的 PFM、PNG 与日志。查询 GL_SAMPLES_PASSED 会同步 GPU，这两个程序不作性能比较。[读回脚本](../channel_probe.py) 同时检查深度有限、GL 零错误与 PNG 一致。低地 6 帧预期四通道摘要完全相同。高处三处彩色和灰模镜头的近影应各自恢复有效覆盖。

```sh
for b in ArchSeaCheck ArchChannelCheck
do
  python3 -B "$T/retake.py" "$Bin/$b" "$D/$b" K1A1575 O03 peak-J peak-J-clay hip-over hip-over-clay hip-front hip-front-clay hip-back hip-back-clay --slate "$A/angles/channel.txt" --size 1728x1152 --trace || exit 1
  python3 -B "$A/channel_probe.py" read "$D/$b" "$D/$b.csv" || exit 1
done
python3 -B "$C/verify.py" --channels "$D/ArchSeaCheck.csv" "$D/ArchChannelCheck.csv"
```

历史原始通道目录位于 build-studio/arch/b5 下的 channels/live 与 focus/stable/live。两侧均为 131/131 组光照匹配、64 采样。若原始 PFM 仍在，可直接对这两个目录运行 read 和 verify.py 复核表格。通道表保留当时的场景状态，正式包周围地物或采样改变后，摘要也会变化。校验采用同台机器、同资产、同参数的双版互比。

## 原有交互回归

单独使用仓库根目录的 CG_PORTAL_TEST 构建模式。T03d 一组覆盖平湖茶席壶柄、壶嘴和空隙，另核对柱、树、石等遮挡与镜中对象。参考[画质档](../evidence/portal-art.txt)及[节能档](../evidence/portal-eco.txt)。最终发行包的全程回归另计。

```sh
cmake -S . -B "$D/portal" -DCMAKE_BUILD_TYPE=Release -DCG_PORTAL_TEST=ON
cmake --build "$D/portal" --config Release --target CGFinalProject --parallel 2
"$D/portal/bin/PortalCheck" --hidden --silent --no-vsync --width 1440 --height 900 --stills "$D/portal-art" > "$D/portal-art.txt" 2>&1
"$D/portal/bin/PortalCheck" --hidden --silent --no-vsync --width 1440 --height 900 --stills "$D/portal-eco" --eco > "$D/portal-eco.txt" 2>&1
```
