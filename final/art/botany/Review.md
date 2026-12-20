# 西湖植物、岸脚与林缘复核

> 本页和 `district_review.py review` 记录 B5 的 61 个完整五档原型。第二轮曲院加入局部替换与独立的树脚、枝梢档位。当前清单用 `python3 final/art/botany/manifest.py` 核对。整景重建、实机观察与回归见[曲院近观](../../tools/studio/quyuan2/README.md)。

[曲院样板](README.md) 说明 B4 的建模、观测与修形。下文记录样板推广之后的程序核查。运行目录在 `final/assets/studio/botany/`，位置、季节、风动和切换距离在 [flora](../../westlake/flora/) 与同名运行着色器中。原照片只用来读形，未作为场景背景、叶片照片或贴花使用。

## 打开和重导

15 个母文件都实际参与导出。每种原型有 L0 至 L4 五档，共 61 种、305 个 WLM 文件。crook 和 snap 两个原型各自的 L3 与 L4 保留相同极细轮廓，故有 303 种不同的二进制内容。实际分档、实例数、三角形和距离见[程序登记表](validation-B5/registrations.csv)。其中 `wlm_tris` 来自转换文件，`instance_tris` 是程序每次完整提交该原型时使用的三角形数。程序对行道树另接细枝，两个数可能不同。按镜头实际提交的全景数据见[同机位表](validation-B5/pairs.csv)。

|母文件|从头建模参数|原型数|能改的部分与使用位置|
|---|---|---:|---|
|[Grove](Grove.blend)|trees，需图集|6|杉、阔叶、柳、浅金树的干、冠、细枝和实例点。曲院、苏堤与跨湖树线。|
|[Marsh](Marsh.blend)|lotus|13|浮钱、立叶、残叶、折梗、卷叶和重瓣花。荷塘局部坐标以水面为基准。|
|[Bank](Bank.blend)|bank|7|四种破碎岩体和三种岸草。曲院水线和六桥次岸。|
|[Allee](Allee.blend)|avenue|8|柳和桃的根盘、分叉与旧锯口。苏堤、柳浪、岳湖。|
|[Jingci](Jingci.blend)|gate，需图集|1|山门主树的十七条引导枝、根颈与偏冠。|
|[Ramblers](Ramblers.blend)|roses|4|花港的月季长枝、复叶、花苞、半开及将谢花瓣。花盆由另一组提供。|
|[Understory](Understory.blend)|scrub，需图集|2|疏展和密叶灌木。鱼池、近岸路、净慈寺、碑亭与山径。|
|[Armour](Armour.blend)|heel|3|埋入岸脚的碎裂压岸石，使用岩石材质层。|
|[Reeds](Reeds.blend)|spindles|4|岳湖折梗、空茎、挂叶和结团的短梗。|
|[Pods](Pods.blend)|pods|2|莲房表面真实凹穴、窝壁、沉入的莲子与下垂柄。|
|[Reedbank](Reedbank.blend)|goldrush|1|从玉带桥北侧望过孔后苏堤段的芦苇与穗。|
|[Verge](Verge.blend)|verge|4|洪春六角台沿的压土、碎石、车前状地被和细长草，后二者另用于两条堤岸路与山径。|
|[Snowspur](Snowspur.blend)|hoarfrost|1|断桥近树的挂果、悬梢和可变积雪条。|
|[Bracken](Bracken.blend)|ridge|4|两种羽状蕨和两种枯叶的中脉、羽片、反卷、折尖和形态键。|
|[Arms](Arms.blend)|bough，需图集|1|跨虹卧树的根盘、水上主干、十四条分枝、叶簇和末梢。|

母文件中集合 01 存放带 `wl_asset` 的局部资产。部分母文件的 02 是 Geometry Nodes 取用的叶簇源，改动会进入求值网格。03 为错位展示实例，04 为相机和照明，均只用于观察。要保留手工修形，直接重导保存后的母文件。计量为米，Blender 的 X、Y、Z 依次向东、北、上，导出映射为东、上、南。UV 保留 V 方向，`wl_color` 是 sRGB 乘色，`wl_part` 是每面固定的材质或器官标记。

