# 曲院风荷 · 表面样板与实机通道

要调颜色和木纹，先打开 [BaySurfaces.blend](BaySurfaces.blend)。要改柱、窗、瓦和石材接缝，请打开[东次间母版](../../architecture/QuyuanPavilion.blend)。树形、枝端及图集的编辑方法见[杉树形态说明](../../botany/redwood/README.md)。所有尺度都以米计。

## 素材来源

以下五份原始材料由 [Poly Haven 按 CC0 提供](https://polyhaven.com/license)。保留了素材名、制作人、原始通道的散列和可重制数据。它们用于确定纹理尺度及微表面起伏。树种、木种、岩性与贴图的名称无直接对应关系。

| 素材与制作者 | 原始幅宽 | 保留位置和用途 |
| --- | ---: | --- |
| [Fine Grained Wood](https://polyhaven.com/a/fine_grained_wood) · Rob Tuytel | 0.60 | [三份 1K PNG](wood/README.md) 与 [carve.py](carve.py)。对照原图和转轴木片，同时旋转法线。 |
| [Natural Walnut Veneer](https://polyhaven.com/a/natural_walnut_veneer) · Jenelle van Heerden | 1.00 | [FibreTests.blend](FibreTests.blend) 内嵌底色、粗糙度和 OpenGL 法线。扣除大尺度明暗，保留与纹理方向一致的细纹。 |
| [Granite Tile 03](https://polyhaven.com/a/granite_tile_03) · Charlotte Baglioni | 1.802 | [StoneTests.blend](StoneTests.blend) 内嵌 2K 原图从左下 (704,192) 起的 640² 像素，取一块石料，排除原图灰缝。石作实际分缝由本项目建模。 |
| [Chinese Cedar Bark](https://polyhaven.com/a/chinese_cedar_bark) · Charlotte Baglioni | 2.27 | 同一纤维母版的另三张 1K 图。只取细尺度纤维残差，主干纵沟与根脊由树模型及 `cortex.py` 决定。 |
| [Mud Forest](https://polyhaven.com/a/mud_forest) · eye-candy.xyz | 2.35 | [桥头](../../botany/LandingBed.blend)、[细冠和展冠](../../botany/QuyuanVerge.blend)及[第四株](../../botany/LeeBed.blend)各内嵌一份底色、法线、粗糙度和高度。运行包共用桥头母版的贴图。 |

[granite.py](granite.py) 在每轴的 128 像素重叠带内按五次平滑曲线接成周期表面，得到 512²，实际重复宽度 0.4505 m。三通道在同一位置取样。[fibres.py](fibres.py) 将胡桃木和树皮的对数亮度分别减去 σ 为 18 和 13 毫米的周期高斯低频。原始底色按 sRGB 解释，法线与粗糙度按非颜色数据解释。灰度差异只修饰本项目的本色。没有把实拍的日照或天空写入墙面和油漆。

## 从编辑器到着色器

- 明间圆柱 501 的 U 贯通柱身，罩面下叠加实测木材的弧纹。避开木芯的大块黑节，沿轴向轻移第二层纤维。打磨集中在朝门内的一侧、距廊面约 1.1 米处。`shaft`、`shaft-inner` 和 `--casting` 第一段可看光泽随视线转动。护脚和朱漆单独着色。
- 六级石阶 510–512 沿踢面、圆鼻与踏面用同一张米制展开。在真实石缝两边按石料改变次级晶粒方向，法线同时旋回原切线基。立面保留凿点，踏面按可达的脚步范围磨平，压低边沟的颜色。埋入侧墙的封面不参与这套踏面磨耗。
- 阁楼东坡的勾头、瓣面与滴水共用沿檐口连续的烧制差异，积灰和水渍按起翘高度与瓦沟位置分布。初试横向纹路过重，转轴并滤去高频后保留。每种纹理均从已有的陶、木和石作通道取得，不新增运行图层。

东檐与茶舍南面分别以自己的坡向和垄距定位水路。筒瓦和仰瓦在东檐用 518、519，在茶舍用 535、536。垄距分别为 5.242/23 m 和 0.2403 m。瓦背保留成形痕与少量雨路，仰瓦最低处更湿。压制端面 508 改用同一灰陶样本两个不同转角和尺度的孔隙与窑色。翼角、茶舍和墙顶的几何验收见[相邻屋面](../../architecture/yinxun/court/)。

- `bay.bin` 是 WLT1。七块 512² 的内嵌图由 [pack.py](pack.py) 按 `tile_key` 读取，带 `pitch_m`、`layer` 属性。加上纤维，共 8 层。RG 为映射到 0–1 的切线法线 XY，B 为粗糙度，A 为相对线性明度的一半。以 `CHANNEL_PACKED`、`Non-Color` 保存。Blender 中供观察的 Principled BSDF 与灯光留在母版。游戏读取烘焙通道、WLM 的 UV 和切线、材质号、构件号和顶点色。
- [relief.glsl](../../../assets/shaders/relief.glsl) 使用第 17 层作原木对照，18–21 依次为顺木、端面、漆膜和窑面，22 为晶斑石料，23 为修面凿纹，24 为纤维。顺木的 2.32 × 0.436 以 U 顺纹，横断和涂漆另有尺度。详见[实际层表](../../audit/bay.json)和[构件分配](../../architecture/yinxun/README.md)。
- `porch.bin` 的 25–37 层来自 [porch.cpp](../../../tools/westlake/porch.cpp)。各层尺寸为 512²。25–29 对应两处门拉手、柱、踏步、匾额。30–35 依次对应阁楼东坡、东檐勾头、茶舍南坡、南檐勾头、阁楼北坡和北檐勾头。36 和 37 在茶舍西、东山檐。每个命中面再发 12 条可见性射线。RGB 存邻近表面漫反射回光，A 存天空方向权重。[实机着色](../../../assets/shaders/westSurface.glsl)根据天光、视线、法线和粗糙度响应。近壁有视差误差，动态树、行人及手的倒影未烘入。
- `dawn.bin` 使用 WLF2。16 种立体枝样分成独立数组层，各自从 512² 到 16² 共六级，边界夹紧。RGB 为按覆盖率预乘的相对明度、叶片权重和暖色权重，A 为覆盖率。每级直接从未校正的线性链计算，按 0.479 阈值调整覆盖，详见[逐层实测](../../audit/dawn.json)。另有五层 1024²，依次为树皮、土色与高度、土壤法线与粗糙度、树皮纤维、预乘叶簇法线 XY 与层密度及覆盖。土色保留 sRGB 精度，在着色器解码一次。
- [DawnSheets.inl](../../../src/DawnSheets.inl) 分批上传。枝簇保留手工生成的各级，树皮及土壤另生成 mip。主画面、倒影、阴影共用[顶点形变](../../../westlake/flora/plantVertex.glsl)和[裁切](../../../westlake/flora/plantFragment.glsl)。近枝实体叶双面着色，裁切叶簇保留深度写入。具有多重采样的主画面使用 alpha-to-coverage。斜视时在长轴上取三个样本，减少枝梢变成整条色带的情况。细叶投影到亚像素后仍可能有颗粒。

## 檐口回光的复查

全量重建时 `west_porch` 按地形和建筑重新发射 3,407,872 条方向射线。下表的通空权重来自本次 WLT 的 A 通道，对上半球各纬度按余弦加权。落点为引擎坐标，单位米。上层屋面遮住了东坡和北坡中心的天顶，茶舍上方开敞。以柱侧的 30.3% 代替这八处，会压低斜向的湿瓦反光。

| 层 | 落点 x，y，z | 近处净距 | 通空权重 |
| --- | --- | ---: | ---: |
| 30 | −1694.0413，6.2200，−892.8416 | 294 mm | 51.2% |
| 31 | −1692.8790，5.5350，−892.6689 | 247 mm | 63.4% |
| 32 | −1685.5837，5.2700，−894.0323 | 259 mm | 77.8% |
| 33 | −1685.6920，4.2850，−892.1705 | 274 mm | 77.9% |
| 34 | −1697.1791，6.1700，−897.5791 | 256 mm | 54.3% |
| 35 | −1696.9756，5.5970，−898.9491 | 275 mm | 68.2% |
| 36 | −1690.5417，4.2700，−896.1595 | 185 mm | 63.8% |
| 37 | −1680.4128，4.2700，−895.5709 | 185 mm | 81.6% |

净距按阁楼和茶舍的八份 WLM 网格逐面核对。可在项目根目录运行 `python3 -B final/tools/studio/quyuan2/dome.py` [复算](../../../tools/studio/quyuan2/dome.py)。`studio_payload` 检查了天顶可见性、前后顺序和旧版五层、九层和十一层文件的拒收。运行中从瓦坡中心向檐外插值。518、519、535 至 541 和两处 508 接入，粉墙顶和背板保留原取样。八个屋面方向场合计 8 MiB，连同各级 mip 约 10.67 MiB。阴影、降雨和日照均由同一实机场景驱动。

## 檐下受光

[庭院传递](../../../tools/westlake/daylight.cpp)在四个静态批次上另存 WLR1。每个有切线的顶点用 448 个余弦加权方向寻找可见表面，按其线性反射率和入射角分别检查夏午、深秋午间、清晨与傍晚的阳光遮挡。输出为开方编码的四通道标量，大小 4,317,284 字节。几何标识、顶点数、长度和 CRC 一起校验。仅传输一次漫反射，未计算动态叶影的间接反弹与多次反射。

在顶点阶段解码，片元按太阳方向混合。天色与强度仍由原天气系统控制。石坪上的两个宽光斑近似回光分布，漆面与柱身的亮带随视角转动。黑漆底与贴金字面分开计算，抑制字槽间长三角形带来的折痕。刻度以米计，换建筑位置时需一起复核石坪高度 1.218 m、方向场与 `courtLight` 的位置。

## 复建

一般修改直接从母版运行[全量复建](../../../tools/studio/README.md)。导出时使用当前母版与贴图。要从原始样片另起一个材料试验，以下命令在仓库根目录执行。使用新的输出路径以保护调过的图和 Blender 物件。

```sh
BL=/Applications/Blender.app/Contents/MacOS/Blender
A=final/art/sources/quyuan
D=build-plates/trial-1
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/granite.py" -- "$A/StoneTests.blend" "$D/stone"
python3 "$A/carve.py" "$D/tiles" "$D/stone/granite.rgba"
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/master.py" -- "$D/tiles" "$D/bay"
"$BL" -b "$D/bay/BaySurfaces.blend" -t 1 --python-exit-code 1 -P "$A/pack.py" -- "$D/bay.bin" "$D/bay.json"
"$BL" -b final/art/botany/LandingBed.blend -t 1 --python-exit-code 1 -P "$A/dawn.py" -- final/art/botany/redwood "$D/dawn.bin" "$D/dawn.json"
```

从原始 2K 花岗岩 PNG 重做取样时，第一个脚本也接受原图目录。[Feathers.blend](Feathers.blend) 保存了枝样母版，常规打包使用 `redwood/feather.png`、`vanes.png` 和 `cortex.png`。改动枝样后需先按树木说明重新投影。只改 Blender 预览节点不会改变实机。
