# 曲院四株杉树的编辑与核查

## 保留手工调整

用 Blender 5.3.1 打开同目录的 `QuyuanDawn.blend`、`QuyuanReed.blend`、`QuyuanFlare.blend` 或 `QuyuanLee.blend`。四株均采用局部米制，Blender 的 `(x, y, z)` 对应引擎的 `(x, z, -y)`。树根为原点，栽植比例和旋转交给引擎。源文件各自打包了枝叶图集和树皮底图。

每次只显示一个 L 级。主树的「水侧低枝」另选一个 F 级与本体同时显示，三处分叉在五档本体中均已留空。F0 和 F1 保留短枝与逐片叶，F2 以每条羽状短枝的弯曲面代替逐片叶，F3 只保留每个短枝的首尾截面，连成两个三角形。分档切换时仍在原树的绑定坐标系中。编辑枝叉须同时检查各级的着生点。主干的「根脊起伏」形态键用于小幅修形。四株的 L0 至 L2 在根颈下部采用相同的 80 段截面。编辑时对照每株 L0、L1、L2 的根颈。各档自底端至局部高度 1.531 米的前 11 圈共有 1,600 个三角形。核对三档顶点位置，并检查转入上部较疏截面的位置是否留缝。

下列命令从仓库根目录运行，使用新目录导出现有母版。Blender 的命令行名需能从终端找到。项目正式资源另按[母版构建说明](../../../tools/studio/README.md)生成。

```sh
out=build-study-local/trees
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P final/tools/studio/unpack_masters.py -- final/art "$out" \
  botany/redwood/QuyuanDawn.blend botany/redwood/QuyuanReed.blend \
  botany/redwood/QuyuanFlare.blend botany/redwood/QuyuanLee.blend \
  sources/quyuan/Feathers.blend
python3 -B final/tools/studio/cook.py "$out/interchange" "$out/studio" "$out/audit"
```

五份预检清单中，主树有九个资源名，其余三株各五个。[Feathers.blend](../../sources/quyuan/Feathers.blend) 只存放 16 种原始立体枝样，没有运行资源名。核查各预检清单的 `external` 为空，24 张回执中的退化面、重复面、零 UV 面积和反向法线计数为零。几何和贴图校验之外，还需在引擎中查看固定机位和风中的侧移。

## 重投影和另建试样

以下重建步骤另需本地 Python 3、NumPy、Pillow 和支持 C++17 的编译器。要保留现有雕改，请在编辑模式调整 Feathers 的网格，保留 `plate` 与 `leaf_ink`。局部原点是柄端，生长方向为 +Y。枝样在检查场景中的摆放偏移不会进入投影。

```sh
art=final/art/botany/redwood
out=build-study-local/folio
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  final/art/sources/quyuan/Feathers.blend -P "$art/plates.py" -- "$out" --from-master
python3 -B "$art/bake.py" "$out/plates.bin" "$out"
python3 -B "$art/cortex.py" "$out/cortex.png"
```

`bake.py` 调用 `project.cpp` 投影，输出枝叶图集 `feather.png`、法线与重叠信息 `vanes.png` 和按实际覆盖拟合的 `profiles.json`。轮廓或尺寸改变后，检查外缘与 `profiles.json` 的对应关系，同时更新四株的图集载体和打包图像。引擎使用 [dawn.py](../../sources/quyuan/dawn.py) 分层生成缩小层级，并和岸土、树皮及 [FibreTests.blend](../../sources/quyuan/FibreTests.blend) 的高频纤维一起写入材质包。

仅在另建试样时用 `grow.py`。它从 `habit.py` 的四套树干与轮生枝控制点、`stem.py` 的根颈、`lamina.py` 的枝梢和 `grafts.py` 的近景枝组开始。新文件不会覆盖已有的 Blender 母版。示例单枝与整树共用原始树根坐标。

两侧岸杉另有局部控制。改动后同时检查对向和斜向视角。