在工程根目录下使用带 NumPy 的 Python 和本机 Blender。每次改用新的输出目录。下列检查不改动现用资产。

```sh
python3 final/art/botany/redeliver.py build-studio/botany/reexport --verify
```

[redeliver.py](redeliver.py) 对每个母文件执行相同的单线程命令，再以 [cook.py](../../tools/studio/cook.py) 一次性转换。默认查找 PATH 中的 blender 或 Mac 应用，可传 `--blender` 指定。从母文件导出时无需外部图集或 MCP。单件操作如下。

```sh
BLENDER=/Applications/Blender.app/Contents/MacOS/Blender
OUT=build-studio/botany/edit
"$BLENDER" -b -t 1 --factory-startup --python-exit-code 1 final/art/botany/Bracken.blend \
  -P final/tools/studio/export.py -- "$OUT/wlx"
python3 final/tools/studio/cook.py "$OUT/wlx" "$OUT/studio" "$OUT/audit"
```

仅在重建初始造型时用 [cultivate.py](cultivate.py) 和上表参数。比如 `"$BLENDER" -b -t 1 --factory-startup --python-exit-code 1 -P final/art/botany/cultivate.py -- ridge "$OUT/山径.blend"`。重建 trees、gate、scrub 和 bough 时另加 `--atlas 检查目录/branch-atlas.rgba`，由 [bank_probe.py](bank_probe.py) 从程序输出 1024×1024 RGBA。已交付母文件内有打包的图集。avenue 读取 [Avenue.inl](../../westlake/flora/Avenue.inl) 的 `forms[]`，修改枝轴后同步程序末梢。hoarfrost 的 `BUDS` 对应 [WinterBank.inl](../../westlake/flora/WinterBank.inl) 中的 28 个附着点，主枝变化时需复核。各档各有网格，调整一档后另查相邻档。

## 逐项结果与边界

以下方括号中的编号沿用交接执行表。主站和辅助站均由同一个可游场景复拍。每项列出实机修改、核对方式和余留误差。标为配合的项目只涉及植物和自然地面部分。

### 曲院风荷 [QY-01 配合，QY-03，QY-05，QY-06]

以 1575 看上、下檐前深冠和左侧空隙，1566 看残荷上沿，1558 看两道短拱前后的遮挡，T02 和 O02 交叉检验盛夏、平台和反向视线。初次复拍中有针刺状大叶和重复高亮星心。改成弧面阔叶簇、边缘细梢和分株颜色，柳条在秋季稀疏，叶片的透明裁切同步彩色、倒影和阴影。退回 `pond-bole`、`pond-willow-autumn`、`pond-open`、`pond-dry`、`pond-cup-side`、`QY-storm` 可分别近看枝杈、秋柳、鲜叶、折梗、花和雨雪。

[荷区投影](validation-B5/pond.csv) 在有荷塘命中的列内统计每列覆盖像素中位数。1558 为 27→17、1566 为 100→82、1575 为 194→162，T02 保持 293。1575 上沿第 90 和第 10 百分位相差从 34 增到 42 像素。目标是让折梗之间露出空水，同时保留盛夏的连续塘面。双拱距离沿用测量框架，树冠投影没有被用于独立定距。1558 的两种裁切解释、岸树根位与枝龄的不确定性见[样板说明](README.md)。

### 苏堤春晓 [SD-01，SD-07 配合]

以 O01 的树阵、`SD-base`、`SD-cut`、`SD-peach`、`SD-east` 与 `sudi-walk` 检查近根、愈合痕、枝下与路宽。保留 73 处根位，其中 23 株柳、50 株桃。用原有末梢与花叶风动接入新主干。草坡替换 2364 丛低草，铺入分开的春瓣和秋叶，近地档留出根盘。老锯口的数量和朝向为造型推定。

`side-dongpu`、`dongpu-cut`、`dongpu-soil`、`dongpu-water` 配合桥身核对近岸。东浦有 194 块次岸石和 139 丛草。六桥合计 525 块次岸石、594 丛草，五档检查水道和桥侧余量。最小静态水道余量为 0.112 米，最靠桥侧的次岸石仍留约 0.390 米。沿用原桥通航范围和地形，桥侧主嵌石另由桥组处理。入土按高度函数两侧都有顶点判定，不能据此确认每条石缝都像实地。

