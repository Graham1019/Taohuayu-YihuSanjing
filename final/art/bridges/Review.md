# 桃花源 · 壶中西湖　桥梁复核

本页覆盖 45 项中的 16 项桥体工作。相邻的阁台、灯船、树冠、岸草和步道家具由各分区另行记录。场景保持既有桥轴、地标、牌坊和通航方向。石碑与茶壶交互未改。实机画面取自原 C++ 程序的 OpenGL 帧缓冲，几何检查另读 Blender 求值结果和运行包 WLM。

- **打开资产**　曲院 [东桥](east.blend) 和 [西桥](west.blend) 沿用 [B1 独立栏板](../panel/LotusCrest.blend)。其他母文件见下表。11 个桥梁母文件导出 76 份 WLM，共 885,208 个源三角、74,930,960 字节。这里不计独立 B1、重复放置的构件和代码生成的岸口。[逐件文件与母文件摘要](evidence/verified.csv)
- **查看照片对应关系**　[曲院参考卡](REFERENCES.md)含 1575、1566、1558 的裁切歧义、视线与栏孔读数。[六桥、断桥、长桥、玉带调查](BRIDGE_SURVEY.md)列公开图出处、补证手段、许可及反向照片。新图的逆光桥孔、矮栏断续倒影和廊下框景用于判断明暗层次。来源不明的另一座拱、游客与水印均未入模。
- **检查实机**　[398 个主机位](evidence/views.csv)与[断桥补拍 26 个机位](evidence/endpoints.csv)可直接复放。建议先在 `K1A1575` 确定东桥，再到 `qy-through` 看孔壁，从 `T02` 逆看，最后在 `K1A1558` 核对两拱相对位置。其余桥先看正面，再从桥上、桥下、反向和水线回看。文中的相机名与脚本 `--select` 参数相同。
- **阶段边界**　以下是 B2–B5 的分区记录。整合后阴影、植被、全场探针和性能以 B6 总复测为准。实机复拍时桥上原有游客暂隐，行走另测游客开关两种状态，性能使用原常规状态。

## 逐项处理与保留项

