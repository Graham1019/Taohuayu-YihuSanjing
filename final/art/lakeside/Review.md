# 湖面、园中小景与别业的实机复核

这一组有 18 份可编辑母文件，导出 92 个带层级和材质标记的模型。按 [复拍索引](validation/pairs.csv) 可查 B5 的 703 对画面，其中 209 对为灰模。同一机位会在修形前后复用。每行均指向一次确定的程序复拍，不能相加当成独立机位数。场景脚本用了早、中、晚等不同批次的光照缓存。交付版的全场结果另在验收页列出。

对照源为 1943fcc6。图像有动态落花、水纹和鱼群，比较时固定相机、投影、时钟、季节、天气、曝光、采样配置和随机种子。场景树种和树组有变，跨版不能靠同一粒花瓣断定整帧正确。用参考照片判断体量、孔隙和明暗层次，用程序灰模看里外是否接合。在灯排、常宅和三潭，另用成品顶点和实际相机复查。

## 三潭印月　ST-01 至 ST-03

[ThreePools.blend](ThreePools.blend) 使用里外两层塔腹和五道独立孔壁。把高出水面约 53 mm 的旧底盘收薄，露出的窄唇在成品上高 15.54 mm。塔身最高 2.32 m，水下延伸至 −2.81 m。保留三座塔原坐标和原先的拍摄方向。孔内可见灯碗、蜡面与火芯，侧视时内壁会遮住光源。第一次在转角处共面顶点分离，射线会漏过，已焊接。用成品索引检查五孔上下三带，15 条居中射线可过，10 条肩侧射线和 10 条斜射线被挡，五处均能进入灯芯。上层另测 6 处透窗与 6 根遮挡立柱。[检测结果](validation/moon-stones.txt)由 [mooncheck.py](../../tools/studio/mooncheck.py) 产生。

