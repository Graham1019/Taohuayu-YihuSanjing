# 壶中西湖 · 曲院样板与建筑复查

本册记录 B2 至 B5 的建筑部分，覆盖曲院两项、平湖两项、柳浪门楼、雷峰两项、净慈寺山门和九曜山与玉皇山四项。桥、荷、树、钟与撞木、山径台阶及全场性能另见各专项。可编辑文件在本目录，运行时读取 [WLM 网格](../../assets/studio/architecture)，模型在原场景内参与自由游览、遮挡、阴影和水面反射。

## 怎样查一张图

[逐帧对照索引](evidence/stations.csv) 记录 531 对实际 OpenGL 帧。用 frame 查找名称，再按 before_path 和 after_path 从工作树根定位原尺寸 PNG。两端均校对帧名、相机、镜头、原始口令、时间、季节、天气、太阳方向、游客开关、画幅、质量与图像 SHA-256。每行保留绘制次数和提交三角数，这两列没有记录帧率。

| 阶段 | 同机位对数 | 其中彩色 / 灰模 | 本机检查目录 |
| --- | ---: | ---: | --- |
| B4 曲院，含桥、荷、岸树的联合样板 | 224 | 162 / 62 | `build-studio/B4/before` 与 `build-studio/B4/after` |
| B5 建筑，含反向、室内和长焦 | 307 | 198 / 109 | `build-studio/arch/b5/prior/<组>` 与 `build-studio/arch/b5/lf08/matrix/after/B5-<宽>x<高>` |

B5 使用专用构建。它保留该阶段的首轮复拍程序和加载路径，新版装入本目录最终 60 份 WLM，并重新编译正式渲染器，包含山地光照相机修正。灯光采用 64 采样，10 批复拍日志均为 131/131 组匹配、零 GL 错误。全部帧关闭游客。后续全场组装会改变周边地物、光照缓存和提交量。发布包以全场复测为准。工作目录不随每个源包分发，使用 [异机复拍步骤](checks/README.md) 可从索引重放原始镜头，包括任意两份兼容程序的 A/B。

## 可编辑边界与尺度

- 在 Blender 5.3.1 中用米制建模。湖面高程 0，Blender 的 X、Z、负 Y 对应场景局部横轴、高度、进深。装配时再按场景锚点与方向变换。UV 保留 V 方向，长料的 U 沿木纹或构件长度。旧场景已有尺寸和经纬度优先，本文小数用于接合与复算。
- 10、20、30、40 集合的对象写有 `wl_asset`。S、M、D、F 依次叠加主体、支承、细部和近看装饰，运行时按视角逐层提交。80 为步面、墙柱和遮雨辅助线，90 为程序原有构件的定位。雷峰塔的 70 是七个关联预览扇区，改动南侧原扇区即可检查一圈。
- [实物检查](evidence/physical.json) 从运行文件读取三角形，核对源文件、网格摘要、包围盒、单位、轴向、材质编号与语义，再做 72 组透空、支承、接地、净高和接缝采样。15 份母文件导出 1,398,559 个三角形，共 105,568,828 字节。展开塔的八重阵列后，全部层合计 2,196,986 个三角形。每层的退化面、位置重复面、反法线、零面积 UV 和 UV 自动修复均为 0。这里统计可交付网格的总量，单帧提交另看实机表。
- [行走与遮雨](evidence/route.csv) 依次测试 29 条路线的正反方向和两种程序状态，以及 90 个遮雨点的两种状态。116 次通行与 180 次定点检查全部通过，通行距离合计 3,554.201 m。切换内部访客开关仅检验旧逻辑的兼容性。它没有改变交付默认状态或增加人物。

## QY-01 · 上下两道檐口

**主看** `K1A1575`、`K1A1566`、`K1A1558`、`O02`、`T02` 及同名灰模，近处用 `QY-Clerestory`、`QY-Bracket`、`QY-Joinery` 和 `QY-Back`。源文件为 [双檐阁](QuyuanPavilion.blend)，装配见 [LotusCourt.inl](../../westlake/architecture/LotusCourt.inl)。

