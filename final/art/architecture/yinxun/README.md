# 迎薰阁东次间、六级踏步与邻檐

从曲院茶台面向入口，左次间是重点。构造接续到右次间、通间折门和临池第一跨。东坡下檐中央为 27 垄筒瓦和 26 道仰瓦，从中央接至东南与东北角脊，合计 45 垄筒瓦和 44 道仰瓦。北面另有 [39 垄筒瓦和 38 道仰板](court/north_return/README.md)，在两端角脊收口。角梁、屋面曲线和上层沿用首轮。茶舍南檐从西南角接到东南角，粉墙压顶随同接续，见[邻檐的装配与验证](court/README.md)。

## 现场依据与编辑范围

实拍 1575 可辨柱列、偏红格扇、断续短棂、外倾折栏与瓦列。1566 补充斜脊、向阳白台和桥的位置，1558 仅辅助核对遮挡。私人原片只在本机对照。首轮形制与校准见 [Quyuan.md](../Quyuan.md)。照片不足以识别木种、涂层、铜件尺寸、瓦当花纹、石缝工法和磨耗。以下细部按构造推定，毫米数来自模型。瓦当八瓣浅纹没有历史纹章含义。

直接打开 [QuyuanPavilion.blend](../QuyuanPavilion.blend)，搜索「东次间」。在编辑模式下将光标移到一根格条、一块石料或一列瓦上，按 L 选择相连网格。旧件换料可查找带 `QY-` 前缀的材质槽。请保留活动 UV、点色 `wl_color`、材质属性 `wl_kind`、`wl_part`、`wl_srgb` 和对象的 `wl_asset`。

- 局部 +X 指向门外，面向门时右侧为 +Y，地板 Z=0 对应水面上 2.005 m。东门柱轴心 (2.994, ±1.319493)，角柱 (2.994, ±3.307)。临池首扇旁的南柱轴心 (1.305384, −3.307)，柱身高 3.368 m。保留根变换、80 集合的行走代理和 90 集合的定位。
- 96 集合含 `East.bay` 等十台相机，选中后按 Ctrl + 数字键盘 0 切换。画幅 1920 × 1080。其他特写见[实机机位](../../../tools/studio/quyuan2/stations.txt)。`preview.py` 输出 1152 × 648 的形体预览。匾额由程序另行挂接，真实贴图、光照缓存与环境在 OpenGL 中合成。
- 阁楼和白台对应 `qy-s`、`qy-m`、`qy-d`、`qy-f` 四个累加层。茶舍和粉墙来自 [QuyuanTerrace.blend](../QuyuanTerrace.blend)，对应 `quay-` 的四层。独立匾额 `qy-board` 不在这八个导出件和统计中。层级与位置见 [LotusCourt.inl](../../../westlake/architecture/LotusCourt.inl)。

## 材料与米制 UV

