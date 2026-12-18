# 曲院风荷 · 树、荷与岸

本页记录曲院的 B4 样板。十景推广后的母版清单、复拍命令和验证数据见[植物、岸脚与林缘复核](Review.md)。

先在程序中看 `K1A1575` 双檐与右侧暗冠，换 `K1A1566` 看荷塘轮廓，换 `K1A1558` 看两处短拱，再从 `O02` 和 `T02` 的反方向判断是树冠、残荷、桥台还是水面在遮挡。下文的近景机位只是观察点。程序里没有按镜头替换模型或裁剪树枝的逻辑。

## 母文件和修改路径

|文件|如何编辑|与程序的连接|
|---|---|---|
|[Marsh.blend](Marsh.blend)|浮钱、展叶和折叶、三种立叶、三种残叶、两种断梗、卷叶与重瓣荷花。近档的大叶在形态键中保留叶缘下垂、侧褶。|`Marsh.inl` 用水位作为原点，`Ponds.inl` 管荷塘分区、长梗和留空。相邻荷叶按根茎块而非平面平铺。|
|[Grove.blend](Grove.blend)|直干与偏锋两株高杉，撑檐、长枝两株阔叶，垂柳与浅金小乔。近档可调根颈。改叶簇时在原型集合内改叶面，在树冠点云内改 `spray_turn`、`spray_size`、`spray_out`。|`LotusGrove.inl` 沿用首轮根位、朝向和碰撞半径。枝干渐细，树下侧有悬枝，主冠外伸少量细梢。冠面法线由 Geometry Nodes 设置。|
|[Bank.blend](Bank.blend)|薄层矶石、斜裂坡石、双肩坡石、水脚砾和三种草丛。近档石块有临水坡面、顶面错层形态键。|`Shore.inl` 和 `GardenEdge.inl` 跟随地形的水线三角边。原岸石和灯心草局部迁移，水下补脚、坡面加草，保留步道、引桥与洞口。|

进入集合 01，打开对象所在分档的眼睛，暂时关闭 03 展台可避免双影。母件在原点重合，单独显示所改物种即可。02 是 Geometry Nodes 使用的源叶簇，03 是错开摆放的检查实例，04 有正背、俯视和单株相机。导出器只读取带 `wl_asset` 的求值对象。显示开关只管检查，勿从活动视图层排除母件。改 L0 之后单独核对 L1 到 L4，保证根部和主梢在换档时连续。

全程米制。Blender 东、北、上进入程序时变为东、上、南。UV 不翻转。浮点色属性 `wl_color` 提供颜料和局部明度，`wl_part` 在叶簇内保持常数。枝叶第二个 U 周期复用程序已有的 16 格图集，额外启用锯齿边缘和角部裁剪。叶簇彩色、投影和倒影使用同一透明度函数。树冠的贴图副本已经打包到母文件，检查不依赖照片。程序里的单叶也有独立几何。荷叶用有正背面的薄片、起伏主脉、缺口和叶缘，细脉、蜡面与雨珠由表面程序补充。曲院中的实石走实体材质 15/241，五档投影、遮雨与切线同时启用。

### 编辑后复导

在工程根目录运行。下例只产出一套独立候选文件，便于与现用资产逐个比对。需要 Blender、支持 NumPy 的 Python。按母文件分别运行，保留单线程导出。

```sh
BLENDER=/Applications/Blender.app/Contents/MacOS/Blender
ROOT=build-studio/botany/review
for book in Marsh Grove Bank
do
  "$BLENDER" -b -t 1 --factory-startup --python-exit-code 1 \
    "final/art/botany/$book.blend" -P final/tools/studio/export.py -- "$ROOT/wlx"
done
python3 final/tools/studio/cook.py "$ROOT/wlx" "$ROOT/studio" "$ROOT/audit"
```

提交到运行目录时沿用全场景的导出、清单和打包步骤。候选中的 `studio/botany/` 对应 `final/assets/studio/botany/`，`audit/botany/` 对应 `final/art/audit/botany/`。需要从头另建一株时可运行 `-P final/art/botany/cultivate.py -- lotus 新文件.blend`，岸石用 `bank`，岸树用 `trees` 并附加 `--atlas 检查目录/branch-atlas.rgba`。新建脚本拒绝覆盖文件。保留手工修形时从现有母文件复导。

## 实机和诊断