| 项目 | 实机检查入口 | 处理和现场证据边界 |
| --- | --- | --- |
| QY-02 曲院东桥 | `K1A1575` · `K1A1566` · `T02` · `qy-through` | 保留 B1 的中板、底孔和孔壁，两坡另做带中撑的透空栏。1575 量得板、孔高 105 / 26 像素，模型投影 104.0 / 28.6。1566 实读 27 / 7，投影 27.9 / 7.7。绝对高度仍有偏移，1575 的压顶手读横差较大。栏后白台另见 QY-04。 |
| QY-06 两拱 | `K1A1558` · `qy-rear` · `qy-walk-west` · `O02` | 依桥轴、荷梗和树梢交叉检查。1558 两个拱冠内缘纵差为 −4.95 / −2.93 像素。西桥沿画幅左边被裁切，栏节、踏步及背饰保留可编辑推定。O02 的东桥在画外。 |
| SD-02 苏堤拱脚 | `sudi-arch` · `yadi-bank` · `yadi-throat` | 按压堤桥两岸的场景地形截线分别做斜接、台口、错缝券石、桶拱和入土压石，保留水下断面。土中深度和灰缝宽度按结构推定。 |
| SD-03 [映波](yingbo.blend) | `post-yingbo` · `lion-inside` · `lion-outside` · `lion-profile` | 朝步面的狻猊分头颈、鬃束、腹下、坐褥和足前球，反向可见卷尾。侧视照片能辨吻、鬃和托座，缺正后方爪尾近照。 |
| SD-04 [锁澜](suolan.blend) | `post-suolan` · `suolan-relief` · `suolan-back` | 龙头鱼尾立雕和栏心浅浮饰分开制作。浅刻、起棱和石底有不同磨蚀，完整栏心纹案仍待正投影或拓片。 |
| SD-05 [望山](wangshan.blend) | `side-wangshan` · `wangshan-cut` · `wangshan-soil` | 南端券外余隙仅约 80 mm，收窄斜接石，接入地形与岸草。柱顶分果冠、托瓣、珠列。河底保持最浅 −0.337 m。水下基础不明。 |
| SD-06 [压堤](yadi.blend) | `post-yadi` · `yadi-glyph` · `yadi-glyph-grazing` | 首座完整试制。双层莲座、退台、双框和题名均有实体厚度。灰模掠射检查刻线与接缝。沿用工程繁体题名、霞鹜文楷，现场笔锋与年代未核。 |
| SD-07 [东浦](dongpu.blend) | `side-dongpu` · `dongpu-cut` · `dongpu-soil` | 处理南端约 59 mm 的紧接缝和北端较长的入岸带。三层 48 瓣压顶。少量缝草与桥体同源，外侧岸石及地被由植物分区接续。土下石块形状是推定。 |
| SD-08 [跨虹](kuahong.blend) | `post-kuahong` · `kuahong-back` · `kuahong-wash` | 两级回卷分层向角部收束，中腰留缝。支承与浮雕各保留不同深度。卷纹的云、水寓意和背面细节未定。 |
| DQ-01 [断桥](duan.blend)远桥 | `T04` · `T04-snow` · `T04-wet` · `T04-dry` | 以原桥轴和缓坡保留远桥雪带，分开边缘积雪、受压步道和桥头接坡。近岸座椅、地砖由主场景处理。清扫路线与雪量是天气表现参数。 |
| DQ-02 券脸和拱腹 | `duanqiao-arch` · `duan-key` · `duan-bore-close` · `duan-turn-wet` | 近照支持石质外券和连续衬层的区别。外侧券块以局部崩口打断齐边，内腹另做五处有深度的剥蚀。保留柱脚灯、低栏和 4 根路灯。损伤形状和维修年代待证。 |
| DQ-03 坡上融雪 | `duanqiao-walk` · `duan-left-thaw` · `duan-north-grate` · `duan-sw-nw-snow` | 16 处篦子按桥面局部坐标衔接融雪，受压步迹穿过桥顶。两端踏面接入现有堤岸。排水件数量、局部流路和接坡石按游戏尺度推定。 |
| LF-01 [长桥](changqiao.blend) | `O07` · `changqiao-gap` · `changqiao-sloped` · `changqiao-t-night` | 原折线、T 形接亭支路和单拱不动。矮栏下的灯片收入槽内，重做透空、底托和立柱暗影。新图远处第二拱的身份未定。 |
| YH-01 [玉带桥](yudai.blend) | `P1595` · `N1603` · `jade-axial` · `jade-window` | 固定亭心和桥墩中线，以两张原片联合读三孔，调整墩身退台、分水鼻、支座与板底。仍有边孔宽度残差，P1595 远岸水面较暗。 |
| YH-04 跨虹露栏 | `N1601` · `P1604` · `side-kuahong` | 已换实体栏及柱头，按受光压低整齐亮边。近远支路共用同一桥位。远景露栏量受前后树冠影响，机位配准与枝叶由主场景、植物分区复查。 |
| YH-06 券脸 | `under` · `kuahong-throat` · `kuahong-cut` · `kuahong-soil` | `under` 实际提交了跨虹单拱细层，保留玉带三跨平梁的独立身份。错缝、拱腹内转、压顶滴水与外缘泄水唇分层，背侧出水形式仍需水线近照。 |

## 从样板到整桥

### 曲院 B2–B4

[曲院工作台](README.md)保留两拱的模型契约、碰撞代理和 B4 记录。第六版把每面 29 块券石、三道错缝拱腹、平桥横枕与桩脚分开。保持中心轴，羽化水线附近的苔痕颜色，仍以石块高差、磨圆和真实开口承担轮廓。东桥的 B1 单板仅由 [LotusBridge.inl](../../westlake/architecture/LotusBridge.inl) 单独装入一次。板体距步面 212–525 mm，底脚 71–126 mm，中间 86 mm 为透空。

[B5 曲院复验](evidence/qy-proof.csv)记录 38 对首轮 / 新版画面和 10 幅同版距离对照。按 s、m、d、f 的真实主视图提交顺序，1575 的东桥从 `1100` 变为 `1111`，提交 50,138 个三角。1566 与 1558 变为 `1110`，西桥与步道合批，从 `110` 变为 `111`。T02 近距保持 `1111`，O02 东桥保持 `0000`。`qy-soffit`、`qy-spring`、`qy-step` 和 `qy-pier` 补查洞底、拱脚和后段桩身，另有灰模、雨、雾、傍晚、雪与月色。