### 柳浪闻莺 [LL-01]

T05 与 `liulang-walk` 对照 `LL-base`、`LL-cuff`、`LL-rows`、`LL-veer`。75 棵主树保留原坐标、尺度和各自白刷值，改成直立、弯曲、分叉三组骨架及不齐的刷口，上层柳丝沿用各自风相。2526 丛地被替换早期三角草，步道、置石、灯脚附近退让。只把 1503 当作树阵节奏参考。树龄、白灰厚度和根石穿插深度仍属推定。

### 花港观鱼 [HG-01 配合]

在 T06、`HG-pot`、`HG-rim`、`HG-canes`、`HG-stamen`、`HG-side` 与 `huagang-fish` 复看。20 盆花和盆器调用相同中心、角度及尺度，土面高 0.267 米，盆口高 0.307 米。削短临水的两组长枝，依据梢端到根部的距离给风动赋权。九种实际搭配各算五档植物与三档盆器，135 组[静态交叉检查](validation-B5/pots/ceramic.csv) 均有枝干穿入土面，最大土面半径约 0.0643 米，盆口相交和底隙均为零。参照[盆位](validation-B5/pots/sites.csv)和[风动](validation-B5/pots/wind.csv)。仅验证采样姿态，没有穷举任意风场下的动态碰撞。盆色、花期与修剪幅度可调。

### 双峰插云 [SF-01 配合，SF-03]

T08 原视线与 `passes-north`、`passes-south`、`passes-horizon` 及对应的 `-clear` 同机位对照。用 `SF-stretch`、`SF-water`、`SF-east`、`SF-bend` 检查中景。沿既有苏堤根位分段调冠高，选部分高株复用曲院杉，不抬高峰顶或修改湖面和山脊。[树带分箱](validation-B5/canopy.csv) 按可见树片最左像素每 64 像素分组，只用于定位突兀的轮廓。T08 本身是推定站位，树线高度分组也有解释空间。雾和峰线的总体验证见场景组。

洪春碑亭在 `shuangfeng-walk`、`SF-apron`、`SF-steps`、`SF-rear`、`SF-rain`、`SF-snow` 核查。原六角石座内切半径 1.970 米，土边压入约 0.031 米，距台面最小净高约 0.0934 米，外围 46 组石粒、76 丛阔叶、58 丛细草。草尖允许高过台面，平面上离石沿仍有 0.105 米以上。台阶高 0.142 米，顺逆各 16.473 米的环行和六路进退未发生偏移，继续向内则在原有栏杆处止步。暴雪下檐内可见没盖满雪的草土。现场土纹和冲蚀深度缺近照。

### 南屏晚钟 [NP-01]

O09 原站保留。后退到 `NP-axis-day`，配合 `NP-east-day`、`NP-bay-day`、`NP-oblique-day`、`NP-west-axis-day` 和 `NP-west-diag-day` 查枝下侧屋，再到 `NP-bark` 与 `NP-tilt` 核对树干。按照片宽 740 像素换算，主树根在原站约 x=689，后退后约 x=500，原图约 x=522。两站不互换。主树保持 E −79.3689、S 1459.9719。为露出西亭中部石面，只把遮挡整面白屏的未实测次树沿寺院局部西向移 1.88 米，墙体碰撞柱与树根一起到 E −89.3670、S 1460.8980，地面高 5 米，离原道路边约 8.73 米。[两树根位表](validation-B5/roots.csv) 核对树干中心不可进入，西侧步行线实走约 8.56 米。原片的焦段、退距和次树位置仍有歧义，门洞与主树的相对位置未动。

### 岳湖与常宅 [YH-02 配合]

