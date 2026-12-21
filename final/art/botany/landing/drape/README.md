# 东桥垂柳

[Drape.blend](../../Drape.blend) 只替换东桥旁一株旧柳，导出 `botany/qy-drape-0` 至 `botany/qy-drape-4`。场景保留原实例的树位、朝向、比例、风相、季相、下部碰撞及植穴。其他柳树仍用 [Grove.blend](../../Grove.blend)。[LotusGrove.inl](../../../../westlake/flora/LotusGrove.inl) 的 `Curtain` 记录了该株的旋转和着色。引擎东、上、南坐标为（−1644.161743，0.9017458558，−855.8101807）米，绕正 Y 轴 −0.245 弧度，倍率 1.40074122。实例参数依次为 0.584、0.5085780621、−3、36。母版中保留单株局部坐标和米制单位，运行时只施加一次实例变换。

## 形态依据

12 月现场照片尾号 1566 和 1575 中，桥边枝梢与背后暗绿树重叠，天空和远岸的空隙可辨。1558 的这个树位在左缘之外。照片支持稀疏程度和季节氛围，无法还原具体分叉、树龄、品种和根下结构。此处按原作的垂柳类处理。照片只作在地对照，工程不包含照片或从照片提取的贴图。

[北卡罗来纳州立大学的垂柳资料](https://plants.ces.ncsu.edu/plants/salix-babylonica/)展示长垂枝、柳叶与开裂的树皮。[俄勒冈州立大学的形态资料](https://landscapeplants.oregonstate.edu/plants/salix-babylonica)描述细长下垂的枝和互生的狭披针形叶。姿态参考这些特征，保留旧干的弯曲、根肩纹理和根趾。主杈节位、树冠偏向和地面接点均继承自项目原树。具体侧芽、梢端弯曲和存叶位置是模型补全。

近档含叶的静止外包络，按实例倍率换算，根位以上约 9.02 米，顺树冠长边宽约 14.15 米，原模型为 9.07 米和 14.41 米。树冠向水面一侧展开。主枝起段上托，在主杈和端杈间转平，靠水一边的长梢下压，内侧留出看得见树干、桥和远岸的间隔。16 条主枝保留原来的起点、两个中间节点与末端。侧枝从不同位置分出，半径由约 16 毫米收至约 3 毫米，下接更细的长梢，尺寸指母版局部空间。

[stock.py](stock.py) 读取原有 [Tree.willow](../../arbor.py) 的枝序、端点、染色和掉叶标识。[drape.py](drape.py) 在每个原主枝节点之间插值，按 `SOCKETS` 将重叠的侧芽分到同一母枝上，再按 `ARCHES` 调整几条向外弯下的侧枝。近档 144 条次枝各带 6 条末梢。最小实体单元是生在细梗上的互生狭叶，按实例倍率长约 7.4 至 13.4 厘米。远处用带曲率的枝叶图格表现若干梢。树皮、叶簇和单叶沿用材质 32、36、43。原图集、季节权重、风和阴影代码继续共用。入冬较早的这株，纯秋比例下 L0 保留 29 组垂枝叶、3 组梢头叶和 26 片独立叶。黄绿色与浅橄榄色的位置由原有相位和色调决定。纯冬时只露出木质枝架。

[bridges.py](bridges.py) 用从零开始的主枝、次枝和梢号记录局部修形。7.7 与 1.4 两处梢头去掉原来不合叶形的宽叶图格，改由现有柳叶图格沿次枝错开。1.1.4、7.4.5、12.2.4 和 8.2.2 的原长片拆成各 3 至 6 个更短的带弧度叶簇。每个短簇着生在原轴上，保留原组的掉叶标识与基色。0.2、3.2、7.6、0.4 和 3.7 五处侧枝的末梢先顺母枝切向略伸再下垂，保留各自终点。近梢的若干接头用两条窄面相交，以免侧视时消失。远档仍按原枝序取子集，不在整树加叶。

## 编辑和复验

在 Blender 的 `03` 集合查看整体，若要编辑则隐藏预览、打开 `01` 集合并只显示所需一档。干、骨架、侧枝、下垂枝、柳梢叶簇和近档单叶各自可选。普通梢头仍由 `02` 集合的几何节点样片生成。只导出标记 `wl_asset` 的对象。修形时联动梗与叶簇的接点，保持 `wl_part`、`wl_color`、图格边距和 UV 根部方向。使用自己的新目录，避免覆盖母版手改。

下列命令在仓库根目录执行，复核使用 Blender 5.3.1 和安装 NumPy 的 Python 3。第一组从保存后的母版直接导出。未修改的母版应得到相同的网格和审计。

```sh
S=final/art/botany/landing/drape
T=final/tools/studio
D=build-drape/direct
mkdir -p "$D"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$T/unpack_masters.py" -- final/art "$D" botany/Drape.blend
python3 -B "$T/cook.py" "$D/interchange" "$D/studio" "$D/audit"
python3 -B "$S/check.py" final/art/botany/Drape.blend final/assets/studio \
  "$D/studio" "$D/audit" "$D/interchange"
for i in 0 1 2 3 4; do
  cmp "$D/studio/botany/qy-drape-$i.wlm" "final/assets/studio/botany/qy-drape-$i.wlm"
  cmp "$D/audit/botany/qy-drape-$i.json" "final/art/audit/botany/qy-drape-$i.json"
done
```

第二组从原树和已打包的程序图集重新生成。重制会改变母版文件摘要，直接在新版母版中的手改也不会自动回写到脚本。这里比较五份运行网格。每档的 CSV 按主枝、次枝、细梢、掉叶标识列出母枝接点、梢基和末端，坐标为东、北、上。要单独检查 0.2 枝，可用新输出位置，为 [make.py](make.py) 追加 `--specimen 0 2`。

```sh
S=final/art/botany/landing/drape
T=final/tools/studio
D=build-drape/rebuild
mkdir -p "$D"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  final/art/botany/Grove.blend -P "$S/atlas.py" -- "$D/leaf.rgba"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$S/make.py" -- final/art/botany "$D/leaf.rgba" "$D/remade"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P "$T/unpack_masters.py" -- "$D/remade" "$D" Drape.blend
python3 -B "$T/cook.py" "$D/interchange" "$D/studio" "$D/audit"
python3 -B "$S/check.py" "$D/remade/Drape.blend" final/assets/studio \
  "$D/studio" "$D/audit" "$D/interchange"
for i in 0 1 2 3 4; do
  cmp "$D/studio/botany/qy-drape-$i.wlm" "final/assets/studio/botany/qy-drape-$i.wlm"
done
```

[check.py](check.py) 核对源文件摘要、网格摘要与 CRC、逐面相位、材质、原主干全部顶点属性和各档季相标识。五档主干与原树逐三角形一致，审计中重叠、退化、反向法线和零面积 UV 均为零。直接复导的五份网格和五份审计、脚本重建后的五份网格都通过原文件比对。

|档位|原三角形|现三角形|顶点|主干三角形|秋季叶簇组数|网格字节|
|---|---:|---:|---:|---:|---:|---:|
|L0|49,925|55,966|57,581|2,540|32|2,974,876|
|L1|15,723|18,587|19,078|1,233|28|986,208|
|L2|6,553|7,497|9,549|273|25|471,968|
|L3|2,568|3,002|4,647|136|17|221,948|
|L4|629|833|1,365|85|4|64,640|

五档运行网格共 4,719,640 字节，无新增运行纹理。原柳仍供其他实例使用。

## 现场复核

固定 [六个机位](views.txt)，1920 × 1080，4 倍多重采样。第一轮用原图集与原色，先在 Blender 素面和着色预览核对主弧，再在程序中看相同的天空和亭后枝。第二轮处理宽叶团与贴镜长叶网，第三轮处理露出的邻枝转角及侧移中持续成管的一束叶。

- `inlet-walk` 右侧（1842，241）原有硬三角改为下弧。沿原点转向桥边时，前 25 帧原本藏在叶团后的另一处剪角也已顺承。
- `curtain-air` 的（1290，267）及 30 帧每秒侧移第 75 至 175 帧，中上方的连续叶管拆成错落的短簇。第 158 至 169 帧可看见相邻簇的透空，未见整片闪灭。
- `curtain-gap` 的（452，228）、（652，119）和（526，272）对着蓝天。第 250 至 350 帧转到树下时，原有锐角改成顺枝下垂。第 284 至 295 帧能辨认粗细承接。
- `curtain` 中景仍保留树冠内侧的大开口。`curtain-side` 检查夏季层叠，`curtain-fog` 检查冬季枝架。极细末梢对亮天仍有亚像素断续，斜向可辨同一图格的小叶重复。这里保留疏落的秋梢，未继续加叶遮盖。

[card_area.py](card_area.py) 用现有实例参数、常天气近似风和相机表，将 L0 的材质 36 三角形裁到近面和画幅后累加面积，重叠部分重复计数。它估算透明图格可能覆盖的片元量，未计深度遮挡、透明度裁切、抗锯齿、阴影与倒影，无法直接推算帧时间。程序实际选档也可能更低。以六视图的 `stations.csv` 运行下式。

```sh
python3 -B final/art/botany/landing/drape/card_area.py \
  build-drape/views/stations.csv final/assets/studio final/assets/studio
```

|视图|原叶面累计投影像素|修后叶面累计投影像素|
|---|---:|---:|
|inlet-walk|120,083|95,237|
|curtain|746,973|795,291|
|curtain-air|1,789,366|2,241,128|
|curtain-gap|706,723|753,456|
|curtain-side|32,469,549|31,196,726|
|curtain-fog|0|0|

近处仰看 `curtain-air` 的透明承载面积上升约 25%，是分开朝向、保住侧视叶形的代价。夏季侧视累计面积略降，但整株叶量大，仍需控制运行时过绘。