- `sprouts.py` 沿 `sprig.py` 的原型枝轴把选定枝簇展开为多路细梗，羽状短枝分别取图集第 9 或 11 格。迎湖高杉 L0 展开 67 处，L1 展开 48 处。岸侧细冠 L0 和 L1 各展开 2 处，背风岸杉各展开 5 处。这些枝条归在树身，各档水侧低枝的计数不包含它们。`sprouts.py` 的 `FULL`、`MIDDLE`、`LEE` 与 `internodes.py` 的 `OPENED` 按侧枝生长序号定位。若在 `Feathers.blend` 手调原型轴线，需在 `sprig.py` 同步用于重建的控制点，或在树身母版上直接修正这些细梗。
- `internodes.py` 控制迎湖高杉前后相交的两根主枝，以及背风岸杉的长侧枝和垂梢。弧线、侧芽与节间粗细均在树根坐标系中计算。改变母枝曲线时，使短枝基点跟随母枝表面，检查分叉处是否脱节，尤其注意迎光和逆光下的末梢。
- `junctions.py` 给主树 L0 至 L2 的树干接上两处枝领。原型高 2.592 米处为向内愈合的修枝口，4.96 米处连向编号 128752 的活枝。两处都与母干共用周边顶点。活枝换用沿枝长展开的树皮时，在 L0、L1、L2 分别有 10、8、5 条边与树干等位重合。编辑这段接缝时同时移动两侧顶点并复核法线，避免留下缝隙。

```sh
art=final/art/botany/redwood
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$art/grow.py" -- build-study-local/branch.blend --folio "$art" --study
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$art/grow.py" -- build-study-local/reed.blend --folio "$art" --name qy-reed
```

## 迎湖高杉的中上部枝叉

在 `internodes.py` 中，`SHORE` 给五根主枝设定各节的坡度变化。`LATERALS`、`PRESSURE` 和 `LIGHT` 控制侧枝起拱、偏转和弯垂。L0 与 L1 共用分叉与落叶后仍有短枝着生的节位。调整分叉时先看冬态木轴，检查相邻两段的切向、锥度和侧枝起点。`GROWING` 的每个条目给出母枝段号、段内参数、梢端偏移、弧高、季相和对生节数。对生节数为零时只保留枯梢。

检查右缘垂梢时，先找到 236884 号长枝上的 237257 号侧枝。`pendent_leader` 控制木轴转折和分叉，`sprouts.py` 让它的末梢分成多条细轴，其中一部分短枝已经脱落。两档沿用同一枝端和季相。修改主轴时须让细梗与着生节一起移动。

下例从母版预览树冠、侧面、冬态枝干与根颈，再从实机录制默认路线。每秒 30 帧、画幅为 1920 × 1080 时，`m0150` 至 `m0239` 为树背侧移。看 `m0182` 的中央交叉处、`m0202` 右侧约 (1705, 650) 的垂梢和 `m0223` 右下斜枝。前后相交的枝条应当出现视差，着生在同一节上的侧枝要随母枝一起摆动。

```sh
blender -b -t 3 --factory-startup --disable-autoexec --python-exit-code 1 \
  final/art/botany/redwood/QuyuanDawn.blend -P final/art/botany/redwood/observe.py \
  -- qy-dawn build-study-local/dawn-view --shots islet side winter crown base
python3 -B final/tools/studio/quyuan2/film.py build-real/bin/CGFinalProject \
  build-study-local/canopy --fps 30 --width 1920
```

## 冠顶与两树间的天隙

按[机位表](../../../tools/studio/quyuan2/stations.txt)复查 `peak` 和 `back2`，画幅取 1920 × 1080。原型编号保存在 `internodes.py`。这些枝梢使用树身 L0、L1，L2 起沿用较疏的枝簇。

- `peak` 的上部中央可见迎湖树的主梢。`APICAL` 调整八根斜枝上没有侧枝着生的节间，保留已有分叉和枝端。`OPENED` 记录主梢五组枝梢绕轴的偏转角，单位是弧度。这五组共用 22 条木轴，承载 348 条羽状短枝。复查左上斜枝与中央主梢之间的透光处，避免小枝挡住整条天隙。
- 同一张 `OPENED` 表在迎湖树的 137763 号主枝下另选取一处。沿 164537 号侧枝和 164590 号承托轴找到下侧的 164749 号羽枝，保留其原节位与秋季相位。它沿用同枝较老短梢的尺度，由 4 号图格对应的立体原型展开 87 个羽状短枝。检查 `m0251` 至 `m0301` 的左侧天空，尤其是 `m0281` 的 (180, 500)。在 `bough` 左缘与 `back2` 右缘复查侧向轮廓。 上排伸向较高处的羽枝按倾角补回部分底色亮度，最低垂的一排保持原有明度。
- `back2` 右侧是迎湖树 146369 号侧枝。151716 号梢在秋态掉叶后露出弯曲的柄和一枚细芽。复查 `old_petiole` 的末端与夏态着叶点，核对 `dry_bud` 在 146422 号梢上两档的着生位置。
- 左侧是岸侧细冠的 569749 和 569976 号侧枝。`reed_fork` 控制节位，`reed_spur` 让两个下垂分枝从同一节向不同方向伸展。569908 和 570188 两组沿 9 条木轴展开 166 条短枝。左右侧移时观察向下和斜向伸出的两组枝梢，检查它们与母枝之间的连接，以及两组之间露出的天空。