N1603 看近岸、过孔和后岸三层，P1595 看同一荷塘的另一端，`YH-close`、`YH-reverse`、`YH-side`、`YH-cradle`、`YH-ripened`、`YH-water` 看倒伏、折节、沉孔和向水衔接。保留护网与桩的控制点，分开做细茎、裂叶、薄片和两种结籽莲房。苏堤后岸补 326 丛季节芦苇。过孔暖叶的远雾色比照片偏暗，P1595 远岸的远距轮廓保留。

[读点](validation-B5/bed-rays.csv) 中 N1603 桥轴相差约 −1.2、−0.7 像素，两处护网转角分量均在 3.2 像素内，北侧浮标纵差 −8.7 像素，超过手读半径 7 像素。P1595 末梢相差约 9.8、1.0 像素。读点半径只描述辨认精度。原图水位、裁切和浮件晃动均有不确定性，未据此移动整片荷区。见[分带](validation-B5/bed-cover.csv)与[分档](validation-B5/bed-lod.csv)。`YH-L0` 至 `YH-L4` 的同株枝梗投影约 3825、553、24、3、0 像素，最远档该株低于一个采样像素，同组其余茎叶仍有约 171 像素。切到近档可看到莲房凹孔，远档不保留逐粒莲子。

### 断桥残雪 [DQ-01 配合]

T04 主树、`DQ-berries`、`DQ-caps`、`DQ-pavilion` 及夏、秋、雨雪和暗光对照。28 处原有枝梢接入悬铃果、枝尖和积雪条，积雪由天气控制，主枝与梢使用同中心与切换距离。远亭旁两处过重常绿冠改用落叶冠，保留原树心和整体高度。座面、雪线与桥坡属场景及桥组。树梢在暗部仍会并入主轮廓，果序和覆雪厚度为艺术解释。


### 常宅东侧的跨虹桥 [YH-04 配合]

按 1601、1604 两张原片中贴水长木、白刷树和桥面的前后关系，把直升枝改成[十四处不同高度的分叉](prostrate.py)。保留卧树原根 E −1325.843、S −851.448 和原朝向。近水根、树瘤、小侧梢与叶簇分别可改。树身低于根盘的部分单独保留，避免被旧岸根收缩算法压进水下。近侧白刷树按露出的灰白带取 1.078 米高，刷口和实地树种尚缺近照。

[原片读点](../survey/eaves.csv)与[侧转诊断](validation-B5/bough-rays.csv)的横差如下。单位是各自原图的像素，正值为实机投影偏右。前山墙尖轮廓明确，桥心和根部被树、栏杆、浮台遮住。按原表 A 为清楚的轮廓，B 为部分受挡仍可辨认，C 为需要推定的部位。卧树根和刷口均按 C 处理。

|读点|N1601 原站|KH-turn1|P1604 原站|KH-turn4|
|---|---:|---:|---:|---:|
|前山墙尖 A|+3.68|−796.17|−0.69|−764.15|
|西侧桥面中央 C|+758.83|−49.45|+702.67|−69.70|
|卧树根 C|+837.29|+16.55|+821.28|+41.34|
|刷口上缘 C|+793.99|−25.91|+703.36|−76.68|

转头站用相同眼位、仰角、垂直视场和时刻，向右转 0.062 弧度，再在投影计算时取回原画幅。转头后桥面和卧树读点趋近，但白楼偏移明显。桥心与卧树的相对横差在原站约 78 和 119 像素，转头后仍约 66 和 111 像素。由此不能用一个相机水平旋转解释两处差异，继续保留站位、桥位与树根。1604 按照片 3∶4 保留 P1604，以 N1604 较窄画幅作旁证。

[遮挡抽样](validation-B5/bough-screen.csv)取西侧桥面中央沿桥轴左右各 2 米、高 0 至 1 米的竖直矩形，按 5 厘米间距检测每条视线在矩形前先碰到的植物。卧树命中率 N1601 从 77.12% 到 78.75%，P1604 从 79.32% 到 94.73%。后者只有 740/1600 个样点在画内，N1604 在这一小块完全没有入画点。两张侧转图各有 1600 个样点，命中率 73.50% 和 72.88%。辅助长焦 `KH-alt1`、`KH-alt4` 为 80.31% 和 74.88%。该平面并非桥体网格，样点可能重复落在同一像素，未计渲染器的透明边缘、纹理过滤、建筑遮挡和雾。实际桥面以原站彩色、素模与侧看为准。