原片 O10 和 D06、D07、D08 的水位不同。塔腹直径约 0.92 m、五孔的方位与层次参考[杭州档案](https://www.hzarchives.org.cn/info/6741)、[浙江在线的三潭报道](https://zjnews.zjol.com.cn/system/2011/09/29/017883651.shtml)和[景区资料图](https://z.hangzhou.com.cn/2021/syjy/content/content_8149418.html)。盘唇、内孔直径、烛台布置和入水长度保留为场景估计，水面以 WL1 的零高程为准。

[Imprint.blend](Imprint.blend) 将可穿过的月洞、压边、门足、题额、栏板、19 块券脸石和 115 块铺地分开。参考补图 4 的门内框景和补图 7 的门框厚度。匾字根据可辨字形重构，未贴入原图。首次阴影遮住题额，第二轮门边挤到石塔，最后一道口按 T10 检查三塔同时可见。复查发现粉墙只从洞口、墙角与压脚插值光照，整面墙被压暗。沿墙与洞口之间加入疏密不同的内点，保留近框的渐暗带，再烘焙接触光和天空可见度。组内对照为 ST/v03 的 64 对、STgate/v03 的 54 对。接入点为 [Islands.inl](../../westlake/architecture/Islands.inl)、[石灯着色](../../assets/shaders/stoneFlame.glsl)和 [westSurface.glsl](../../assets/shaders/westSurface.glsl)。

## 断桥　DQ-01 与 DQ-03 的岸侧

[BeishanSeat.blend](BeishanSeat.blend) 和 [NorthQuay.blend](NorthQuay.blend) 保留靠背斜木、端部铆钉和靠水低槽的真实起伏。用雪形态键控制四个局部雪盖，以及八组岸边积雪。雪高和融水痕随天气过渡，保留原来的踏痕衰减。初版斜板下缘融化后有亮线，重新收紧沉降目标和末根斜板的接缝。DQ/v04 共 61 对。57 份过渡记录覆盖雪转雨、晴转雪、雪转晴。压力诊断从无脚印到 25,654 个有值像素，暂停后保持不变，恢复行走后红通道和由 4,670,795 降至 4,200,250。这个数值只对应诊断通道。桥面对应[桥梁复核](../bridges/Review.md)。

## 花港　HG-01 与 HG-02

[水池母文件](CarpPool.blend)把池沿做成错台、局部水渍、压边和石缝，保留原来的五段活动边界。首版整片石板出现平滑法线拖影，改回平面与小倒角各自的法线。四种盆器 [青瓷](Celadon.blend)、[靛青](Indigo.blend)、[棱瓣](Fluted.blend)、[花盆](Myrtle.blend) 共享原花枝落点，盆口与叶梗分别检查。[Carp.blend](Carp.blend) 有 9 张 512² 纹理绘制画布，重导时由 [pondpaint.py](pondpaint.py) 读取保存的画面。鳞纹随躯干和尾柄形变，鳍根保留明暗厚度。第三次复拍在向阳浅池散射过强，第四次收回漫反射。近岸形态参考[杭州网花港材料](https://z.hangzhou.com.cn/2020/rwwhql/content/content_7733553.htm)，对锦鲤体态的解释由母文件给出。

HG/v04 有 56 对实机画面。原有游动检查以 24、60、120 Hz 各推进 180 秒，鱼尾扫掠距石沿最小约 43.2 mm，未检出所采七节身体互穿。入口为 [Gardens.inl](../../westlake/architecture/Gardens.inl)、[Life.cpp](../../westlake/Life.cpp) 和 [Studio.cpp](../../westlake/Studio.cpp)。花簇与岸树另见[植物复核](../botany/Review.md)。

## 双峰插云　SF-01、SF-02

[木船](TwinPeaksPunt.blend) 保留原扇列和艏艉方向，沿实际船壳铺设内舷、肋骨、舱板和磨亮的压条。第一次绳索没有贴住系点，第二次修垫圈，第三次五组模型连同船具通过接触检查。T08 的湖心亭一侧有 9 艘，景点默认机位的东北侧有 10 艘。三档探查下，两个泊位最小间距分别约 88.4、84.5 mm，最小干舷 44.23、31.77 mm。船体细节和吃水为图像约束下的估计，泊船不承担玩家行舟控制。

SF/layer1 共 35 对，SFboats/wood2 共 55 对。峰后雾的硬边改为按距离衰减，低雾随风漂移。使用 T08 实机输出的投影回到 800 × 488 参考平面，推定南峰偏差为 (−3.31, +19.48) px，北峰 (+3.48, +4.63) px。读点来自同图拟合，不能外推为地理精度。详见 [projected4.csv](validation/projected4.csv) 的 fit-only 行，运行时见 [Moorings.inl](../../westlake/Moorings.inl)。

## 南屏晚钟　NP-02

[钟与悬具](JingciBell.blend) 把钟唇厚度、铸带、字纹、龙首、绳结、悬木和磨亮撞座拆开。第一版纹带转角出现 11 个背向，改用径向坐标并减少字面内细分。根据 [P04 摄影，Tyg728，CC BY-SA 4.0](https://commons.wikimedia.org/wiki/File:净慈寺钟楼铜钟.jpg) 观察层次和刻字位置。题字使用项目已有授权字版重新排布，未复写全部铭文。关于高度的[杭州政协资料](https://www.hzzx.gov.cn/cshz/content/2017-01/05/content_6436827.htm)与[另一处报道](https://www.yantian.gov.cn/ytdayszxxw/lsjt/content/post_11734430.html)口径有异，保留场景原来的悬点和摆长，不按单条报道拉伸。

NP/v06 共 52 对。原茶壶与石碑拾取通道不动，新增两个通道识别钟和撞木。两档回放的命中顺序均为 3、3、6、6、7、6、6，只有撞木、冷却后点钟、F 键三次产生钟击。[艺术档](validation/taps01.csv) 和 [均衡档](validation/taps02.csv) 按真实接触时刻对齐 48 kHz 双声道录音，三次均出现 79 和 157 Hz 的能量抬升。程序接线见 [Temple.inl](../../westlake/architecture/Temple.inl) 与 [strikecheck.py](../../tools/studio/strikecheck.py)。


## 岳湖　YH-03 至 YH-05

[常宅](GableHouse.blend) 依据 1601、1604 的正山墙尖和两对烟口守住主楼坐标。[西挑檐](WestFacing.blend) 改写挑出尺寸、窗洞进深、上槛、铁花和滴水，再校对山墙。黄昏复拍曾出现一排白窗。原玻璃把新材质编号 467 读成亮灯权重，已将权重限制在旧数据的有效域，重新检查日落和夜晚。YH/villa3 的 73 对、verge/v3 的 38 对保留了正立面、背面、俯视、侧视、雨雪和对应灰模。

| 观测平面 | 左檐端横向差，旧 → 新 | 右檐端横向差，旧 → 新 | 正山尖横、竖差 | 背山尖横、竖差 |
| --- | ---: | ---: | ---: | ---: |
| 1601，6960 × 4640 | −47.50 → −10.80 | −93.36 → −12.53 | +3.68、+6.76 | +90.37、+5.27 |
| 1604，4262 × 5683 | −35.46 → +0.12 | −100.36 → −32.03 | −0.70、+8.66 | +88.76、+7.29 |

差值定义为左上原点的实机重投影坐标减照片读点，单位 px。取模型实际压顶端、三根柱中心和烟管上环，不移动主楼。两张照片各自独立求挑出深度，左端约 1.755 m，右端 −0.354 m，结果矛盾。以同一立面挑出 1.20 m 作为可编辑近似。[顶点](validation/vertices.csv)、[逐点残差](validation/balcony.csv)、[互相留出](validation/unconstrained.csv)、[裁切和焦距试验](validation/optical.csv) 分别保存。N1604 为错误画幅的反例，不能作为第三张独立照片。未将背山尖偏差转嫁给正山墙、烟囱、桥和岛。

**跨虹桥身份待核。** 树下只露亮栏片，N1601、P1604 推定桥顶与所读位置水平差约 759、703 px。改变水平瞄准能靠近亮栏，却破坏白楼对齐。需要同框露出桥券、两岸与白楼的另一方向原片。详见[枝叶取样](../botany/Review.md)和[原有相机解](validation/projected4.csv)。[FirstWind.blend](FirstWind.blend) 用三种双档有柄叶片替换中间版本复拍时在前景出现的黄色圆团，维持原来的树冠抽样、落叶碰撞和水面漂移。由材质标记、不同时间帧和 wind/profile1 的 16 对复拍确认是运动物。

**水边灯排。** [MovingHead.blend](MovingHead.blend) 分开转座、两侧吊臂、贯通轴、散热环和蓝膜镜圈。[ServiceFrame.blend](ServiceFrame.blend) 采用两种托架、活的贝塞尔导线和独立透光栅。第一轮在观众一侧铺检修格栅，遮住了原片贴灯的倒影。第二轮将西排安装在检修道外挑的通水框上，保留原来五个折点、北排和不可通行的延长段。西段安装比例 0.912、节距约 0.883 m、支架抬高 0.242 m 是从单幅图推断的局部参数。

[成品测量](validation/measured.csv) 通过程序的实例变换逐只检查 96 个吊头和底座，测点为台面中心和四个脚垫。未检出悬空，最大嵌入 5.5 mm，四档镜片中心最大变化 16.04 mm。用 P1604 六处灯心与五处托沿估计直线，近档镜片中心平均径向偏差 182.98 → 43.72 px，台沿相对拟合线的平均绝对纵差 249.82 → 6.27 px。两端灯心有遮挡，旧版名义点为光轴端，新版取实际镜面包围盒中心。[投影明细](validation/projected.csv)使用原片画幅。支承、线束去向、水下尺寸没有施工资料。[杭州网现场报道](https://hznews.hangzhou.com.cn/wghz/content/2017-08/08/content_6622360.htm)、[舞台报道](https://hznews.hangzhou.com.cn/chengshi/content/2016-09/08/content_6290019.htm)和[浙江在线资料](https://zjnews.zjol.com.cn/zjnews/202110/t20211019_23239332.shtml)只支持设施背景。两排灯和原有升降台各自独立，详见 [YueWaterline.inl](../../westlake/architecture/YueWaterline.inl)。lamps/full2 为 80 对，Riser/elevated 为 56 对。原步行 12 条共 741 m，两个开关状态均通过。常宅 16,264 个室内落点均被拦截。

## 九曜山　JY-02

[PavilionWalk.blend](PavilionWalk.blend) 以本工程地形 [bankcuts.csv](bankcuts.csv) 为基准，逐段接合脚石、六段步路、侧向排水、墙趾和台阶。初版地形露出，另两端有过渡缺口，增补斜切和夯土转角。JY/terrain3 共 63 对。查看 [stairs.cpp](../../tools/studio/stairs.cpp) 的鞋底取样与[结果](validation/soles4.csv)，中央和左右 48 cm 走线往返共 11,690 点，最大高度差 91.54 mm。附近日照很斜时，灰麻石小接缝对实时阴影精度敏感。高地投影和屋顶几何另见[建筑组](../architecture/Review.md)。

## 复拍与查错

在仓库根目录按 [导出手册](../../tools/studio/README.md) 生成资源。相机表由 [angles.py](angles.py) 维护。例子选择灯具的俯视、贴水、背面、左右斜视和原片机位。两次复拍都用相同的表，给第二次加追踪只写日志。

```sh
python3 final/tools/studio/retake.py "$OLD" "$D/before" P1604 P1604-clay --slate final/art/lakeside/truss.txt
python3 final/tools/studio/retake.py "$NEW" "$D/after" P1604 P1604-clay --slate final/art/lakeside/truss.txt --trace
python3 final/tools/studio/pair.py "$D/before" "$D/after" "$D/pairs.csv"
"$B/stage_probe" final/assets "$D/measured.csv"
python3 final/tools/studio/stage_lens.py "$D/measured.csv" "$D/projected.csv" --stations "$D/after/stations.csv"
python3 final/tools/studio/balcony.py "$D/facade" "$D/after"
python3 final/tools/studio/mooncheck.py
```

OLD、NEW 指向两个实机程序，B 为本机构建目录，D 为新建工作目录。CTests 以程序读取真实资源并复现重点检测。运行时用原来的自由观察、步行和天气控制，机位脚本不参与实际游览。