编辑后先比对两档枝端和叶片的季相，再在同一机位比较 L1 和 L2。下方的 `measure.py` 示例可把 `--frames` 改成 `peak`，使用包含该机位的 `stations.csv`。在这一机位固定低枝后，迎湖树 L1 到 L2 的静风剪影面积变化为 −1.49%，12 像素窗口差为 4.29%。还需从不同角度观察风中摆动的枝梢，留意移动时细柄是否会短暂消失。

- [leader.py](leader.py) 调整顶端邻枝伸向和新梢，按原枝号定位。主梢在顶芽处收尖，侧枝保留木质轴和少量枯梢。用 `tip-crown` 和 `tip-air` 检查交叉，再看 `--treetop` 第 335–342 帧的连贯性。镜头贴近时，右侧一段短枝换档仍有粗细差。
- [shoulder.py](shoulder.py) 连接水侧枝肩，配合叶簇与小枝的相邻层级。调整交界处时应连同低枝复核，防止低枝和主树在同一位置各画一段轴。

## 迎湖低枝的接缝和运动

`sprouts.py` 的 `UNDER` 对应树身上 27 组低枝，同时列入 `FULL` 和 `MIDDLE`。`EXPOSED` 是其中迎着天空的 5 组。编号 134748 的末节保留着生在同一根渐细枝梗上的对生短枝，143615 的侧梢分别向下展开。调梢时同时检查 `socket` 取得的叶柄基点和承载它的细梗。L1 减少主梗的侧面，保留中心线。每档用 3,134 个三角形表示 1,567 条短枝。逐个比较对应三角形的三个顶点，位置、法线、UV、颜色、季相和切线应当一致。

按[机位表](../../../tools/studio/quyuan2/stations.txt)中的 `frond` 与 `frond-side` 检查受光的低枝和侧向轮廓。将引擎、烘焙网格和材质包部署到同一构建目录后，用 [film.py](../../../tools/studio/quyuan2/film.py) 录制三条短片。下例需要可执行文件、Python 3、NumPy、Pillow 与 FFmpeg，输出选用新目录。

```sh
exe=build-real/bin/CGFinalProject
film=final/tools/studio/quyuan2/film.py
python3 -B "$film" "$exe" build-study-local/low-branch --under --fps 10 --width 1920
python3 -B "$film" "$exe" build-study-local/branch-detail --macro --fps 15 --width 1920
python3 -B "$film" "$exe" build-study-local/leaf-surface --cuticle --fps 15 --width 1920
```

- `--under` 先在原地变焦，接着向树靠近，再从下方绕看，每段 4 秒。对照 `gl.log` 内 `qy.dawn` 主视图的三角形提交数和 `stations.csv`。在两档同时提交的区间前后，观察左侧枝隙是否突然闭合、短枝是否跳位。
- `--macro` 前 3 秒固定机位看风，接着 3 秒向低枝侧面移动。抽检 `m0077` 至 `m0089`，尤其 `m0086` 的树干前亮梢和右侧天空前的细梗。检查梢端与梗是否一同摆动，横伸的细梢转到侧面时是否连成大片直边。
- `--cuticle` 分三段看叶面、逆光下的成对叶和夏季绿叶，每段 4 秒。前段注意短轴末端是否随叶片连续摆动，中段检查枝尖在天空前的轮廓。再用 `finger`、`blade-top`、`blade-against` 与 `blade-glance` 的静帧核对叶尖。

## 实体叶的近景细分