| 部位 | kind / part | 制作依据与展开 |
| --- | --- | --- |
| 柱身、梁架、格扇与地板 | 5 / 501–503 | U 顺木纹。圆柱略收分，U 从柱底上行，V 沿周长，接缝转向内侧。斜接压线按切后长度展开。长竖棂比横条厚约 10 mm |
| 端面、深绛漆与椽端 | 5 / 504，6 / 505、506 | 端木单独平投。柱底护脚收进漆线。椽端保留红漆 |
| 旧瓦与瓦当 | 7 / 507、508 | 旧坡、垄下基面与粉墙顶用 507。阁楼东檐、茶舍南檐和粉墙瓦当正面单独投影，收口与滴水用 508。粉墙和茶舍勾头端面的 UV 各自旋转 |
| 阁楼东坡筒瓦、板瓦 | 7 / 518、519 | 中央与两翼共用瓦道轴距 227.91 mm。U 从檐口沿中线向上累计，经过搭口继续增长。V 跨过弧面，各列独立起点。两类搭口分别抬高 9–13 和 6–9 mm |
| 阁楼北坡筒瓦、仰板与瓦当 | 7 / 537、538、539 | 轴距 231.5 mm，U 顺坡，V 向局部 −X。勾头和滴水单独按 539 着色 |
| 茶舍南檐筒瓦、仰瓦 | 7 / 535、536 | 轴距 240.3 mm，U 从口沿顺坡向上，V 向局部 +X。独立于阁楼东坡与粉墙 |
| 茶舍两面山檐 | 7 / 540–542 | 沿原 238.68 mm 轴距。瓦当、滴水和底灰面西 540、东 541。新筒瓦断面与薄搭口用 542，U 顺坡，V 跨弧 |
| 柱础 | 4 / 509 | 方础、覆盆、护脚逐层承接。圆肩按连续周长展开，避免分段跳纹 |
| 踢面与灰缝、踏面、鼻口 | 4 / 510–512 | 六级总高 787 mm，每步进深 282 mm。U 沿踏宽、以中心为零，V 自鼻口向内增大、向下为负。纵缝宽 4 mm，填灰随鼻口和下返连续转折。埋入的侧封面按 XZ 重投 |
| 象眼石、压顶与落头石 | 4 / 513 | 斜压顶落在侧石上，前端收进落头石。侧面增加受光截面，压顶下保留阴影 |
| 搭手与门边 | 5 / 514 | 上缘圆转。入口及临池坐槛处磨光较多，封窗前较弱 |
| 铜件 | 9 / 515–517 | 固定件、暗铜底板和握持面分开。侧扇为穿环，折门沿用直执手，座孔相距 96 mm |

纹理见 [BaySurfaces.blend](../../sources/quyuan/BaySurfaces.blend)，运行时着色见 [relief.glsl](../../../assets/shaders/relief.glsl)。东阶后的灰泥保持 `kind=8`、`part=-1` 和原 UV。Blender 中的粗糙度用于预览。

## 在实机里检查表面

- `wire`、`wire-right`、`twin` 从门环正反两侧看。`handBrass` 的抛光集中在下垂环下半圈和直执手中段。底板在固定眼后留暗斑。穿环向内反射时，先判断视线是否落在近处铜板，再混入檐下环境。铜环极细的曲面以多重采样覆盖点处的法线着色，避免像素中心落到三角形外时出现孤立亮点。若把 517 换成多色合金，需先扩充 `coveredDetail` 的传递方式，当前 517 使用统一底色。
- 分别比较 `roundel` 与 `roundel-wet`、`roundel-dusk` 与 `roundel-rain`。前一对日间，后一对黄昏。用 `--runoff` 沿茶舍内折边、南坡瓦沟、阁楼翼角、东坡和八瓣勾头横移。用 `--north-return` 经北坡勾头回到双层檐下。[六处取样点和通道](../../sources/quyuan/README.md)与实际瓦垄共用屋面方向。受雨量沿筒瓦坡度渐变，雨滴抵达弧肩后减弱。内翻面按原始外法线压低湿膜和天光。若移动檐口，需同步核对 `eaveTile`、`porchReflection`、檐口朝向及 508、539–542 分区，重新烘焙可见度。
- 瓦背不应整片变白，正面仍能辨认搭口和浅纹。实拍用于判断天空下的瓦肩、搭口和檐下暗面。雨膜、铜件磨损和局部照度强弱是制作推断。老画面中原有的雨丝和前景亮滴仍可能掠过镜头。

## 从母版导出

在仓库根目录运行。使用 Blender 5.3.1 和带 NumPy 的 Python 3。命令在新目录中导出，正式替换时需同步核对转换审计、资产清单和光照缓存。