### 苏堤六桥 B5

先以压堤验证雕刻分层和题名，再按[六套读点](caps.csv)分别建模。[局部修形](carvings.py)、[浮雕](relief.py)、[栏板](balustrade.py)和[券腹](causeway.py)可独立调整。场景中每座桥由 s、m、d、f 和题名构件组装。压顶本身 cm 与普通石件一同参与静态光照，浅雕 cd、细刻 cf 由 [StudioBridges.inl](../../westlake/architecture/StudioBridges.inl) 依桥位和朝向实例化。苏堤由南向北前五桥各 20 件，跨虹 24 件。每件的两层实例共享刚性旋转，避免反射缩放造成文字和雕刻翻面。

每座桥都有 `side-桥名`、`post-桥名` 以及 `桥名-front/side/back/water/bank/throat/slope` 七个方向，另拍 `-rain`、`-sunset`、`-snow`。桥名用表中母文件的英文名。例 `yadi-back` 和 `yadi-back-clay` 是同机位正常材质与灰模。拱脚先按[地形剖面](shore.csv)定斜接尺度，再从岸上、横向水线与拱下复核前后关系。原地标坐标、坡线和通航走廊未移动。

[实例日志](evidence/lenses.csv)含可见性筛选与实际提交。正常作用距离 cd / cf 为 58 / 23 米，长焦上限 224 / 88 米。常规视场按约 3、11、29、48 米逐级检查，48 米的细刻不再绘制。同一程序改用单纯距离策略，在 `lens-桥名-69` 和 `lens-桥名-136` 两组长焦均丢失两层。启用投影尺寸后，69 米侧向偏移、3.85° 镜头每桥实际绘制 9–10 件 cd 与 cf，136 米偏移、2.97° 镜头绘制 14–15 件 cd、0 件 cf。这里的米数是机位偏移参数。主视图为 pass 2，镜面 1，阴影 0 / 3。六个 `side-` 镜面按映波至跨虹顺序分别提交 20、20、18、20、18、22 件 cd。紧裁柱头的长焦镜头内看不到水中倒影，未强行提交镜外细节。

### 断桥 B5

[断桥脚本](duan.py)按桥心至两边缓坡共 120 米的场景范围制作。两侧各 24 根方柱和 23 块矮板。题名只朝向步道，临水面留石材本色。两侧各 8 个排水口的桥轴坐标为 ±4.11、±10.75、±17.19、±24.29 米，距中线 3.941 米。雨水沿坡向篦子收束。积雪同时受近墙避风、风向、踩踏与湿润影响。第一轮积雪把细铁件盖住，第二轮在 [westShape.glsl](../../assets/shaders/westShape.glsl) 让篦条和坡面共同位移，在 [westSurface.glsl](../../assets/shaders/westSurface.glsl) 为暗槽和铜篦分别保留积雪比例。晴、湿、积雪及融雪画面按同机位核查。局部积雪属于着色和表面位移，行走仍使用基础桥面。

**追加桥头实走。** 中线及常规两侧走线先已通过，加密到距栏边约 0.44 米时，发现横坡两侧没有接住桥板。局部 x 接近 ±60 米、横偏 ±3.856 米的旧版踏面单步最高差 544.9 mm，超过引擎可上台阶 365 mm。[旧走线](evidence/edge-before.txt)还记录了直线会穿过四根实物灯柱的位置。