从宝顶、正脊、檐角和柱网控制双檐曲线。先把上层折扇与下层门窗分离，明确角梁与通窗的交接，再做筒瓦、瓦当、滴水、穿枋和椽头。经历檐下整片过暗、窗扇姿态过齐和转角盖缝过厚三次修正。梁下罩灯与檐后窄灯露出受控，夜间留出暗面。旧匾额编号 25 沿用。1575 正对上下通间各发出 1,053 条射线，可从中穿过 566 与 563 条。

用户原片 1575、1566 取景相近。1558 被两桥与树遮挡，只作反求露出量的辅助。[杭州网 O02](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm) 补南面开间，[新华社航拍](https://www.news.cn/foto/20230612/df1ea1517733427495bbe9e02aca4b8b/c.html) 补阁楼与茶台朝向。[T02](https://www.theworldofchinese.com/2017/04/top-10-scenes-of-west-lake/) 白山墙作为对岸单层亭的候选视线。迎薰阁名称、背立面和角梁做法仍有不确定性。[22 个图像读点](photo-controls.csv) 中，1575 宝顶差 6.68 px，檐尖约 35 至 63 px。其余镜头的分辨率与误差见 [曲院专项](Quyuan.md)。

## QY-04 · 白台、承重脚与东台

**主看** `O02`、`QY-LowSouth`、`QY-BaseE`、`QY-BaseW`、`QY-Under`、`QY-TeaEast`、`QY-TeaRear` 与 `QY-Reflection-clear-day` 及该眼点的晴、雨、雾、雪与昼、暮、夜组合。白台随阁楼，东台和茶舍独立在 [QuyuanTerrace.blend](QuyuanTerrace.blend)。

两座台保留各自的方向和高程 2.005、1.218 m。拆开压顶、梁首、侧墙和桩脚。初版水线有连续暗带，复拍后按每根桩脚的轮廓另做湿边、矿物积渍和局部色差。茶舍四角改用共享方柱，窗扇各自退让。旧桌、椅与伞由程序保留。台下 3.22 × 0.62 m 的窗口 3,403 条水平射线全部穿过，四根近水脚为相反对照，各截住 3,403 条。1575 镜像通道实际通过 290,577 个采样。

原片可辨四个承重点和横向留空。柱背、水痕、连接件与 17 处暖光的精确位置为造型推定。附件 1、6 至 12、15 用于覆檐、透空构件和室内外亮度关系。详见 [灯位](light-sources.csv) 与 [代理对照](validation.json)。

## PH-01 · 临水平台

**主看** `O03`、`PH-rail-day`、`PH-shore-day`、`PH-side-night`、`PH-side-rain`、`PH-porch-sunset`、`PH-tea-day`。对应 [MoonQuay.blend](MoonQuay.blend) 和 [Gardens.inl 的 autumnMoon](../../westlake/architecture/Gardens.inl)。

保留 23.3 × 11.15 m 台面、三处树穴和原 12 个铁灯的柱位。三面望柱、栏脚与栏身分开，按石块调整入水形状和水线色差。初版灯脚形成连续亮条，改为分段灯罩和外折沿受光，透过栏口可见湖水与对岸。南面开口采样通过 2,428/3,403，两侧各为 2,385/3,403。O03 在主通道和倒影各提交三层，倒影样本通过数 38,816。

[O03](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm) 可见临水长边、两重窗光和背后的屋面，[T03](https://www.theworldofchinese.com/2017/04/top-10-scenes-of-west-lake/) 补另一个侧面。按 740 × 430 画幅读点，O03 实拍平台左端约 x=190，新旧程序都在 x=223 附近，原程序台面露出偏短仍在。镜头裁切、取景年代、平台原尺寸均未核实，保留原台面、茶席和地标坐标。1411 的庭院喷雾仅限现场设施参考。

## PH-02 · 花窗、陈设与拾取

**主看** `pinghu-fret`、`pinghu-windows`、`PH-window-day`、`PH-window-night`、`PH-blind-rain`、`PH-interior-day`、`PH-reverse-day`、`PH-lintel-day`、`tea` 和 `teacup`。见 [MoonHall.blend](MoonHall.blend) 和 [pinghu.py](pinghu.py)。

用户 1473 的花窗只用于分解构件，结合[御书楼资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3773065.htm)与附件 6、8、10、15 判断檐下亮度。西窗先按四组上部连接和 17 处下档节奏分料，再把下折线提高 153 mm，打开书架后侧。折扇、边挺、搭接、磨边、暗插销和窗后书卷保留厚度。内退灯纸仅在选定窗格内，框景中央保持空透。窗后陈设、室内分区和纸窗透光强度为推定。

在实际网格上发射 83 × 41 条射线，下档通过 1,976 条，上档 1,736 条。中段宽 3.35 m 时有 6 条被两侧回钩截住，收至 2.95 m 则全部通过。[画质档](evidence/portal-art.txt)与[节能档](evidence/portal-eco.txt)均以 1440 × 900 执行原拾取回归。书可选择和展开，壶柄空隙、壶嘴空隙、两只杯和托盘的悬停值均为 0，柄缘、壶嘴壁和壶身为 2。遮挡柱、树干、石与镜中目标都未触发通行。未调整石碑或茶壶特效。

## LL-02 · 柳浪门楼

**主看** `liulang-walk`、`LL-entry-night`、`LL-backlit-rain`、`LL-soffit-day`、`LL-jamb-day`、`LL-coping-night` 与 `T05`。使用 [WillowGate.blend](WillowGate.blend) 和 [liulang.py](liulang.py)。

保留 12 根柱轴与两侧原匾。重做收分、柱头托座、端梁、檐底承托、瓦口和脊端。由 [O05](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm) 判断横脊上的四道显著分隔。[T05](https://www.theworldofchinese.com/2017/04/top-10-scenes-of-west-lake/) 只用于门后林道纵深。原片局部过曝，背侧构造、灯具截面和石料仍为推定。五个通行净空各 3,403 条射线全部通过。

初版檐底过亮、脊线与柱脚过暗。试过加强地射，复拍后把光源拆到柱头上下、脊沿与柱脚，退入罩壳并补灯座。LL-entry-night 同区域的编码亮度中位数，脊顶从 94 到 156，两侧柱脚从 131/134 到 172/173，横梁从 173/173 到 94/94，天空维持 40。数据为 8 位 RGB 加权读数，无法换算实景照度。保留[七轮取样](evidence/lanterns.csv)，其中 ll04 为试灯低采样，最终对照用 64 采样。

## LF-02 · 五层转角、塔刹与回廊

**主看** `leifeng-roof`、`leifeng-gallery`、`LF-oct1-day` 至 `LF-oct8-day`、`LF-bells-day`、`LF-brace-day`、`LF-aisle-day`、`LF-spire-day`、`LF-strap-day`、`LF-cross-sunset`、`O07`、`O10` 及各自可用的灰模、雾与夜景。使用 [Leifeng1](Leifeng1.blend)、[2](Leifeng2.blend)、[3](Leifeng3.blend)、[4](Leifeng4.blend)、[5](Leifeng5.blend)，装配见 [Towers.inl](../../westlake/architecture/Towers.inl)。

先做第二层完整转角，在 lf03 轮转看八个方向、廊内、腰栏和玻璃内退陈列，再推至其余四层。每一层导出一个 45° 扇区，正 X 侧持有角梁。各层每扇区瓦垄数为 47、39、37、35、33。保留程序塔刹和拉索，末端金属扣落在高程 88.314 m 的实物挂眼。原 17 号匾外移 0.825 m 让开承托，塔中心和各层通行标高保持原值。

[仰视照片](https://www.sohu.com/picture/398359523) 用于承托和金属收头，[侧面照片](https://vakantio.de/en/blog/xiefuzi-reise-blog/leifeng-pagode) 用于红格、蓝匾和上下层连接，[角铃照片](https://you.ctrip.com/sight/hangzhou14/2033.html) 用于三枚小铃的层次。采用[现代保护性塔体](https://www.thupdi.com/project/view?id=1782)的形制。[高度资料](https://m.thepaper.cn/baijiahao_6867916)列出的分段值和总高未能相互印证，保留现有程序的层高数组。悬挂细节、玻璃后物件和金属接头没有逐件测量。

有两次由实机画面引出的修正。

1. 在 O10 原眼点另设 6° 镜头看塔。晚霞下红色内衬从顶坡穿出，改为仅保留外露檐腹，内部另设低平顶。近裁面仍为 0.11 m。固定尖顶采样区 1,502 像素，偏红像素由 814 降至 0。见[四轮读数](evidence/tower.csv)。O07 按 740 × 430 对照，[照片](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm)塔尖约在 (103,153)，重制约 (102,151)。右侧亭顶约在 (661,186)，程序约 (662,201)，约 15 px 的纵向差异仍在。没有为消除此差异移动长桥或亭。
2. 俯看塔刹时发现坡上间断暗痕。将实物铜瓦两侧边线与板面三角形逐条作纵剖，在两条折线的全部转折处复算高度。首版 382 条侧缘都有局部悬空，最宽约 96.1 mm。使瓦垄跟随板面控制线，边缘下压 14 mm，五层复算 7,750 个点后浮缝为 0，瓦冠净高最小 40.62 mm。保留[首版](evidence/rolls-first.csv)、[修后](evidence/rolls.csv)与[七个近观方向](angles/upper-check.txt)。最后一轮只改变 D 层，展开后增加 26,560 个三角形。五层合计 S 36,048，M 163,280，D 423,240，F 183,712。远景按原位与屏幕细节选择层级。

## LF-03 · 塔基、压顶与泄水

**主看** `leifeng-overview`、`LF-paving-day`、`LF-landing-day`、`LF-grate-day`、`LF-grate-rain`、`LF-lip-day`、`LF-stairtop-day` 与 `LF-museum-day`。见 [LeifengTerrace.blend](LeifengTerrace.blend) 和 [pagoda_quay.py](pagoda_quay.py)。

台面以八边形的转折线组织石缝，逐排收分，转角加压边、落水篦、铜件及踏步收口。18 mm 石缝可看到程序原有底层，抽样检验缝中心和两侧 30 mm 处的真实高差。基座保留遗址展示区、双侧步道及原碰撞。五层回廊、博物馆前通道、两侧登塔口均双向走通。[半岛俯视](https://z.hangzhou.com.cn/2021/syjy/content/content_8149418.html) 只能帮助判断地形关系。排水构造、铺地分缝与展示区内部细节仍待近照，未复原地下遗址。

## NP-01 · 净慈寺山门与近树

**主看** `O09`、`NP-axis-day`、`NP-path-day`、`NP-wings-day`、`NP-through-day`、`NP-back-day`、`NP-round-rain`、`NP-west-axis-day` 和 `NP-west-rear-day`。使用 [JingciGate.blend](JingciGate.blend)、[JingciShelter.blend](JingciShelter.blend) 与 [Temple.inl](../../westlake/architecture/Temple.inl) 的 mountainGate。

保留入口轴、主树根、东侧原碑亭及匾额。重做黄墙内外皮、洞口券边、卷草窗芯、实开门扇、铜饰、梁下构件和檐脊。复拍发现檐底红面与上方构件相穿，后续分开内衬、墙头和接合。四个圆洞各有 1,862/2,687 条射线穿过，旁边实墙为 0/3,403。另有一棵程序散布树由植物组向西避让约 1.88 m，西亭石面从通道可见，近轴左柱仍有树干遮挡。

[O09 原片](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm)宽 740 px，门槛两端相距约 103 px，原相机投影 165.19 px。保留 O09，另用 17 个点求独立视图。退至 NP-axis、NP-path 后分别约 93.23、97.09 px。NP-axis 主树投影仍差 42.71 px。NP-free 可把门宽拟合到约 103 px，但眼点高程达 9.19 m，仅用于诊断。见[读点与残差](angles/np-controls.csv)。

[地方资料](https://www.zjmj.org/article/3918)与[游记](https://gs.ctrip.com/html5/you/travels/14/4031515.html)支持对侧有亭及碑的判断。西侧小亭仅按照片右缘白墙、深色柱和露石推定。相对山门取 (−17,−18.42) m，台高 5.273 m，平面位置估计仍可浮动数米，参数见 [jingci.py](jingci.py) 的 WEST 与 WEST_PAVING。石面留白，无新增交互。1591 属岳王庙，未用于净慈寺。钟楼、钟和撞木按独立专项核查。

## JY-01 · 九曜阁入口

**主看** `peak-teaFront`、`JY-door-day`、`JY-sign-day`、`JY-sash-day`、`JY-counter-night`、`JY-return-day` 和 `JY-back-day`。见 [Jiuyao.blend](Jiuyao.blend)、[jiuyao.py](jiuyao.py) 与 [Peaks.inl](../../westlake/architecture/Peaks.inl)。

保留原坐标和匾字，分开匾框、梁下灯罩、折扇、门套和内墙，在窗后补台面与木格。东门、北门各 3,403 条净空射线全通，路线从东门穿入并从北侧出。依据[山景图](https://pic.hangzhou.com.cn/hzyx/content/content_8533630.html)与 [Y05](https://www.sohu.com/a/511021957_121124399)辨认二层茶楼与另一座亭。室内柜台、窗扇开启角度和灯具根据遮挡与净宽推定。

## JY-03 · 福星观前院

**主看** `peak-front`、`peak-gate`、`peak-hall`、`FX-stairs-day`、`FX-ridge-day`、`FX-threshold-day`、`FX-bays-wet` 与远处 `peak-Fsun`。见 [FuxingCourts.blend](FuxingCourts.blend)、[fuxing.py](fuxing.py) 和 [gablework.py](gablework.py)。

按原三进顺序区分中央铺装、侧向收边与西院降台。保留树位、主墙与匾，重做两段踏步、入口、侧屋、脊瓦与檐口排水。首轮发现收头有 8 枚反法线，修正末端瓦垄裁切后复查归零。主轴可从入口双向走到院内。[Y04](https://www.hztyzx.org.cn/article/7801.html)用于建筑序列与朝向。院落内部缺正射图，踏步尺寸、铺地花样和壁面装饰按原轴线推定。

## JY-04 · 九曜阁脊端

**主看** `hip-over`、`hip-over-clay`、`JY-valley-day` 与 `JY-finial-day`。首轮第 291 批次的 353、357 号三角形各有两个完全相同的顶点。先在公共组面函数中排除重合端点，原批次从 1,086 变为 1,084 个三角形，包围盒保持不变。再将短坡显式收至三角面，单独排正脊、垂脊与接头。另修正旧建筑中的 96 对同位面及新茶舍试制的 16 对，见 [共边记录](SharedEdges.md)和[逐批对照](shared-edges.csv)。检查将每个批次的三点按世界坐标排序，不直接删除不同批次间相邻的接触面。

## JY-05 · 九曜阁前坡与高地投影

**主看** `hip-front`、`hip-back`、对应灰模、`JY-pitch-day`、`JY-drip-day`、`JY-hip-wet`、`JY-hip-snow`、`peak-J` 和 `JY-water-day`。沿坡排纵瓦、压口和滴沿。远处 peak-J 仍从林冠缝中见到屋身，上方枝叶遮住部分脊线。缺前后坡近照和滴水实测，1595 只作山体层次参考。

俯视时近影贴图原来瞄准水面，越过高地屋顶。改用中心射线检查地形与湖面，掠过山脊时给近处地物留出范围，对屋顶使用原遮雨代理的平均高度并在边缘过渡。局部影图大小跟随贴地高度，低地保留原计算。三个高处镜头的中心从海平面改至 185.922 m。其高度为屋盖近似值，不等同于几何脊顶。

| 机位 | 近影通过样本，原 / 新 | 远影通过样本，原 / 新 | 主通道通过样本，前后相同 |
| --- | ---: | ---: | ---: |
| hip-over | 0 / 415,121 | 7,214 / 7,213 | 13,397,409 |
| hip-front | 0 / 505,113 | 0 / 7,404 | 13,977,398 |
| hip-back | 0 / 456,992 | 0 / 7,450 | 17,668,434 |

[旧投影](evidence/channels.csv)与[修正投影](evidence/channels-fixed.csv)各测 14 帧、56 条通道记录。用 GL_SAMPLES_PASSED 查询真实绘制，通过数包含多重采样及后来被遮挡的片元。低地 6 帧两版的近影、远影、主图和倒影摘要一致。peak-J 的 1.4° 镜头主图提交 10,226 个三角形，水面倒影在画外。改用同眼点平视、垂直视场 8° 的 JY-water-day 后，镜像提交 1,598 个三角形，实际有 328 个样本通过。

重复 651 条登记与补充姿态，其中有 59 条启用中心校正。另以 5 个镜头各做俯仰、世界 X 平移、世界 Z 平移，每段 400 步。实际[15 段运动](evidence/shadow-motion.csv)的近、远影中心最大单步位移约 1.93 与 2.08 m，在贴图取整前测得。固定太阳方向的山影场 294,912 个值保持一致。位置修正会增加原先遗漏的遮挡物提交量。通道诊断需要 GPU 同步，不用于推算交付帧率。