```sh
BL=${BLENDER:-blender}
A=final/art/architecture
Y="$A/yinxun"
T=final/tools/studio
D=$(mktemp -d ./build-east-XXXXXX)
run_bay_blender() {
  "$BL" -b --factory-startup --disable-autoexec --python-exit-code 1 -t 1 "$@"
}
for master in QuyuanPavilion QuyuanTerrace
do
  run_bay_blender "$A/$master.blend" -P "$T/export.py" -- "$D/wlx"
done
python3 -B "$T/cook.py" "$D/wlx" "$D/studio" "$D/audit"
python3 -B "$Y/verify.py" "$D/wlx" "$D/studio" --cuts --output "$D/verified.json"
python3 -B "$Y/court/verify_court.py" "$D" --output "$D/court.json"
run_bay_blender -P "$A/check_quyuan.py" -- "$A" "$D/validation.json"
run_bay_blender "$A/QuyuanPavilion.blend" -P "$Y/sight.py" -- "$D/sight.json"
run_bay_blender "$A/QuyuanPavilion.blend" -P "$Y/preview.py" -- "$D/preview" bay tread joint pull return drip
```

[verify.py](verify.py) 回读索引、CRC、坐标、法线、颜色、UV 和切线手性。`--cuts` 检查石料与灰床的侧封面，并执行 `--cove` 的下返剖面检查。模型改变后需复核取样位置、视线和步行代理。小倒角、滴水及浮纹仍有局部拉伸。

## 从首轮或中间版复演

在首轮或中间版阁楼上执行 `fit.py -- 新目录` 可补齐下表前五组。省略分组会按顺序执行剩余步骤。邻檐另用 `court/fit.py`，分别在完成前五组的阁楼和首轮茶舍上执行。阁楼用 `court/north.py` 完成东北翼，再用 `court/press.py` 细修东面下檐，最后用 `court/north_return/return_tiles.py` 接完北面。茶舍用 `court/extend.py` 将东段收至角脊，用 `court/tea_seat/plane_seats.py` 修正两山的托座，再用 `court/gable_edge/recess.py` 收进山墙顶沿，再依次用 `court/side_caps/fit_caps.py` 和 `court/side_caps/turn_courses.py` 完成两面山檐。已完成的几何在母版内手工续改。脚本拒绝重复装配和覆盖已有母版。

| 进度 | 分组 | 核对重点 |
| --- | --- | --- |
| 基础装配 | `steps wood tiles` | 阶石与侧墙接触、木纹方向、柱脚与窗扇透光、下檐搭口 |
| 侧向接续 | `wall returns south` | 折栏在墙边收柱，门片宽 446 mm、转角 1.448 弧度，临池一柱及相接短棂保留轴位 |
| 铜件 | `wire pins` | 穿环与固定眼由 36/20 段改为 48/28 段，铜板前不再穿木线。铆头、座脚 18 边，铆头封顶连续平滑 |
| 下檐 | `arcs courses` | 筒瓦保留原 8 段控制点，每列前 19 个截面增至 24 段，余下 25 个截面用 16 段。随后拆分 518/519 |
| 阶缝与下返 | `grout cove cuts` | 纵向灰床包过鼻口，消除穿缝。下返收浅，保留踏面及后端倒角。最后只重投 36 个侧封面 |
| 阁楼两翼 | [court/fit.py](court/fit.py)、[court/north.py](court/north.py) | 先向南，再向北各续 9 垄筒瓦与 9 道仰瓦。保留斜脊、椽头及其余屋坡 |
| 八瓣浅纹和滴水 | [court/press.py](court/press.py) | 以 M 层原圆心与素底复核 F 层 45 个勾头。44 块滴水原有的平面、色差与斜边保留，正面和上口增设采光点 |
| 北坡接续 | [north_return](court/north_return/README.md) | 保留原 39 处瓦当承口和椽头。转角先沿筒瓦口回折，仰板抬过灰床后收向脊底 |
| 茶舍与粉墙 | [court/fit.py](court/fit.py)、[court/extend.py](court/extend.py) | 茶舍保留 39 处檐口与椽头轴位，粉墙保留 25 处节点复用 |
| 茶舍中柱托座 | [tea_seat](court/tea_seat/README.md) | 东西坡各刨低两块木料的外肩，复查屋面净距、木料交叠与原机位 |
| 茶舍山墙收口 | [gable_edge](court/gable_edge/README.md) | 两山粉墙上缘收进瓦床，复查四个斜沿与原机位视深 |
| 茶舍山檐 | [side_caps](court/side_caps/README.md) | 东西各 27 个素瓦当和 26 片滴水，复查弧肩、搭口压入深度及三角面朝向 |