1. 在堤岸侧分别补 1.376 × 1.115 米落脚区，往下接错缝压脚和临水收边，沿上缘做五段退坡矮槛。保留灯柱，按灯座半径修正碰撞。第一轮角部接住了步道，中间仍残留约 69 mm 的突变，肩石也明显比原桥和白堤铺装偏黄。
2. 两端各增 6 块通长横向排列的门槛石，向堤岸延伸 677 mm。压低石面暖色、接上基层及连续碰撞。修补件属于 [duanLandings](../../westlake/architecture/StudioBridges.inl)，随白堤岸口在 C++ 构建，原桥母文件、轴线和航道保持原位。独立 `bank.duan` 批次 1,432 三角，几何、法线、UV 与逐三角材质标记复核通过。
3. [新走线](evidence/edges.txt)沿七桥各 41 个横偏往返。纵向步距不超过 41 mm，桥外多走 2.6 米。断桥灯座附近的外侧路线略向内绕，横向偏移最大为 446 mm，过灯后回到原横偏。四个灯座向桥内 315 mm 均受阻，424 mm 均可通行。七桥 574 条路线、729,554 次 `World::walk` 全部抵达。断桥桥头最大单步高差 43.7 mm，六桥均不超过 11 mm。本项单独关闭原有游客。
4. [26 个补拍对照](evidence/landings.csv)含 B0、已换桥但尚未补坡、补坡后 3 个图像摘要。优先看两端 `duan-sw-top`、`duan-ne-top`、`duan-sw-se-edge` 和 `duan-ne-nw-snow`。两端均实拍俯视、上下坡、临水侧、灰模、晴雨雪。26 帧中该批次均实际绘制。这里的场景及探针晚于主批次，不能把全部像素变化归因于接坡。

### 夕影亭长桥 B5

[长桥脚本](changqiao.py)处理 12 段直桥、1 段短拱和通向夕影亭的支路。折角两侧沿各自法向求交，T 口扶手留通道。长条灯外壳、玻璃片、端扣与螺钉都有独立几何。改版前平桥口的可见高度约为整栏高的 0.53。[三张原图 13 列手读](rail_reads.csv)的中位数为 0.714。改版后在两侧各取平、斜两处射线，[直接测 WLM](evidence/openrail.csv)得平段 427 mm、比值 0.7105，斜段 423.1 mm、比值 0.7086。这里测的是避柱位置的垂直净空，俯角、暗面和后排扶手仍会改变画面明度。

[westBridge.glsl](../../assets/shaders/westBridge.glsl)将桥面灯光限制在两侧灯槽下方，保留桥中部的暗区。观察 `O07` 及同位的 `-day`、`-night`、`-rain`、`-mist`，再走近 `changqiao-reflection`、`changqiao-recess`、`changqiao-kink-wet` 和 `changqiao-snow`，可分辨实物开口、翼下投影、灯光与水面波纹。新图中多座拱的画面只用作氛围参照。

### 玉带桥与桥亭 B5

[桥身](yudai.py)、[亭架](yudai_hall.py)与[屋面](yudai_roof.py)共享母文件。保留原桥心及墩轴，水面上方墩身半宽从 918 收至 598 mm，桥台内缘退至距桥心 8.045 米。每边沿七、五、七格做 19 块双眼栏板，共 76 个真实孔。亭内 8 根柱的桥轴偏移为 ±1.872、±3.732 米，横向 ±3.016 米，与 [Yudai.inl](../../westlake/architecture/Yudai.inl) 的柱身碰撞同步。逆向 `jade-window`、沿中线 `jade-columns`、檐内 `jade-gallery` 和 `jade-ceiling` 共同检查视线。

前期仰看瓦头叠面，雪天又暴露出挑梁穿出屋面、上檐支承不足。依次收瓦面边界、接八条戗脊、补梁托和檩下支承、缩回穿出的檩端，最后修柱础和榫口。补查 `jade-keys`、`jade-braces`、`jade-telescope`、`jade-rain` 与 `jade-winter`。反向手读屋脊、端头和上下檐共 8 个点，[屋面投影](evidence/roof.csv)最大纵差 7.64 像素。

[三孔重投影](evidence/yudai_mesh.csv)按原片像素计，采用同一相机，B0 为原形体，B5 直接读取 WLM。十二个墩台边坐标的平均绝对差由 18.50 降到 7.20 像素，六处孔宽由 36.47 降到 10.06，两个中孔梁底纵差由 6.50 降到 1.07。仍有 P1595 中孔偏窄 15.22 和 N1603 右孔偏宽 24.80。手读使用了同组照片约束，不能当作外部独立测绘。N1603 的中孔后方近岸在苏堤，P1595 中孔后远岸约 1.8 千米，前后水面的可见亮度还取决于雾、倒影、枝叶和太阳方向。未把照片明斑画到洞后。

