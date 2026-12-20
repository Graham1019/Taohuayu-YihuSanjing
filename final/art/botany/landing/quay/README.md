# 荷岸林隙两株常绿阔叶树

[Quay.blend](../../Quay.blend) 给荷塘边两株邻树共用，导出 `botany/qy-quay-0` 至 `botany/qy-quay-4`。它们在原场景中都来自 [Camphor](../../../../westlake/flora/Trees.inl)（`treeShape[0]`，种子 53007）。原始五档顶点与索引逐一取回，与两个现场实例核对一致。此处沿用原模型的常绿阔叶分类、季相、色差和风相位。对岸实拍只能判断深浅交叠的阔叶轮廓，无法据此鉴定具体树种、树龄和每一根分叉。

|树位|引擎坐标（东、上、南，米）|比例|根位以上最高点（米）|原四元数 y、w|
|---|---|---:|---:|---|
|东侧暗冠|−1632.528931，0.952029，−833.079468|1.285014|16.029|−0.834053，−0.551684|
|西侧亮冠|−1634.378540，0.983605，−827.729004|1.223692|15.264|−0.449550，0.893255|

两株原来的朝向接近相反，东侧主枝迎镜头错开，西侧从背面看见相邻枝间的受光带。两株在同一站位的投影距离不同，各自计算换档。植穴、根部避让、相邻树种与地表均沿用原场景。

## 从近枝到远冠

这里复用 [Inlet](../inlet/README.md) 的端点对齐方法。实际树干和分叉来自 [原场景种植目录](../../../../westlake/flora/Planting.inl)，与 Inlet 的 Elder 各有独立形态。原 Camphor 的近景树冠高 12.474 米，L2 被几片上竖的扇面拉高至 13.214 米，再换到 L3 退至 11.844 米。旧档位做渐变时，两片扇面只在一个档位存在，背着天空看像一层透明网。

- 新五档都从原 L0 的九条主枝、45 条侧枝和 225 个短梢端点出发。最高点统一为 12.473769 米。L0 保留原木质顶点、根趾和 900 枚梢端单叶。L1 保留原中档树干和根趾。L2 以原 L2 树干为准，L3 和 L4 共用原 L3 树干。中、远档的主分叉经过原来的接点。
- [canopy.py](canopy.py) 按原生长顺序给 900 片叶簇编号，从零开始。L0 到 L2 都保留这些起点，`OPEN` 选出 56 片斜看时特别长的叶簇，各自沿两段细轴分为三个较短的小簇，继承同一图格和相位。沿湖长焦下，西侧亮冠的 566、574、576、579 等曾形成交叉亮片，东侧暗冠的 664、666、675、676、679、695 一带曾形成几道直立暗片。按两个朝向逐枝复核后，`TWISTS` 记录 21 处小梢的滚转角（弧度）和末端横移占原簇宽度的比例。西株原簇 568 的斜向长片拆成三梢，东株 675 的末梢改向左侧开口。两簇最外一梢的局部偏移以米计。东株 675 最外梢的中间一排在 L2 至 L4 也保留两个顶点，每档多两个三角形，避免枝梢弧顶在换档时变直。
- L3、L4 主要按相邻侧枝的间距、朝向与外轮廓保留 668、379 个原叶簇位置，其中 46、31 处继续使用三梢。每个原端点至少各保留两片、一片。`BANK` 是两株固定的局部观测方向，供制作用的选片评分。运行时所有叶簇随树变换。远档略放宽叶簇，近树顶逐步减弱。
- 树皮、叶簇、单叶用材质 32、33、43。保留原图集和叶簇的 `wl_part`，原树皮的逐顶点半径转换成每面平均值。`wl_color` 在 1 截顶再量化为字节，因此少数高光可能收弱。风、积雪和季节着色由程序计算。

|档位|旧三角形|新三角形|新顶点|WLM 字节|
|---|---:|---:|---:|---:|
|L0|16,838|17,958|30,532|1,436,820|
|L1|2,552|7,232|11,624|551,788|
|L2|800|3,524|6,490|301,932|
|L3|140|2,323|4,693|215,640|
|L4|10|1,625|3,323|152,464|

这套网格共 2,658,644 字节，两株共用一份。分档检查按投影距离 8、21、46、126 与交换半宽比例 0.100。焦距和株高会改变切换地点，应在实际程序沿同一条路径复核。

## 编辑与复导

打开母版，在集合 `L0 · 临岸常绿树` 至 `L4 · 临岸常绿树` 中只开启所要检查一档的视口和渲染。两台相机“隔荷塘”和“侧后方”分别近似东、西两株对同一观察者的朝向。Blender 局部坐标按东、北、上排列，单位为米。改形时可单独选取主干与侧枝、短枝与尖梢、同位叶簇、疏展叶簇、芽端单叶。细轴和叶簇要一起校对，保持梢基相接、原图格 UV、材质、`wl_color`、`wl_part` 及 `wl_asset`。打包图像只有程序生成的枝叶图集，预览用日光与相机不导入场景。

以下命令从仓库根目录运行，复核使用 Blender 5.3.1 和带 NumPy 的 Python 3。日常手改保存后可以直接复导。未改动的母版已核对五份运行网格与审计，逐字节相同。手改后应查看差异，另存新审计。