[stations.txt](stations.txt) 包含荷花、叶背、卷叶、残梗、树根、桥下、水脚与季节对照等 17 个检查点。[wind.txt](wind.txt) 是雨中两时刻的三组对照。[gl.csv](validation-B4/gl.csv) 记录这次样板的 28 张原生 GL 采集，含机位、季节、时间、帧尺寸、三角形提交、渲染器二进制和图像摘要。后续全场景整合会改变图像摘要。以下命令会在本机构建目录存在且已配置完毕时复查。拍照用的 Python 还需要 Pillow。

```sh
B=build-atelier-botany
R=build-studio/botany/recheck
cmake --build "$B" --target CGFinalProject westwalk_check
mkdir -p "$R"
cat final/art/botany/stations.txt final/art/botany/wind.txt > "$R/slate.txt"
python3 final/tools/studio/retake.py "$B/bin/CGFinalProject" "$R/gl" \
  K1A1575 K1A1566 K1A1558 O02 T02 --slate "$R/slate.txt" --size 1280x720 --trace
python3 final/art/botany/bank_probe.py --build "$B" "$R/probe"
python3 final/art/botany/checks.py "$R/probe" "$R/check"
```

`bank_probe.py` 读取链接当前 orchard 的场景并调用与 GLSL 同源的顶点核，保存五档网格、局部种植、地形水线、受风样本和简单投影。每次使用空的新目录。另有首轮源码和匹配的库时，用 `--src 首轮目录 --build 首轮构建目录` 单独生成基线，再给 `checks.py` 追加 `--baseline 基线检查目录`。CPU 植物投影只考虑植物间遮挡和最近纹素，不含建筑、水、深度历史、抗锯齿、多级采样与倒影。拍照结论以实际 OpenGL 为准。

### B4 定量记录

* [原型](validation-B4/specimens.csv) 按 26 种、各五档读取，合计 130 个网格。L0 共 303149 个三角形，L4 共 5768 个，均为每种原型各一份。实际帧提交量见实机表。母文件内的顶点法线、同面重叠、退化面和 UV 折叠检查均无报错。
* [轮廓](validation-B4/pond.csv) 按每列命中荷塘的像素数取中位数。1566 从 100 降至 82，1575 从 194 降至 162，1558 从 27 降至 17，盛夏 T02 保持 293。1575 仍有 1066 列命中，但上沿高度的九十分位与十分位之差从 34 增至 42 像素。主要变化是打薄原本连续的残荷带，把梗间空水和折叶高低差还给画面。
* [触地](validation-B4/contact.csv) 检查 397 块石的全部 1985 个实例分档。每个实例在地形高度函数的两侧都有顶点，五档均有原生切线、投影和遮雨标记。未据此推断每个石底都与地表严丝合缝。
* [风动](validation-B4/motion.csv) 采样夏、秋雨天的近档。2.15 与 3.97 秒间 2570624 个顶点样本没有单独消失或越出运行时包围球，柳枝叶组夏季峰移 0.202 米，树干根部与石材位移为零。下垂叶片可能低于对象原点，`below_origin_peak_m` 对树干才代表根部。两时刻的抽查无法排除所有连续镜头的换档跳动。

## 证据与未定项

1558、1566、1575 原片和 T02、O02 列为主参照，新增图片用于树皮、逆光、冠隙和水脚细度。1558 的两种裁切解释均留在 [树梢交会表](../../tools/westlake/camera-audit/reference/lotus_trees.csv)，与 1566 配对的四个树梢高差中位数分别约 0.651 和 2.598 米。这些点参与了拟合，不能充当独立验收点，也不能由树梢反推出精确树根。1575 检查双檐前的暗冠比例和左侧负空间。T02 和 O02 检查另一方向的枝叶与平台露出。靠东桥的垂柳在夏季能读出水侧枝条，秋季照片的同一方向柳帘很弱，保留根位并降低落叶期长梢附叶率。树龄、冠内分叉、荷塘底泥、水下岩脚均保留为可调造型。树种名称只作模型家族标记。

另参考[杭州日报 2023 年 6 月曲院荷塘报道](https://www.hzzx.gov.cn/content/2023-06/18/content_8560076.htm)的沿水道种植线索、[浙江在线 2025 年 5 月曲院报道](https://zjnews.zjol.com.cn/yc/qmt/202505/t20250523_31011755.shtml)的初荷季相，以及[浙江在线 2024 年 12 月西湖报道](https://zjnews.zjol.com.cn/yc/qmt/202412/t20241217_30714955.shtml?mode=m2pc)的冬季物候。后者没有精确校准到本塘。上述外部资料只用作参考，没有打进资产、纹理或程序。