## 编辑、导出与运行边界

- 母文件采用米制，Blender 中存纵向、负跨向、竖向，导出后为局部纵向 x、向上 y、横向 z。每个参与导出的对象带有 `wl_asset`。局部坐标、对象共享和镜像以母文件为准。安装路径为 [assets/studio/bridges](../../assets/studio/bridges)。[Causeways.inl](../../westlake/architecture/Causeways.inl) 和 [Gardens.inl](../../westlake/architecture/Gardens.inl) 将桥梁装入可游览世界。轮廓、近层、碰撞、拱下挡雨面各自独立。
- 普通石材使用米制 UV。原桥面雪带、单块券脸及内弧保留 [专用语义](README.md)。精雕石件用 kind 4 / part −71，保留造型法线并减弱材质微法线。长桥直段铺装为 −72，短拱铺装沿用 65.349。断桥坡面为 68.30，落水槽为 kind 4 / −73，篦条为 kind 9 / −73。此分支只影响相应表面。
- 六个雕饰母体均有 [Cycles 近场烘焙](carve_bake.py)，只计算 55 mm 内部遮挡。CPU 4 个渲染样本，AO 节点 32 个采样。保留原始 `wl_stone` 和线性 `wl_close_ao`，合成 `wl_color` 供运行时使用。改变太阳、天气与时刻时，场景仍另算动态光、影与倒影。
- [接触检查](evidence/contacts.csv)按求值后每一独立网格壳建 BVH，容差 20 微米。9 个主体与 6 个柱头均为单一接触连通组。玉带 3,572 壳、断桥 3,593 壳、长桥 2,181 壳。此检查用于找悬空件，不能证明布尔封闭性。独立题名、柱头实例与主体的装配另由实机检查。
- [重导工具](replay.py)逐母文件单线程求值，转换、检查 CRC、切线和字节摘要。两轮完整重导，76 个 WLM 的 SHA-256 与安装版逐个相同。运行包桥件中重复三角、退化剔除、翻向法线及折叠 UV 均为零。转换时映波、锁澜、望山各有一个插土压石的小角面需自动补 UV。三处均为 y=0.859 米的水平三角面，原斜四边形共用侧投影，拆分后由转换器改用顶投影。已在工具中限制其对象、层、材料与高度。

### 可关闭的倒角后 UV 校正

B4 首批单线程重复导出未见差异。B5 更长的[原始 13 轮](evidence/uvtrace.csv)中，198 个实时倒角对象有 [12 个](evidence/uv-drift.csv)出现亚微米级的插值差异。浮点最低位变化足以改变二进制摘要。对同类石件加入可关闭的末端 [Geometry Nodes](stone_uv.py) 修改器「石面展开 · 倒角后求值」。原手工 UV 仍在网格中，关掉该修改器即可查看。未动木纹、题字、B1 单板、独立券石和拱腹。

[逐对象表](evidence/uv-objects.csv)列出 107 个处理对象，东桥 51、西桥 30、苏堤各 4、玉带 2。位置、法线、色场与材质保持不变。变化超过 5 mm 的角点所在三角逐一检查，单个三角面积均小于 0.02 平方米。校正后[连续 26 轮](evidence/uvpost4.csv)共 5,148 次对象比对，未见 UV 漂移。[同程序单独替换 UV 的 43 帧对照](evidence/uv-frames.csv)中，1558、1566、1575 的 8 位 RGB 最大通道绝对差依次为 2、4、5，面积平均最大为 0.000198。全部 43 帧中，平均差最大的是 `qy-through`，为 0.02646。隔离比较使用同一光照条件，之后再接回重烘的场景探针。

## 走线、通水与误差

[实机运动记录](evidence/walk.txt)使用与程序相同的世界和碰撞函数。11 座桥各从中线和两侧往返，再走亭柱间的两个回路、长桥折线全程与夕影亭支路。关闭原有游客时 74/74 通过，63,418 次采样，共 2,977.797 米。开启时 74/74 通过，63,546 次采样，共 2,982.544 米，含 10 条绕让路线。两种模式下栏墙和亭柱的实体阻挡各 2,670/2,670 次。另有 8 个 CTest 目标通过，细化到桥头的 574 条路线单独记录。

