# 迎薰阁东次间、六级踏步与邻檐

从曲院茶台面向入口，左次间是重点。构造接续到右次间、通间折门和临池第一跨。东坡下檐中央为 27 垄筒瓦和 26 道仰瓦，从中央接至东南与东北角脊，合计 45 垄筒瓦和 44 道仰瓦。角梁、屋面曲线和上层沿用首轮。茶舍南檐从西南角接到东南角，粉墙压顶随同接续，见[邻檐的装配与验证](court/README.md)。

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
| 旧瓦与瓦当 | 7 / 507、508 | 旧坡、垄下基面与粉墙顶用 507。瓦当正面单独投影，收口与滴水用 508。粉墙和茶舍勾头端面的 UV 各自旋转 |
| 阁楼东坡筒瓦、板瓦 | 7 / 518、519 | 中央与两翼共用瓦道轴距 227.91 mm。U 从檐口沿中线向上累计，经过搭口继续增长。V 跨过弧面，各列独立起点。两类搭口分别抬高 9–13 和 6–9 mm |
| 茶舍南檐筒瓦、仰瓦 | 7 / 535、536 | 轴距 240.3 mm，U 从口沿顺坡向上，V 向局部 +X。独立于阁楼东坡与粉墙 |
| 柱础 | 4 / 509 | 方础、覆盆、护脚逐层承接。圆肩按连续周长展开，避免分段跳纹 |
| 踢面与灰缝、踏面、鼻口 | 4 / 510–512 | 六级总高 787 mm，每步进深 282 mm。U 沿踏宽、以中心为零，V 自鼻口向内增大、向下为负。纵缝宽 4 mm，填灰随鼻口和下返连续转折。埋入的侧封面按 XZ 重投 |
| 象眼石、压顶与落头石 | 4 / 513 | 斜压顶落在侧石上，前端收进落头石。侧面增加受光截面，压顶下保留阴影 |
| 搭手与门边 | 5 / 514 | 上缘圆转。入口及临池坐槛处磨光较多，封窗前较弱 |
| 铜件 | 9 / 515–517 | 固定件、暗铜底板和握持面分开。侧扇为穿环，折门沿用直执手，座孔相距 96 mm |

纹理见 [BaySurfaces.blend](../../sources/quyuan/BaySurfaces.blend)，运行时着色见 [relief.glsl](../../../assets/shaders/relief.glsl)。东阶后的灰泥保持 `kind=8`、`part=-1` 和原 UV。Blender 中的粗糙度用于预览。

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

在首轮或中间版阁楼上执行 `fit.py -- 新目录` 可补齐下表前五组。省略分组会按顺序执行剩余步骤。邻檐另用 `court/fit.py`，分别在完成前五组的阁楼和首轮茶舍上执行。阁楼用 `court/north.py` 完成东北翼，再用 `court/press.py` 细修东面下檐。茶舍用 `court/extend.py` 将东段收至角脊。已完成的几何在母版内手工续改。脚本拒绝重复装配和覆盖已有母版。

| 进度 | 分组 | 核对重点 |
| --- | --- | --- |
| 基础装配 | `steps wood tiles` | 阶石与侧墙接触、木纹方向、柱脚与窗扇透光、下檐搭口 |
| 侧向接续 | `wall returns south` | 折栏在墙边收柱，门片宽 446 mm、转角 1.448 弧度，临池一柱及相接短棂保留轴位 |
| 铜件 | `wire pins` | 穿环与固定眼由 36/20 段改为 48/28 段，铜板前不再穿木线。铆头、座脚 18 边，铆头封顶连续平滑 |
| 下檐 | `arcs courses` | 筒瓦保留原 8 段控制点，每列前 19 个截面增至 24 段，余下 25 个截面用 16 段。随后拆分 518/519 |
| 阶缝与下返 | `grout cove cuts` | 纵向灰床包过鼻口，消除穿缝。下返收浅，保留踏面及后端倒角。最后只重投 36 个侧封面 |
| 阁楼两翼 | [court/fit.py](court/fit.py)、[court/north.py](court/north.py) | 先向南，再向北各续 9 垄筒瓦与 9 道仰瓦。保留斜脊、椽头及其余屋坡 |
| 八瓣浅纹和滴水 | [court/press.py](court/press.py) | 以 M 层原圆心与素底复核 F 层 45 个勾头。44 块滴水原有的平面、色差与斜边保留，正面和上口增设采光点 |
| 茶舍与粉墙 | [court/fit.py](court/fit.py)、[court/extend.py](court/extend.py) | 茶舍保留 39 处檐口与椽头轴位，粉墙保留 25 处节点复用 |