水侧低枝 F0 共 18,916 枚实体叶。按连通块计，8、10、12、16、19 个顶点的叶片依次有 10,586、6,448、567、30、1,285 枚。[近景脚本](grafts.py)在镜头靠近的短枝保留钝尖与横向弧度。19 个顶点的叶片在四处截面各留一条中肋。由[实测脚本](needles.py)读回，弦长中位数 11.265 mm，最大宽度中位数 1.745 mm。

`NEAR_PAIRS` 按母枝、节点、侧向选出 15 根短枝。每行依次给出沿短枝的位置、叶宽倍率、向梢端的偏移比例、扭转角（弧度）和拱起量占叶长的比例。`needle_pose` 沿短枝插值，同节对叶按各自叶龄略微偏转。`supple_shape` 在叶基之外调整横截面，保留原着生点、风动参数与季相。先前有 446 枚用 12 个顶点，145 枚用 10 个顶点，改为 16 个顶点后共增加 2,654 个三角形。叶片的基边未移动。叶基中点至钝尖的弦长与原有几何相差不超过 0.003 毫米。F1 至 F3 沿用原几何。

按 `python3 -B "$film" "$exe" build-study-local/feather-close --showcase` 录制 3840 × 1608、24 帧每秒的镜头，检查 `m0138` 至 `m0209`。在 `m0172` 看前排透光的叶基和横过深色枝梗的背光叶，在 `m0185` 看左上的两列叶及右缘转到侧面的小枝，在 `m0209` 看中左侧的叶尖是否过齐。再用 `--cuticle` 的夏季镜头检查转向和附着。

`close_rachis` 处理迎水枝及邻近两组共 138 根短轴。末端截面半径收至 0.228 毫米，沿轴回退 0.28 毫米，再连到原终点。这一步增加 533 个三角形。以 `finger` 的 1920 × 1080 原图为例，像素 (584, 743) 处是 128652 第 2 对的正向短轴，末节横截面投影从约 10.6 像素减到 4.0 像素。抗锯齿会改变可见边界。加上先前的 1,429 片叶尖各增加两个三角形，以及上文 15 根短枝的细分，三项共增加 6,045 个三角形。

在上文的 `--under` 录制中，短轴和叶片所属的 `qy.frond` 于 `m0050` 至 `m0051` 从 F1 转到 F0。用相邻两帧检查中央亮梢是否突然变粗。若要分开观察镜头移动和几何变化，可在相同机位分别投影两档，方法见下文。

## 数据约定

| 数据 | 使用方式 |
| --- | --- |
| `footprint.csv` | `footprint.cpp` 调用本工程的地形查询，按原实例逆旋转采样。每行含树号、方位号和 0 至 0.85 原型米的相对高程，间距 0.05 米。树号 0 至 3 对应 Dawn、Reed、Flare、Lee。第四株靠步道一侧的根趾用 `stem.py` 的 `path_root` 分开收短。 |
| `feather.png` | 2048² RGBA8，线性数据，4 × 4 格，左下为第 0 格。RGB 为按覆盖率预乘的明度、叶与木分区、暖度。A 为覆盖率。单格柄端在 `(0.5, 0.022)`，每边保留至少 10 个空纹素。 |
| `vanes.png` | 1024² RGBA8，与上行的 16 个枝样对齐。RG 为枝样局部法线 XY，B 为层叠密度，RGB 按 A 覆盖率预乘。由渲染器读取，母版中保留其立体来源。 |
| `cortex.png` | 1024² RGBA8，线性数据。RG 为切线法线 XY，B 为粗糙度，A 为亮度倍率的一半。U 沿干轴，每 1.75 米一周期。V 环绕树干一周时贴图重复三次，参考周期 0.96 米，向上随干径收窄。 |
| `kind 32` | 成熟主干的 `wl_part` 为 2.221。独立低枝的幼枝为 3 加原型半径标记。 |
| `kind 38` | 这组树的 U 坐标落在 2 到 3 之间，V 坐标落在 0 到 1 之间。每个枝簇的季相标记保持一致。 |
| `kind 43` | 近枝的 `wl_part` 为 4 加季相标记。叶片 U 从叶基至叶尖，V 从左缘至右缘，0.5 对应中脉。细短轴沿长度以米计，V 小于 0.003。 |

## 成本与形态诊断