```sh
D=build-quay/direct
mkdir -p "$D"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P final/tools/studio/unpack_masters.py -- final/art "$D/inspect" botany/Quay.blend
python3 -B final/tools/studio/cook.py "$D/inspect/interchange" "$D/studio" "$D/audit"
for i in 0 1 2 3 4; do
  cmp "$D/studio/botany/qy-quay-$i.wlm" "final/assets/studio/botany/qy-quay-$i.wlm"
  cmp "$D/audit/botany/qy-quay-$i.json" "final/art/audit/botany/qy-quay-$i.json"
done
```

## 从原树重制

[extract.cpp](extract.cpp) 单独调用原生长规则并提取程序图集，无需启动游戏。以下以 macOS、Apple Clang 与 GLM 1.0.3 为例，按本地安装位置调整头文件路径。使用新目录。[stock.py](stock.py) 依原结构读取枝序，若原型拓扑变化会报错。[make.py](make.py) 通过 [atelier.py](../../atelier.py) 写入母版。重制只恢复本轮修形，不包含此后直接在母版中的编辑。重新保存会改变母版摘要，重制后比较的是五份网格。

```sh
S=final/art/botany/landing/quay
D=build-quay/rebuild
mkdir -p "$D"
c++ -std=c++17 -O3 -DNDEBUG -Iinclude -Ifinal/include -Ifinal/westlake \
  -isystem build-real/vendor/glm-1.0.3 -Wl,-dead_strip "$S/extract.cpp" -o "$D/extract"
"$D/extract" "$D/raw"
python3 -B "$S/check.py" "$D/raw" final/art/botany/Quay.blend final/assets final/art/audit
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$S/make.py" -- final/art/botany "$D/raw" "$D/remade"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  "$D/remade/Quay.blend" -P final/tools/studio/export.py -- "$D/wlx"
python3 -B final/tools/studio/cook.py "$D/wlx" "$D/studio" "$D/audit"
for i in 0 1 2 3 4; do
  cmp "$D/studio/botany/qy-quay-$i.wlm" "final/assets/studio/botany/qy-quay-$i.wlm"
done
```

[check.py](check.py) 核验母版和网格摘要、CRC、材质、每面相位、原干和冠高，并按叶簇相位与图格下沿中点回查原短梢。五档各找回 225 个着生点，最大偏差约 0.000954 毫米。退化、重面、反向法线、零面积 UV 和 UV 修补均为零。

## 实机复核

使用 [Inlet 公开变焦路线](../inlet/retreat.py) 的前 380 帧和续段末 120 帧。采集需要已装配运行网格的程序，读帧另需 Pillow。保留 `frames/stations.csv` 和原始 PPM。两组均为 1920 × 1080，垂直视角由 9° 增至 57.28°。

```sh
S=final/art/botany/landing/quay
D=build-quay/film
EXE=build-real/bin/CGFinalProject
mkdir -p "$D/art/frames" "$D/eco/frames"
python3 -B "$S/../inlet/retreat.py" --stations zoom > "$D/route.txt"
python3 -B "$S/../inlet/retreat.py" --stations tail | tail -n 120 >> "$D/route.txt"
"$EXE" --hidden --silent --no-vsync --clean --width 1920 --height 1080 \
  --slate "$D/route.txt" --survey "$D/art/frames"
"$EXE" --hidden --silent --no-vsync --clean --width 1920 --height 1080 --eco \
  --slate "$D/route.txt" --survey "$D/eco/frames"
python3 -B "$S/compare.py" "$D/art" "$D/eco"
```

[compare.py](compare.py) 以第 335 帧为基准。西侧窗口左上角在 (648,399)，宽 138 高 124。东侧窗口在 (791,378)，宽 156 高 142。每一帧把相同视线映射回上一帧，用双线性插值补偿变焦，按 RGB 字节的 0.2126、0.7152、0.0722 加权求亮度。下表取两个窗口内各 4 × 4 像素块的平均亮度之差，再求绝对值的均值。帧号为变化后的第一帧。

|画质|新帧|窗口|旧模型直接换档|旧模型渐变|新模型渐变|
|---|---:|---|---:|---:|---:|
|普通|336|西|30.85|4.44|4.80|
|普通|341|东|28.34|2.80|3.45|
|节能|244|西|31.86|3.71|3.63|
|节能|247|东|28.66|3.27|4.60|

旧模型单独启用渐变也能降低当帧的突变。新枝的收益主要在整个变焦过程，尤其是第 40–89 帧，在天空前保留原 L0 的冠顶和梢间空隙，减轻交叉长片和大片网状透叠。表中的局部亮差用来检查突变，无法代替对形态的观察。
在第 54–65 帧放大观察东侧最靠近橙树的上伸小梢，保留 675 的中间一排后，梢顶与蓝天之间不再出现此前的整排半透明网点。
第 46–56 帧橙树左下的 737 号簇曾出现明暗波动。两个档位都能追踪到相同叶簇，复核时应同时查看投影阴影。

除了旧跳变位置，还应复看普通档在第 52、59、223、236 帧附近及节能档在第 11、20、127、148、460、481 帧附近的过渡。相邻帧还包含风动、阴影和抗锯齿差异。贴到冠内侧枝时仍可见局部薄片和图集放大，逆光积雪时尤其明显。这两株按邻树尺度校准，保留了园路和湖面正常观察距离下的原骨架。