完整重建需要首轮 Git 历史。接上面命令运行，将从首轮提取两份母版，依次建立材料对照和分步装配，再与从现有母版直接导出的结果比较。

```sh
R="$D/replay"
BLENDER="$BL" PYTHON=python3 sh "$Y/court/replay.sh" "$R"
for layer in qy-s qy-m qy-d qy-f quay-s quay-m quay-d quay-f
do
  cmp "$D/studio/architecture/$layer.wlm" "$R/fitted/studio/architecture/$layer.wlm"
done
```

## 实测

- 首轮对照副本只更改了 `wl_part`。样板和东面粉壁之外的 260,050 个三角形保留了首轮全部 17 列导出属性。两份母版合计八份 WLM 在分步装配后与保存母版的输出逐字节一致。
- 东面 4 个柱底共 160 个测点嵌入 1 mm，承面周边至少留 8.14 mm。南柱保留首轮 9 mm 坐入深度。墙侧端柱 66 点贴墙嵌入 2 mm。铜板面高出木梃 5.4 mm。直执手 68 个座杆端点均在握把内。
- 压顶 166 点与侧石交叠 13.5–14.1 mm。踏面 1,164 点最大下凹 2.86 mm。234 条探针测得灰面比邻石低 0.75–1.28 mm。下返凹深从约 15 mm 收至 7.42–9.21 mm，按踏面标高下 33 与 54 mm 两处的水平差测量。
- 中央 27 垄筒瓦口宽 148.03–153.99 mm，405 段露明弧长中位数为 142.11 mm。原通间 8 组各 1,053 条视线通过数不变。[sight.py](sight.py) 对南窗另投 15,251 条视线，`across` 穿过窗面的条数由 8,040 升至 8,375，`vault` 由 8,124 降至 8,060。
- [projection.py](projection.py) 接受 WLX 目录和一个或多个实机 `stations.csv`。加 `--tiles` 时改测筒瓦。按每段弧线 16 等分，1920 × 1080 实测机位中，固定眼、挂环、铆头、横脚和筒瓦的最大投影弦高误差分别为 0.43、0.47、0.43、0.46 和 0.47 像素。结果仅适用于已采集机位。

| 资产与层级 | 首轮三角形 | 本轮三角形 | 本轮 WLM 字节 |
| --- | ---: | ---: | ---: |
| qy-s | 21,060 | 25,690 | 1,645,724 |
| qy-m | 87,910 | 120,262 | 8,415,428 |
| qy-d | 103,404 | 196,040 | 12,839,404 |
| qy-f | 92,536 | 136,864 | 8,071,252 |
| 阁楼小计 | 304,910 | 478,856 | 30,971,808 |
| quay-s | 11,428 | 11,428 | 769,980 |
| quay-m | 64,236 | 76,214 | 4,841,292 |
| quay-d | 48,812 | 114,596 | 8,136,116 |
| quay-f | 21,332 | 14,816 | 1,026,636 |
| 茶台小计 | 145,808 | 217,054 | 14,774,024 |
| 合计 | 450,718 | 695,910 | 45,745,832 |

八层比首轮增加 245,192 个三角形和 12,656,344 字节。实际绘制调用和耗时以实机采集为准。
