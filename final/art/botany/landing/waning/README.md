# 迎湖两株浅金小乔

[Waning.blend](../../Waning.blend) 是两株树共用的 L3 母版，导出 `botany/qy-honey-3`。[种植代码](../../../../westlake/flora/QuyuanDawn.inl) 的 `splitWaningCrown` 从原组取出两株，保留各自的根位、朝向、缩放、季相和飘落键。L0、L1、L2、L4 沿用 [Grove.blend](../../Grove.blend) 原型。另一个资产 `botany/qy-honey` 属于 [Underbranches.blend](../../Underbranches.blend) 中的近岸树。

|树位|引擎坐标（东、上、南，米）|原缩放|
|---|---|---|
|东|−1659.671，0.826，−888.613|0.659|
|西|−1669.579，0.697，−888.981|0.756|

对岸逆光可见沿水一带的浅金簇疏密不一，枝间能透出较暗的树冠。照片只能约束外形和亮暗分布。树种名称沿用既有模型分类，冠内分叉为推定。原 L3 的 1,039 片叶簇中，保留 635 片短梢，将 404 片较大或折叠的叶簇拆为 1,995 片短簇，沿渐细的二级枝分散倾角。同枝新簇共享原落叶相位，局部明度略有变化。全株由 4,203 增至 8,167 个三角形，原 L2 有 8,749 个。

## 在 Blender 中修形

1. 打开母版，按 Home 查看全株。单位为米，Blender 坐标为东、北、上。集合 01 中的主干和骨架来自原树，`迎湖 · 次年细枝` 承接新叶簇。名称开头为 `honey-3` 的点集保留原短梢，`qy-honey-3` 负责新梢。
2. 编辑点集时，点的位置就是梢基。调 `spray_turn` 的 XYZ 欧拉角（弧度）、`spray_size` 的各向缩放和 `spray_out` 的冠面法线。移动梢基后，从侧面核对与次年枝的衔接。保留 `wl_color` 底色、同簇一致的 `wl_part` 和树皮 32、金叶 34 的材质编号。
3. 集合 02 存放共用梢片，平时隐藏。直接改样片会影响相应的所有实例。保留 11 个几何节点修改器，导出器只读取 14 个带 `wl_asset` 的求值对象。图集已打包。Blender 只供检查形体和底色，秋季留叶、风和分档应在程序中复看。

## 复导与从头重制

以下命令从仓库根目录运行。验证使用 Blender 5.3.1 和带 NumPy 的 Python。日常修改后直接从保存的母版复导，在独立目录检查结果。

```sh
D=build-waning/direct
mkdir -p "$D"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  final/art/botany/Waning.blend -P final/tools/studio/inspect_master.py -- "$D/edit.json"
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  final/art/botany/Waning.blend -P final/tools/studio/export.py -- "$D/wlx"
python3 -B final/tools/studio/cook.py "$D/wlx" "$D/studio" "$D/audit"
cmp "$D/studio/botany/qy-honey-3.wlm" final/assets/studio/botany/qy-honey-3.wlm
cmp "$D/audit/botany/qy-honey-3.json" final/art/audit/botany/qy-honey-3.json
```

未改动的母版在本机复导后，网格和审计文件逐字节一致。运行网格有 16,109 个顶点，742,408 字节。退化、重面、反向法线检查均为零。

[regrow.py](regrow.py) 可从原树重建这次修形的起点，后续手改不会自动合并。输出目录须尚未创建。脚本按图格、形态、原相位和位置回查衔接处，偏差超过 0.1 毫米时停止。`joints.json` 的 `joints` 数组逐项保存原对象、点序号、相位、枝组种子和局部木质轴接点。重新保存会改变母版摘要，重制核对的是网格字节。

```sh
D=build-waning/rebuilt
blender -b -t 1 --factory-startup --disable-autoexec --python-exit-code 1 \
  -P final/art/botany/landing/waning/regrow.py -- final/art/botany/Grove.blend "$D"
python3 -B final/tools/studio/cook.py "$D/wlx" "$D/studio" "$D/audit"
cmp "$D/studio/botany/qy-honey-3.wlm" final/assets/studio/botany/qy-honey-3.wlm
```

## 检查分档接缝

两株沿用原五档距离。与 L3 相邻的门槛为 31 和 119，使用扣除包围半径并按镜头修正后的距离。两株各自交换邻档的采样覆盖。下表记录第一次试验中从 L3 向 L2 推近的两次换档，交换半宽取门槛的 0.112。旧形体和新形体在同一套光照下比较。此镜头没有穿过 119 的远侧门槛。

使用已带运行资产的程序复拍，采集工具另需 Pillow。新建输出目录，保留 `stations.csv` 和 `frames/mNNNN.ppm`。脚本读取未压缩的 1920 × 1080 画面，默认比较每个事件前后各两帧。可以在一个命令中按顺序传入多个采集目录，输出 `run` 从 1 开始。

```sh
python3 -B final/tools/studio/quyuan2/film.py build-real/bin/CGFinalProject \
  build-waning/bank --bank-light --fps 15 --width 1920
python3 -B final/art/botany/landing/waning/jump.py build-waning/bank --context 2
```

[公开机位](../../../../tools/studio/quyuan2/film.py) 最后 4 秒为 `bank-toward`，秋日、无游客、垂直视角 47°。[jump.py](jump.py) 把树根上方 5.5 米投到当前帧，截取 176 × 136 像素。以此深度建立平行于成像面的平面，重投影到前一帧并双线性采样。RGB 字节按 0.2126、0.7152、0.0722 加权。`mae` 是逐像素亮度差绝对值的均值，`over_32` 是差值超过 32 的像素数。下表的 `block_mae` 先分别求两帧各 4 × 4 块平均亮度，再计算块间平均绝对差。单位均按 0 至 255 计。

|树位与帧号|本帧中心|旧形体直接切换|新形体直接切换|新形体互补交换|交换时相邻前、后帧|
|---|---|---:|---:|---:|---:|
|东 0139 → 0140|1036，545|11.891|16.055|5.289|5.189，5.310|
|西 0151 → 0152|880，569|11.274|13.672|5.475|5.524，6.254|

新梢在直接切换时的变化比原版更强，互补交换后降至邻帧水平。平面只能近似补偿镜头移动，窗口仍包含叶片摆动、遮挡、邻树、景深和抗锯齿造成的差异。改动模型或阈值后请结合原速与逐帧画面复看侧缘细杆、冠内空隙和短暂颗粒。