[踏面射线](evidence/feet.csv)按不超过 50 mm 间距检查 29 条线。苏堤、断桥和长桥主体的可见面与连续脚面差不超过 9 mm。玉带中线为 −13 至 +8 mm，外侧阶面为 −82 至 +65.907 mm。曲院东西拱另见[短拱射线](clearance.json)。角色在连续坡面移动，侧阶棱角处有接近半级的可见高度差。这里没有加入逐脚 IK。

[桥体净空](evidence/lanes.csv)只测已转换桥体，与含地形和植物的全场通道分开记录。主航道按原 `westwalk_channels` 复验六桥、断桥和锦带。望山在 2.84 米宽窗口中，桥体自身余高约 3.359 米，计入场景其他物体后最窄净高约 2.095 米，最低水深约 0.337 米。玉带左、中、右三孔在同宽下实际净高约 2.879 / 3.588 / 2.851 米，长桥约 1.299 米。曲院只验 1.4 米宽，东、西拱下约 1.235 / 1.146 米。六个补充窗口各有 25/25 个遮雨点，低拱数据仅描述场景通水和可视空间，未据此改动游船路线。

## 实机批次与性能

[258 对基础画面](evidence/pairs.csv)、[38 对曲院](evidence/qy-proof.csv)和[102 对补充画面](evidence/extra.csv)包括 386 对 B0 / B5 和 12 对同版柱头长焦控制。曲院另有 10 幅同版距离控制。[33 批主记录](evidence/lighting.csv)核对新版及控制共 420 幅，场景照明数据为 131/131 块、128 样本，日志 GL 错误为 0。之后的桥头 26 对采用补坡版的 141/141 块、84 样本，GL 错误为 0。两组共 412 对 B0 / 新版，另有 22 对同版控制，其中曲院新版帧共用。全部复放 858 幅。原图哈希用于确认同一份 PNG，相机与状态由清单逐字段比对。原始实机文件在本机工程 `build-studio/bridges/`，按机位表的 group 和 frame 定位。桥头补拍文件夹是 `end-b0`、`end-before`、`end-v2`。照片候选和灰模用于诊断，全场改动也会影响光照和提交量。

[实测环境](evidence/runs.csv)与[完整分位数](evidence/profiles.csv)使用同一 B5 主批次程序。Apple M5 Pro，OpenGL 4.1 Metal 90.5，1920 × 1080，关闭垂直同步，单次 8 秒并略过前 1 秒。艺术档 4× MSAA / 3072 阴影，节能档无 MSAA / 1536 阴影。单位均为毫秒。下表总帧时间和 GPU 完整帧计时查询分别统计 P95，不能把 CPU 提交时间当成 GPU 用时。

| 机位 | 艺术档总帧 | 节能档总帧 | 艺术档 GPU | 节能档 GPU |
| --- | ---: | ---: | ---: | ---: |
| 压堤拱 `sudi-arch` | 9.13 | 7.72 | 6.61 | 4.45 |
| 苏堤长焦 `O01` | 13.81 | 9.53 | 10.79 | 7.84 |
| 夏夜雨 `sudi-walk` | 24.30 | 19.19 | 21.04 | 16.53 |
| 夕照 `O07` | 17.58 | 13.35 | 15.85 | 10.24 |
| 三孔 `P1595` | 16.35 | 13.47 | 13.06 | 10.28 |

艺术档五项均低于 33.33 ms。节能档夏夜雨 411 帧中有 261 帧超过 16.67 ms，CPU 提交 P95 为 2.06 ms。其余四项 P95 均低于预算。这里保留这次超预算记录，随后整机优化结果以 B6 总表为准。

## 复验命令

以下从工程根目录运行。示例使用 macOS、Blender 5.3.1、带 NumPy 和 Pillow 的 Python 3 和独立 CMake 构建。若从干净的工程副本复现，先按工程说明配置依赖。将 `B`、`OLD` 和 GLM 头文件路径指向对应构建。新旧可执行文件要各自搭配本版资源。发布汇总时统一安装着色器、WLM、涂层和探针。每次用新临时目录，避免覆盖母文件、既有图像和审计记录。

