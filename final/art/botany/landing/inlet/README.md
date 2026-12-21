# 荷岸西侧的一株常绿阔叶树

[Inlet.blend](../../Inlet.blend) 对应荷塘西侧、画面左缘的单株。原 [Elder](../../../../westlake/flora/Trees.inl) 使用 `treeShape[1]` 和种子 81945，宽冠偏向局部正 X。这里沿用材质 33 的旧分类。实拍左缘可见一段偏低、偏暗的阔叶轮廓，没有足够细节识别具体树种或逐枝匹配。原场景的树冠稍高、绿色更亮，保留原株尺度和颜色关系，分叉照原模型推定。种植目录中 `botany/elder-*` 属于 [Forecourt](../../../../westlake/flora/Planting.inl)，与本株的原型不同。

|单株校准项|原值|
|---|---|
|引擎根位（东、上、南，米）|−1641.211182，0.983404458，−846.688416|
|比例与四元数（x、y、z、w）|0.9633520246，(0，0.8309800625，0，0.5563021898)|
|种植信息|0.9861601，0.0997824，0，33|
|原型根半径与冠幅参数乘比例（米）|0.496126，5.972783|
|局部最高点与实地根位以上高度（米）|14.204783，13.684206|

五档使用同一株的变换、季相和风参数。种植穴、避让范围、相邻树和地表不参与本次修形。

## 分枝与疏密

- 从原 L0 读出九条主枝、45 条侧枝和 225 个短梢端点。每个端点有四片叶簇。大角度斜看时，向湖一面有几片形成直刺。按原 L0 的生长顺序，右肩上沿对应 692，肩部交叠处包括 667、676，下层横片为 364。完整 19 个序号见 [canopy.py](canopy.py) 的 `OPEN`，从零计数。
- L0 至 L2 都把这 19 片改为沿两段渐细木轴依次展开的三片小簇，根点、图格和落叶相位取自原片。其余 881 片沿用原位置。L0 保留全部木质顶点和 900 枚芽端单叶，净增 380 个三角形。L1、L2 逐级去掉叶簇内部折线，在冠尖和长侧枝保留较多横截面。
- L3、L4 继承原 L3 的树干，保留九条主枝的接点。侧枝和短梢沿原骨架简化，225 个端点各留至少两片、一片，再按外伸距离、同组法线差和对湖朝向补足，合计 583 片、335 片。局部方向 `LAKE` 固定在模型空间。远档叶簇横向分别展宽 10% 和 21.5%，纵向延展上限为 3% 和 8.5%，到树顶渐减。最高点仍取原 L0 值。
- [make.py](make.py) 通过 [atelier.py](../../atelier.py) 写入网格、法线、图集和叶片相位。旧木质顶点用半径作为 `wl_part`，转入 WLM 时取每面三点的平均值。`wl_color` 通道在 1 截顶，输出颜色按字节量化，局部高光可能略弱。叶簇的 `wl_part` 在原模型中可重用，检查着生点时还要取图格下沿两端的中点和实际三维坐标。

|档位|旧三角形|新三角形|新顶点|WLM 字节|
|---|---:|---:|---:|---:|
|L0|16,838|17,218|29,606|1,390,900|
|L1|2,552|6,736|10,903|516,996|
|L2|800|3,200|5,938|275,964|
|L3|140|1,783|3,701|169,480|
|L4|10|1,287|2,709|123,848|

五份网格共 2,477,188 字节。原低档会丢掉上层树冠。首版恢复了整层，右肩后仍有一处蓝隙随退远变宽。最终版只改 L3、L4，分别比首版多 220、200 个三角形，共增加 38,640 字节。

## 编辑与复导

Blender 中以米为单位，轴向为东、北、上。集合名从 `L0 · 西侧常绿树` 到 `L4 · 西侧常绿树`。只有 L0 默认显示并参与渲染。切档时同时更换视口、渲染开关。依次从“隔荷塘”和“侧后方”两台相机核对叶簇边缘与枝端连接。若移动短梢，需同步调整同组叶片的起点和其余档的对应端点。保留图集 UV、材质、颜色与 `wl_asset`。母版内只有一张程序生成的图集，不需要实拍或其他外部图像。

从仓库根目录执行。以下命令在 macOS、Blender 5.3.1、带 NumPy 的 Python 3 上验证。未编辑母版直接复导，五份网格和五份审计与运行文件逐字节一致。手改后应复核差异，避免沿用旧审计。

```sh
D=build-inlet/direct
mkdir -p "$D"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P final/tools/studio/unpack_masters.py -- final/art "$D/inspect" botany/Inlet.blend
python3 -B final/tools/studio/cook.py "$D/inspect/interchange" "$D/studio" "$D/audit"
for i in 0 1 2 3 4; do
  cmp "$D/studio/botany/qy-inlet-$i.wlm" "final/assets/studio/botany/qy-inlet-$i.wlm"
  cmp "$D/audit/botany/qy-inlet-$i.json" "final/art/audit/botany/qy-inlet-$i.json"
done
```