`KH-cross`、`KH-float`、`KH-drift`、`KH-deck`、`KH-frost` 核查树背、主干与石岸、桥上和积雪。五档全部顶点距 8.10 米通航带边界至少 0.846 米，距桥侧至少 3.957 米。按竖轴重新计算植被包围球，防止斜向长枝在视野边缘提前消失。沿桥双向各走 28 米，再沿西栏内侧走 6.10 米均无漂移。P1604 在第 5 秒天空中仍有一片靠镜头的动态落叶，转头站可见同一片，`KH-motion4` 和 `KH-wake4` 的不同时间可查。未用静态树冠填掉这一处。

### 九曜阁至观景亭 [JY-02 配合]

[游径取样](validation-B5/ridge.csv)由原折线和亭前踏步给出，未改山体或树位。沿山脊布置 160 丛灌木、6532 丛车前状阔叶和细长草、701 丛羽状蕨、4558 枚不同曲率和倾角的落叶。朝下坡的一侧保留较低的草，横跨坡向作小片深色腐殖土。依地形法线放置落叶，在尖锐折角处略去会架空的个体。路径的关系可对照[九曜山游记](https://www.sohu.com/a/511021957_121124399)和[杭州网的九曜山照片](https://pic.hangzhou.com.cn/hzyx/content/content_8533630.html)。未取得可量测的 Y05 原片，地被密度、具体种类与干叶数量为视觉推定。

`peak-trail` 和 `JT-flight-day` 看下沿，`JT-return-day` 和 `JY-landing` 看转接，`JY-up-left`、`JY-up-right` 与 `JY-lip-left`、`JY-lip-right` 在实测行走眼高分别看两侧石沟和台面。以 `JY-below`、`JY-bank` 查近地草、枯叶与小蕨。雨天对照 `JT-cheek-wet`、`JY-rain`、`JY-gust`。台阶、排水槽与紧贴石边的碎石由铺地组处理。

[五档静态顶点检查](validation-B5/ground.csv)中，主路轴线两侧预留 1.17 米之后尚余 0.0537 米，终段和台阶两侧预留 1.44 米之后尚余 0.0426 米。最近的灌木仍在预留范围外 0.733 米。按高度函数检查各分档均有顶点在土面上下。受风叶尖可能跨过静态轮廓，尚未测试所有风向组合。[双向行走](validation-B5/walk.csv)各 64.831 米，每向 1327 步采样，最大单步高差约 0.087 米，水平漂移为零。

## 实机抽查与复现

本组在 Apple M5 Pro 的 OpenGL 4.1 Metal 上以原程序隐藏窗口复拍。[程序版本](validation-B5/build.csv)和[270 对实机记录](validation-B5/pairs.csv)可按图名和 SHA-256 核对。22 个原站各有彩色及素模两帧，另有 226 帧辅助观察。前后逐帧检查了眼位、方向、垂直视场、画幅、近远裁剪、季节、天气、时段、模拟时间、种子、对焦和质量档。总三角形、绘制调用与实例计数来自各次实机提交，包含同轮其他资产变化，不能单独归因于植物。未用截图耗时推算帧率。

15 个母文件单线程再导，305 个 WLM 和相应记录均与现有文件一致。63 个运行分组复用 61 类资产，合计 315 条分档记录、35892 次放置。程序把部分树冠、枝梢和叶片拆为多组，放置次数不等同于树木数量。[风动汇总](validation-B5/motion.csv)和[分原型结果](validation-B5/gust.csv)按夏、秋、雪季，在 2.15 与 3.97 秒和一次额外阵风共检查 8581128 条近档顶点记录。抽样的木干附着点、岸石没有位移，没有器官随时间单独消失，采样姿态均在运行时包围球内。程序镜头实拍仍用于判断密度与光线。

夜间复看 `QY-night`、`HG-night`、`SF-night`、`YH-night`、`NP-night`、`LL-night`、`DQ-twilight`、`JY-night` 和 `KH-night`。荷叶背面和低枝在无灯处仍偏暗，路面与石阶边缘能分辨。雪中另查 `QY-storm`、`YH-frost`、`SD-snow`、`LL-storm`、`NP-winter`、`SF-snow`、`HG-snow`、`JY-frost` 和 `KH-frost`。部分细梢会在远处合并，檐下有未积雪的小块草地。

本机原帧位于 `build-studio/botany/all-before/`、`build-studio/botany/all-checked/`。B5 使用当轮 veranda2 的日照文件，实际载入 149/149 段，每段 84 样本，文件 SHA-256 为 `4d3fa86317ad62efae20bcce382538b4b944d3ae53d62efd8fe79d93e0b37c81`。其他组继续改动或重新烘焙后，哈希和全场统计可能变化。最终包以整体验收记录为准。

复现依赖首轮程序、其对应源码和已构建的 orchard 库，以及带 NumPy、Pillow 的 Python。下列命令在工程根目录运行。若只检查新版，可跳过首轮程序及两版对照步骤，按单个点名调用复拍工具即可。保留原图画幅的站名直接传给 `retake.py`，辅助站由 `slate` 合并。首次使用请选择新目录。

```sh
B=build-atelier-botany
A=final/art/botany
R=build-studio/botany/recheck-all
B0=build-studio/B0/bin/CGFinalProject
OLD=../CG-WestLake
mkdir -p "$R"
cmake -S . -B "$B" -DCMAKE_BUILD_TYPE=Release -DCG_BUILD_HW2=OFF
cmake --build "$B" --target CGFinalProject westwalk_check
python3 "$A/district_review.py" slate "$R/extra.txt"
set -- K1A1558 K1A1558-clay K1A1566 K1A1566-clay K1A1575 K1A1575-clay T02 T02-clay O02 O02-clay T04 T04-clay T05 T05-clay T06 T06-clay T08 T08-clay O01 O01-clay O09 O09-clay P1595 P1595-clay N1603 N1603-clay shuangfeng-walk shuangfeng-walk-clay liulang-walk liulang-walk-clay sudi-walk sudi-walk-clay huagang-fish huagang-fish-clay side-dongpu side-dongpu-clay peak-trail peak-trail-clay N1601 N1601-clay N1604 N1604-clay P1604 P1604-clay
python3 final/tools/studio/retake.py "$B0" "$R/before" "$@" --slate "$R/extra.txt" --size 1280x720
python3 final/tools/studio/retake.py "$B/bin/CGFinalProject" "$R/after" "$@" --slate "$R/extra.txt" --size 1280x720 --trace
python3 "$A/bank_probe.py" --src "$OLD" --build "$OLD/build-lumina" \
  --districts --captures "$R/before/stations.csv" \
  --frames "T04 T06 T08 T05 O01 O09 N1603 P1595 K1A1558 K1A1566 K1A1575 O02 T02 N1601 N1604 P1604 KH-turn1 KH-turn4 KH-alt1 KH-alt4" "$R/probe0"
python3 "$A/bank_probe.py" --build "$B" --assets "$B/bin/assets" \
  --districts --captures "$R/after/stations.csv" \
  --frames "T04 T06 T08 T05 O01 O09 N1603 P1595 K1A1558 K1A1566 K1A1575 O02 T02 SD-base LL-base NP-axis-day NP-west-axis-day NP-bark DQ-berries DQ-sleet YH-cradle YH-ripened YH-water YH-field YH-L0 YH-L1 YH-L2 YH-L3 YH-L4 peak-trail JT-return-day JY-below N1601 N1604 P1604 KH-turn1 KH-turn4 KH-alt1 KH-alt4" "$R/probe5"
python3 "$A/district_review.py" review "$R/probe0" "$R/probe5" "$R/before" "$R/after" "$R/results"
```

`bank_probe.py` 从对应源码展开与着色器一致的顶点位移，做叶片轮廓、地面关系、通行与分档检查。它不重建建筑遮挡、反射、阴影、抗锯齿和最终色调。复拍时请将程序、着色器、资产和日照置于同一版本。