```sh
set -eu
A=final/art/bridges
B=build-atelier-bridge
D=$(mktemp -d "${TMPDIR:-/tmp}/westlake-bridge.XXXXXX")
P=python3
BL=/Applications/Blender.app/Contents/MacOS/Blender
OLD=build-studio/B0/bin/CGFinalProject
APP="$B/bin/CGFinalProject"
"$P" "$A/retake_bridges.py" "$D/slates" --plans-only
"$P" "$A/replay.py" "$D/replay" --blender "$BL"
"$P" "$A/repeat_uv.py" "$D/uv" --blender "$BL" --runs 26
"$P" "$A/bridge_metrics.py" "$D/metrics"
"$P" "$A/verify.py" final/assets/studio > "$D/clearance.json"
```

`replay.py` 读取现有母文件，经公共 [export.py](../../tools/studio/export.py) 和 [cook.py](../../tools/studio/cook.py) 生成临时 WLX、WLM、接触图和摘要。它要求输出与当前安装版相同，适用于未改动的交付物。要换某一处新雕件，可按下例单独重烘、重导并检查其临时资源。替换安装版后再按主流程更新目录和全局光照。下列批处理在后台运行时关闭本次保存的文件缩略图，避免读写用户目录缓存。

```sh
"$BL" -b "$A/yadi.blend" -t 1 --python-exit-code 1 \
  -P "$A/carve_bake.py" -- "$D/yadi.blend"
"$BL" -b "$D/yadi.blend" -t 1 --python-exit-code 1 \
  -P final/tools/studio/export.py -- "$D/edit-wlx"
"$P" final/tools/studio/cook.py "$D/edit-wlx" "$D/edit-assets" "$D/edit-audit"
```

从空白重建草模另有 `lotus.py`、`causeway.py` 和 `yudai.py`。例如 `"$BL" -b -t 1 --python-exit-code 1 -P "$A/causeway.py" -- "$D/draft.blend" yadi ../CG-WestLake/build-study/kai.ttf`。苏堤和断桥重制题字草模需首轮 [plaques.py](../../tools/plaques.py) 的同版字体，哈希写在 `balustrade.py`，本机文件位置为上述相邻首轮工程。母文件内的字已是可编辑几何，直接重导和运行无需该字体。草模不含之后的局部修改与雕件 AO 烘焙。

```sh
cmake --build "$B" -j 2 --target CGFinalProject westwalk_check studio_check west_check
ctest --test-dir "$B" -R '^(west|westwalk.*|studio_mesh)$' --output-on-failure
for tool in bridge_probe edge_probe
do
    c++ -O3 -DNDEBUG -std=c++17 -Iinclude -Ifinal/include -Ifinal/westlake \
        -isystem "$B/vendor/glm-1.0.3" "$A/$tool.cpp" "$B/liborchard.a" \
        -framework AudioToolbox -o "$D/$tool"
    "$D/$tool" "$B/bin/assets"
done
"$P" "$A/retake_bridges.py" "$D/pick" --base "$OLD" --app "$APP" \
    --select K1A1575 post-suolan duanqiao-arch duan-sw-top jade-window O07
"$P" "$A/retake_bridges.py" "$D/complete" --base "$OLD" --app "$APP"
"$P" "$A/benchmarks.py" --exe "$APP" --out "$D/perf" --seconds 8 \
    --only causeway distant downpour lamp three
```

完整复放会核对相机、状态、时刻、采样、尺寸、PNG 摘要、长焦提交和探针覆盖，写入 `$D/complete/checks`。选拍核对所选相机、状态、尺寸、程序及图像摘要，写入 `$D/pick/selection.csv`。没有旧二进制时，仍可运行 `--plans-only`，从新生成的 `slates` 目录选取机位文件，直接交给 [retake.py](../../tools/studio/retake.py) 的 `--slate`、`--size` 和 `--trace`。原数据读取、岸线剖面和短拱检查另见[调查表](BRIDGE_SURVEY.md)与[曲院工作台](README.md)。