| 资源 | L0 或 F0 | L1 或 F1 | L2 或 F2 | L3 或 F3 | L4 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 迎湖高杉 | 136,686 | 70,622 | 31,348 | 12,562 | 1,689 |
| 高杉水侧低枝 | 196,684 | 96,665 | 7,133 | 2,327 | — |
| 岸侧细冠 | 106,664 | 49,451 | 27,643 | 11,448 | 1,539 |
| 林缘展冠 | 104,607 | 50,412 | 27,670 | 11,178 | 1,549 |
| 背风岸杉 | 110,160 | 52,243 | 28,484 | 11,532 | 1,647 |

表中为各档导出的三角形数。主树与低枝均选最细档时合计 333,370 个三角形。24 个 WLM 文件合计 70.11 MiB，包含全部档位。以下检查读取上一步导出的 WLM。

```sh
python3 -B final/art/botany/redwood/needles.py build-study-local/trees
```

`needles.py` 按独立的几何连通块识别 F0 的实体叶片，使用栽植比例 1.619 将局部尺寸换算成毫米。长度取叶基中点至叶尖的弦长，宽度取相同 U 值两缘顶点之间的最大距离。秋季计数沿用 [plantVertex.glsl](../../../assets/shaders/plantVertex.glsl) 的实例相位和 0.868 阈值。每一枝共用脱落相位，保留的叶片百分比会偏离阈值。抽检短枝以首尾叶基为端点，在半径 4 毫米的圆柱中检查同节对生。移动该短枝或修改单叶拓扑后，需相应更新端点或分组规则。

`measure.py` 对每种 UV 三角形使用 65,536 个低差异样本，估算基础图集在 0.479 阈值下的空白面积。原型面积乘栽植比例的平方可得到场景米制面积。此数值不含屏幕投影、遮挡、风和纹理缩小过滤。下例还可传入引擎导出的 `stations.csv`，由 `outline.cpp` 在相同姿态下以 2 × 2 子样本比较单树秋季静风剪影。12 像素窗口差按各窗口平均覆盖率的绝对差之和除以逐窗较大值之和计算。

```sh
art=final/art/botany/redwood
python3 -B "$art/measure.py" build-study-local/area build-study-local/trees --pair-tips
```

`--pair-tips` 在静止轮廓试验中将 L0 至 L4 依次配 F0、F1、F2、F3、F3。要分开检查树身的切换，可换用 `--projected-tips --stations path/to/stations.csv --frames K1A1566`。脚本会按画质优先模式、镜头视场角、输出分辨率和低枝中心距离选择独立 F 级，忽略引擎在临界点的延迟切换。对同一机位，F 级固定，仅改变 L 级。检查单独的低枝可运行下例。用 `m0051` 的机位固定镜头，F0 到 F1 的静风剪影面积变化为 −0.49%，12 像素窗口差为 2.18%。

```sh
python3 -B final/art/botany/redwood/measure.py build-study-local/tip-area build-study-local/trees \
  --model qy-dawn-tips --levels 2 --stations build-study-local/low-branch/stations.csv \
  --frames m0049 m0050 m0051 m0052
```

下表采用 `K1A1566` 的 1840 × 1380 画幅。在四次计算中分别选择 `qy-dawn`、`qy-reed`、`qy-flare` 和 `qy-lee`。只有迎湖高杉需要加 `--projected-tips`。

| 隔岸机位 `K1A1566` 的静止剪影 | L1 → L2 面积变化 | 12 像素窗口差 |
| --- | ---: | ---: |
| 迎湖高杉，低枝固定 F3 | −1.65% | 3.21% |
| 岸侧细冠 | −1.34% | 2.65% |
| 林缘展冠 | −1.85% | 3.11% |
| 背风岸杉 | −1.32% | 3.00% |

在同一栽植点，原 `spire` 的 L0 裁去约 682.6 原型平方米，新主树 L0 与 F0 合计裁去 243.7。L2 与 F3 合计从 641.1 降至 335.5，L4 与 F3 则从 137.6 升至 239.7。最远档保留了较宽的枝簇载体，仍有额外的裁切成本。枝叶图集、枝样法线和树皮底图解码为 RGBA8 后分别占 16、4 和 4 MiB，未计缩小层级和地表等其他材质。实机过绘、绘制开销、帧时间和运动观感需结合实际运行判断。