完整重建需要首轮 Git 历史。接上面命令运行，将从首轮提取两份母版，依次建立材料对照和分步装配，再与从现有母版直接导出的结果比较。

```sh
R="$D/replay"
BLENDER="$BL" PYTHON=python3 sh "$Y/court/north_return/replay.sh" "$D/north" --from-b6
BLENDER="$BL" PYTHON=python3 sh "$Y/court/tea_seat/replay.sh" "$D/north" "$D/seats"
BLENDER="$BL" PYTHON=python3 sh "$Y/court/gable_edge/replay.sh" "$D/seats" "$D/gables"
BLENDER="$BL" PYTHON=python3 sh "$Y/court/side_caps/replay.sh" "$D/gables" "$R"
for layer in qy-s qy-m qy-d qy-f quay-s quay-m quay-d quay-f
do
  cmp "$D/studio/architecture/$layer.wlm" "$R/fitted/studio/architecture/$layer.wlm"
done
```

## 实测

- 首轮对照副本只更改了 `wl_part`。接续北坡之前，样板和东面粉壁之外的 260,050 个三角形保留了首轮全部 17 列导出属性。北坡单步另查 460,128 个未改三角形。茶舍托座单步另查 216,998 个未改三角形。山墙收口单步另查 216,914 个未改三角形。山檐装配先查 210,518 个保留三角形，再查 241,666 个。以上单步检查均在展开 WLM 索引后逐角比较。两份母版合计八份 WLM 在分步装配后与保存母版的输出逐字节一致。
- 东面 4 个柱底共 160 个测点嵌入 1 mm，承面周边至少留 8.14 mm。南柱保留首轮 9 mm 坐入深度。墙侧端柱 66 点贴墙嵌入 2 mm。铜板面高出木梃 5.4 mm。直执手 68 个座杆端点均在握把内。
- 压顶 166 点与侧石交叠 13.5–14.1 mm。踏面 1,164 点最大下凹 2.86 mm。234 条探针测得灰面比邻石低 0.75–1.28 mm。下返凹深从约 15 mm 收至 7.42–9.21 mm，按踏面标高下 33 与 54 mm 两处的水平差测量。
- 中央 27 垄筒瓦口宽 148.03–153.99 mm，405 段露明弧长中位数为 142.11 mm。原通间 8 组各 1,053 条视线通过数不变。[sight.py](sight.py) 对南窗另投 15,251 条视线，`across` 穿过窗面的条数由 8,040 升至 8,375，`vault` 由 8,124 降至 8,060。
- [projection.py](projection.py) 接受 WLX 目录和一个或多个实机 `stations.csv`。加 `--tiles` 时改测筒瓦。按每段弧线 16 等分，1920 × 1080 实测机位中，固定眼、挂环、铆头、横脚和筒瓦的最大投影弦高误差分别为 0.43、0.47、0.43、0.46 和 0.47 像素。结果仅适用于已采集机位。

| 资产与层级 | 首轮三角形 | 本轮三角形 | 本轮 WLM 字节 |
| --- | ---: | ---: | ---: |
| qy-s | 21,060 | 25,690 | 1,645,724 |
| qy-m | 87,910 | 125,008 | 8,811,060 |
| qy-d | 103,404 | 244,760 | 15,265,564 |
| qy-f | 92,536 | 165,012 | 8,785,668 |
| 阁楼小计 | 304,910 | 560,470 | 34,508,016 |
| quay-s | 11,428 | 11,428 | 769,980 |
| quay-m | 64,236 | 76,214 | 4,841,292 |
| quay-d | 48,812 | 114,596 | 8,136,116 |
| quay-f | 21,332 | 14,816 | 1,026,636 |
| 茶台小计 | 145,808 | 217,054 | 14,774,024 |
| 合计 | 450,718 | 777,524 | 49,282,040 |

八层比首轮增加 326,806 个三角形和 16,192,552 字节。实际绘制调用和耗时以实机采集为准。
