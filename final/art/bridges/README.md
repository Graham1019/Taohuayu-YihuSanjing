# 曲院短拱 · 桥体工作台

这里保存曲院 B2–B4 制作及检查方法。B5 的十一份母文件、接坡、性能、复拍入口和剩余误差见 [桥梁复核](Review.md)。[苏堤、白堤、岳湖与长桥](BRIDGE_SURVEY.md)另列原图出处、认桥依据与尺度限制。

从 [east.blend](east.blend) 或 [west.blend](west.blend) 打开已修形母文件。两座桥各有一组独立原点、1 米单位、局部纵轴、轮廓与相机。选中构件即可查看带倒角、法线、颜色场和形态键的原网格。[参考卡](REFERENCES.md) 列出控制点、原片幅面、其他角度和待补证部位。

## 在 Blender 中检查与修形

- 集合 01 到 05 分开存放券石、桶拱、砌体、铺装、坡栏、平桥、支承与磨损。每面 29 块券石对应三道错缝拱腹。中间键石略宽，券肩和拱脚处按手修块石轮廓退让。错缝和水线变化由实际网格承担。
- 望柱和平桥横枕有共享网格。单件大修前可先把该件转为独立副本。券脸、阶口的形态键用来调整崩边、磨圆和局部凹陷，保留未磨损轮廓。可直接改网格或调整节点和倒角宽度。保留属性 `wl_asset`、`wl_color` 和材质语义。
- Geometry Nodes 在独立石块上按桥局部高度与种子位置计算色根。两桥合计 662 个导出对象，417 个唯一网格，127 个带实时倒角，6 个有形态键。103 个对象有颜色节点，另有末端 UV 节点的 81 个对象中 5 个兼有颜色节点，使用节点的对象共 179 个。首件透孔栏板在东桥母文件中仅供核对，由 [LotusCrest.blend](../panel/LotusCrest.blend) 单独导出，在 [LotusBridge.inl](../../westlake/architecture/LotusBridge.inl) 挂接一次。改单板须回到该母文件。东桥内的只读参照为嵌入副本。
- 集合 06 默认隐藏，显示步面、连续护栏和遮雨剖面。集合 07 保存桥局部光源、专用近照及登记相机。切换竖幅或横幅时按相机属性 `image_px` 设置分辨率。[check_blend.py](check_blend.py) 以 Blender 自带投影函数核对视轴和米制变换。复验最大眼点差 0.137 毫米，桥心投影差 0.004 像素以内。该数值只衡量两套相机的计算一致性，照片识别误差另见参考卡。
- 近照 `from-pond`、`reverse`、`soffit`、`spring`、`step`、`shoulder`、`crown`、`through`、`pier`、`rear`、`walk-west` 与 [实机机位](stations.txt) 对应。Cycles 诊断图临时添加桥侧柔光，便于检查接缝。环境、反射与最终照明只在 OpenGL 中评定。

## 求值、转换、验证

在工程根目录执行。下例用 Blender 5.3.1 和含 NumPy、Pillow 的 Python 3，预设已烹制 B1 单板。修改后从母文件重新求值。导出命令不应用或保存母文件里的修改器。可选的 GLB 用于交换网格，运行时采用带语义的 WLX 转 WLM。

```sh
set -eu
B=/Applications/Blender.app/Contents/MacOS/Blender
P=python3
D=build-studio/bridges
mkdir -p "$D/out"
for K in east west
do
  "$B" -t 1 -b "final/art/bridges/$K.blend" --python-exit-code 1 -P final/tools/studio/export.py -- "$D/out/wlx"
  "$B" -t 1 -b "final/art/bridges/$K.blend" --python-exit-code 1 -P final/tools/studio/glb.py -- "$D/out/$K.glb"
done
"$P" final/tools/studio/cook.py "$D/out/wlx" final/assets/studio final/art/audit
"$P" final/art/bridges/verify.py > "$D/out/clearance.json"
"$P" final/art/bridges/optics.py > "$D/out/survey.csv"
"$P" final/art/bridges/stations.py > "$D/out/stations.txt"
"$B" -b final/art/bridges/east.blend --python-exit-code 1 -P final/art/bridges/check_blend.py -- "$D/out" from-pond spring
"$B" -b final/art/bridges/west.blend --python-exit-code 1 -P final/art/bridges/check_blend.py -- "$D/out" rear
```

B4 首批五轮单线程求值的八个 WLM 各自 SHA-256 一致。默认并发的倒角插值曾令 154 个 UV 分量出现最低位变化，最大差 0.00000191。位置、法线、颜色、切线、索引相同。当时导出的交换副本已核对 419 / 243 节点、890 / 527 图元，带顶点色、UV、法线、切线及对象 ID。B5 扩大复测次数后发现单线程也有少量 UV 漂移，故增加可关闭的末端节点。当前复现仍用 `-t 1`，见[逐件记录](evidence/uvpost4.csv)。

若只需另起草模，用 `"$B" -b -t 1 --python-exit-code 1 -P final/art/bridges/lotus.py -- "$D/out/draft.blend" east`。西桥改用新路径和 `west`。草模脚本拒绝覆盖现有文件。编辑后以母文件为准。