## 从原树重制

[extract.cpp](extract.cpp) 单独编译，读取 [原生长规则](../../../../westlake/flora/Flora.cpp)，复用种子、分枝和图集。无需启动程序。下面是 Apple Clang 与 GLM 1.0.3 的示例，按本机安装位置调整 GLM 头文件目录。选用全新的输出目录。[stock.py](stock.py) 按原型的顶点顺序取出结构，拓扑不一致时停止。重建只会恢复本轮校准，后续手修需自行保留。Blender 再次保存可能改变母版摘要，因此重建后比较五份网格。

```sh
S=final/art/botany/landing/inlet
D=build-inlet/rebuild
mkdir -p "$D"
c++ -std=c++17 -O3 -DNDEBUG -Iinclude -Ifinal/include -Ifinal/westlake \
  -isystem build-real/vendor/glm-1.0.3 -Wl,-dead_strip "$S/extract.cpp" -o "$D/extract"
"$D/extract" "$D/raw"
python3 -B "$S/check.py" "$D/raw" final/art/botany/Inlet.blend final/assets final/art/audit
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$S/make.py" -- final/art/botany "$D/raw" "$D/remade"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  "$D/remade/Inlet.blend" -P final/tools/studio/export.py -- "$D/wlx"
python3 -B final/tools/studio/cook.py "$D/wlx" "$D/studio" "$D/audit"
for i in 0 1 2 3 4; do
  cmp "$D/studio/botany/qy-inlet-$i.wlm" "final/assets/studio/botany/qy-inlet-$i.wlm"
done
```

[check.py](check.py) 核验母版和网格摘要、CRC、材质、每面相位、原干、短梢端点及冠高。五档各找回 225 处着生点，最大位置偏差约 0.000533 毫米。审计中退化面、重面、反向法线、零面积 UV 和 UV 修补均为零。

## 退远镜头复核

[retreat.py](retreat.py) 生成原地变焦序列，按 30 帧每秒写出时间。采集需要已配套安装网格的程序，读取序列另需 Pillow。保留 `frames/stations.csv` 与无损 PPM 帧。以下命令重拍普通 1080p、节能 1080p 和穿过最远切换的节能 720p 三段。

```sh
S=final/art/botany/landing/inlet
D=build-inlet/shot
EXE=build-real/bin/CGFinalProject
mkdir -p "$D/zoom/frames" "$D/eco/frames" "$D/tail/frames"
python3 -B "$S/retreat.py" --stations zoom > "$D/zoom.txt"
python3 -B "$S/retreat.py" --stations tail > "$D/tail.txt"
"$EXE" --hidden --silent --no-vsync --clean --width 1920 --height 1080 \
  --slate "$D/zoom.txt" --survey "$D/zoom/frames"
"$EXE" --hidden --silent --no-vsync --clean --width 1920 --height 1080 --eco \
  --slate "$D/zoom.txt" --survey "$D/eco/frames"
"$EXE" --hidden --silent --no-vsync --clean --width 1280 --height 720 --eco \
  --slate "$D/tail.txt" --survey "$D/tail/frames"
python3 -B "$S/retreat.py" "$D/zoom" "$D/eco" "$D/tail"
```

本轮实机用投影距离门槛 42、69、103、210、6480，切换半宽比例 0.117。按垂直视角把同一束视线追踪到不同帧。普通 1080p 以第 89 帧的左上角 (1078,345)、宽 32 高 10 像素为上冠窗口，双线性采样后统计 G 比 B 高 10 以上的像素占比。第 81 至 144 帧均值由使用相同门槛的原树 19.74% 提升至首版 97.61%。原树第 108、124、144 帧均为零，首版在此段的最低值为 95.31%。最终版沿用首版的 L0 至 L2，节能 1080p 两版同段均值均为 96.93%。

右肩窗口取 1080p 第 283 帧左上角 (1017,471)、宽 23 高 20 像素，按原分辨率像素中心统计 B 大于 136 且分别比 R、G 高 32、5 以上的天色像素。下表为逐帧占比的平均值。

|节能画幅|帧号|首版|最终版|
|---|---|---:|---:|
|1920 × 1080|260–292|6.04%|3.33%|
|1920 × 1080|293–379|6.43%|2.57%|
|1280 × 720|315–369|8.24%|4.65%|
|1280 × 720|370–413|11.84%|5.38%|
|1280 × 720|414–499|13.36%|3.80%|

最后一段越过 210 的远侧后仍可见少量天空，蓝隙没有继续扩大。两个窗口只能反映画面局部，受风、邻枝、光照和抗锯齿影响。复核时还应检查斜侧的薄边、背面的疏密，以及远档小枝在高反差背景下的零星闪点。