## 运行契约与代理

局部建模坐标为纵向、向上、跨向。Blender 存 (纵向、负跨向、向上)，cook 还原一次。桥面步行、雨遮与栏墙由 C++ 按 [short_arch.py](short_arch.py) 中的同组参数构建。几何经 `appendStudio` 接入原场景，沿 [ArchitectureViews.inl](../../westlake/architecture/ArchitectureViews.inl) 的 `lotusFront()`、`lotusRear()` 轴变换，只放置一次。

| 元素 | 运行约定 |
| --- | --- |
| 普通青石 | kind 4、part −1，米制平面 UV。材质槽和顶点场都参与底色，共用纹理来自工程烘焙层 |
| 券石与拱腹 | kind 4、part 59 正面 UV 归一化到单块。part 60 的 U 为跨向除以半宽，V 为拱线弧长（米）。横向半宽为 1.098 / 0.975 米 |
| 踏面、苔根 | kind 4、part 65.288 / 65.165 给出雪线所需半宽。连续桥面平面 UV。入水积苔 kind 15、part 241 |
| 轮廓 s | 栏孔、阶面、内膛、桥底和承重构件常驻。东 18,770 加首件 1,700，西 12,442 三角 |
| 主细节 m | 券脸与灰缝、石肩斜接、压边、柱座与桩脚。东 20,972，西 17,160 |
| 近层 d 与末层 f | 滴水、抱脚、收口、细刻线。东 6,448 加 2,248，西 4,200 加 1,416。西侧两层合并在原步道近层 |

[逐件审计](../audit/bridges)中的 8 件短拱二进制资产，全部无剔除退化三角、重复三角、反向法线和折叠 UV，UV 自动修补数为 0。短拱共 85,356 三角，含 B1。西桥在运行日志中与岛西步道合批，整组 41,352 三角，西桥本体 35,218。

[净空检查](clearance.json) 直接解析已安装 WLM，校验 CRC、三角索引、UV、法线及切线。每桥分别在常驻层和全细节层各测 119 对拱内外射线。内缩 8 毫米畅通，外扩 42 毫米命中砌体。东桥再测 36 对栏孔与实面，西桥 2 对。三条走线每 37 毫米比较踏步与步行面，灰缝处允许 24 毫米宽足部接触。东桥 3285 样本，绝对差 P95 为 28.72 毫米，最大 67.23 毫米。西桥 1506 样本，P95 为 45.64 毫米，最大 60.50 毫米。角色仍在连续坡面行走，石阶中心随坡面，边缘最大差接近半级。拱腹遮雨面加密到 87 段，平段遮雨面随石板底高。

## 图形程序复验

用独立构建目录，保持首轮二进制与资源完整。首次配置按项目总说明准备依赖。改资产后按总流程刷新目录并确保构建输出已同步最新着色器、coats.bin 和各 WLM。以下命令沿用项目内的 B0 本机快照路径。

```sh
cmake --build build-atelier-bridge -j4 --target CGFinalProject westwalk_check studio_check west_check
ctest --test-dir build-atelier-bridge -R '^(west|westwalk_lotus|westwalk_approaches|westwalk_channels|studio_mesh)$' --output-on-failure
D=build-studio/bridges/out
P=python3
OLD=build-studio/B0/bin/CGFinalProject
APP=build-atelier-bridge/bin/CGFinalProject
R=final/tools/studio/retake.py
set -- K1A1575 K1A1575-clay K1A1566 K1A1566-clay K1A1558 K1A1558-clay T02 T02-clay O02 O02-clay
"$P" "$R" "$OLD" "$D/pre" "$@" --slate final/art/bridges/stations.txt --size 1440x900
"$P" "$R" "$APP" "$D/gl" "$@" --slate final/art/bridges/stations.txt --size 1440x900 --trace
"$P" "$R" "$APP" "$D/distance" "$@" --trace --old
"$P" final/art/bridges/captures.py --before "$D/pre" --after "$D/gl" --control "$D/distance" > "$D/captures.csv"
```

[桥体复拍表](captures.csv) 是 B2/B3 期间的阶段记录，保留在同一机型 Apple M5 Pro、OpenGL 4.1 Metal、艺术档、4× MSAA 下，各 38 张前后帧及另 10 张关闭长焦提升的控制帧。原始程序截帧均无 GL 错误，访客关闭。脚本核对帧哈希、相机参数、天气、日照、分辨率和采样设置。前后帧同时包含当时阁台、植物与材质的变化，表中全景提交量不能单独归因于桥体。帧率和整包验收见最终报告。

表中掩码按 s、m、d、f 顺序记录真实提交，西组末两层已合并。1575 的东桥从仅按距离的 1100 变为 1111，41,442 → 50,138 三角。1566 与 1558 为 1100 → 1110。T02 保持 1111。O02 东桥在画外，保持 0000。记录对象采用稳定 ID，无需追踪会变动的批次号。

五项测试全部通过。两种原有游客开关下，曲院 70 段均可行走，落点 4/4 可达，外围桥头 34/34，另验八处干线桥孔。小拱的剖面射线和干线行舟测试分别记录，避免混淆可穿视与可通船。
