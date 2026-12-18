# 桥梁细部 · 同桥照片与约束

本页保留建模前的读点、机位和候选尺寸。重制后的 WLM 实测、实机回访和保留误差见 [B2–B5 桥梁复核](Review.md)。

下述读数用于建模和机位诊断。建筑物没有新增实测控制网。横纵像素从左上角起算，桥梁坐标沿用场景米制。每桥局部 x 自南向北，白堤例外，自西南向东北。y 向上，z 向轴线右侧。玉带、长桥另按各自的固定中心线。世界坐标表写东向 E 和南向 S，北向为 −S。引擎位置和场景资产均沿用[工程锚点](../../westlake/geo/Anchors.inl)与[来源目录](../../westlake/geo/atlas/PhotoReference.csv)。

## 苏堤 · 六座望柱分别读形

[杭州网 2019 年 3 月 15 日图文，梵七七／慢旅](https://hznews.hangzhou.com.cn/wghz/content/2019-03/15/content_7162087.htm)给出六桥名字、栏心、望柱及柱头近景。P09 后缀按该页面图片顺序编号，从 00 起计，含页面装饰。柱头近景各为 610 × 610，斜视的栏板和桥名帧各为 610 × 406 左右。主要用于认形、读数和辨方向。另用[杭州西湖 2022 年 8 月 13 日六桥组图](https://www.thepaper.cn/newsDetail_forward_19443734)的桥位说明与全景相互核对。P01 组图中各分图的拍摄人、具体日期和开放再用授权未逐张确认。树叶、花期和水位只能表达各图拍摄状态。项目不分发商业或未授权参考图，也没有直接把照片投射到网格上。

| 桥与参考 | 视角、细部和仍需核对的部位 | 高宽比与估高 |
| --- | --- | --- |
| 映波 [P09-26](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/1fb8fa75-20b6-4370-b303-dce33f7629b8.jpg) · [08](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/74ce4176-b110-4433-91bc-9ad87aa43b29.jpg) · [P01-887](https://imagepphcloud.thepaper.cn/pph/image/210/756/887.jpg) | 近侧面与桥面斜前方。狻猊伏坐，短宽吻部、额鬃和颈鬃方向不同，脚前有小球，腹下可透。08 显示狻猊朝桥面。无正后照片，尾背盘绕和爪数保留推定。桥旁为透空云托。| 1.397，约 356 mm |
| 锁澜 [P09-27](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/aff415f9-9a78-41b7-ac6a-9d7ebef72a88.jpg) · [10](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/6f587294-fa3d-4333-9c8c-b581d7b83445.jpg) · [P01-891](https://imagepphcloud.thepaper.cn/pph/image/210/756/891.jpg) | 近景转角可见龙首、出水、一截鲤尾与卷浪。10 另示栏心附近的起伏长纹。立雕和栏心并非一个纹样，背面转折、鱼身和栏心全图待证。| 1.819，约 464 mm |
| 望山 [P09-28](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/9d7fa829-a41f-4eec-8354-225f169034a9.jpg) · [13](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/780c0b4b-f0ef-4829-89a1-5b68eec3cbf3.jpg) · [P01-892](https://imagepphcloud.thepaper.cn/pph/image/210/756/892.jpg) | 朝桥面斜角，果形上收，顶端外翻，腹侧镌叶，托瓣、珠环与方座相接。远图可见拱脚紧贴岸边，水下基础被遮。| 1.469，约 375 mm |
| 压堤 [P09-29](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/2c4d5e75-c574-49ae-beb5-8aad0bfeed54.jpg) · [15](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/ff6b7935-b1ea-40ae-9329-e150ec14c829.jpg) · [P01-893](https://imagepphcloud.thepaper.cn/pph/image/210/756/893.jpg) | 俯视斜角，平顶下收束为鼓状上莲、下莲瓣尖向外，三层方座。栏心有两重线框，题名右起，栏间通透。远图水边有成排暗石，局部受树挡。| 1.556，约 397 mm |
| 东浦 [P09-25](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/2af59db0-c29c-4028-8b07-232cf62dad81.jpg) · [18](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/83467852-84fb-4073-9965-73a586833435.jpg) · [P01-895](https://imagepphcloud.thepaper.cn/pph/image/210/756/895.jpg) | 转角处两面可见。上层覆瓣悬挑，第二、三层瓣尖对接。按方截面每面四瓣、三层共 48 瓣与图文比对。栏心局部有云纹和圆凸起。拱脚一侧树影很深，不能读出土中石块位置。| 1.391，约 355 mm |
| 跨虹 [P09-30](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/0e97d8ad-a1db-4415-8e0a-1dc464e5cd98.jpg) · [21](https://hznews.hangzhou.com.cn/wghz/images/2019-03/15/77e536d0-7719-4078-aa75-d1473ae8abae.jpg) · [P01-897](https://imagepphcloud.thepaper.cn/pph/image/210/756/897.jpg) | 两层卷纹之间有薄石腰，侧面呈折转的连续弧线。正面每层约六道，靠转角有共享的卷端。云与水波两种解读并存。21 可辨透空云托。席纹深度、背面与泄水方向待补证。| 1.641，约 418 mm |

[原像素点](caps.csv)用方柱头可见的两面校正斜视下的宽度。设左右边为 l、r，转角为 c，弱透视条件下以 √((c−l)²+(r−c)²) 近似单边正视宽度。拿柱头至座底的像素高除以此宽度，再乘首轮普通柱 255 mm，得到上表最后一列的比例估计。仰俯、台座出挑、挡住的边缘及实际柱径都会改变结果。映波视角最偏侧，近侧边界约有 20 像素不确定。细部读数列依序为鬃下缘与坐褥面，云珠、龙首与鱼尾，果冠、托瓣与珠列，上沿、腰与瓣尖，三层瓣尖或根部，以及压盖、隔腰上下缘。没有用单张图反求桥长或移动桥心。

桥名沿用[既有题字表](../../tools/plaques.py)的繁体字。霞鹜文楷 Medium 的[授权文件](../../assets/OFL-WenKai.txt)由工程保留。桥名为排印示意。现场字形、抬头、笔锋及隶变仍以原刻拓片为准。

## 拱脚 · 先验岸再作斜接

[bank_probe.cpp](bank_probe.cpp)直接查询引擎载入的地形三角面、岸线及步道距离。沿桥轴每 125 mm 测一点，另加 1.42 m、半孔宽、券外界与两头端点。每一边各测 11 条离岸距离，11 座桥共 102,784 个记录。[shore.csv](shore.csv)在 0、0.54、1.44、3、8 m 五条剖面内记录自轴心向外第一次碰到高程 0 的 |x|。空白表示探测范围内没有交点。z0_bank 为轴外侧 z 偏置 0 处的带符号岸线距离首次过零位置，z0_half、z0_road 为同一条剖面地面达到 0.50 和 0.95 m 的位置。三者均存 |x|，并非直接存高度、坡度或法向。石桩、桥墩与建筑不在该地形函数内。

- 望山南端在 |x| 2.84–2.85 m 接水，券外缘约 2.764 m，肩石与土层之间仅余约 80 mm。北端东侧离桥 1.44 m 处存在距轴 2.875 m 的浅滩。基线绕桥看时，水边露土断面偏直。近岸加接缝、薄石和压脚时保留原河床，避开通船检验。
- 东浦南端 |x| 约 3.423 m 即见水岸，券外缘约 3.364 m，结合处总余量约 59 mm。北端约 8.43 m 见岸。两侧斜接长度应分别处理。
- 压堤两端 |x| 分别为 8.05–8.28 和 6.64–6.95 m，跨虹南端约 5.06–6.45 m，北端约 9.51–10.57 m。应在灰模和水线视点检查墙面、拱圈、插土石与檐口的连续关系。
- 航道中央 ±1.42 m 范围仍按工程的船行测试检验。望山是这组中原始水深最紧的一处，既有检查最浅床高 −0.337 m。不得靠填河床或收窄航道修补岸石轮廓。

## 断桥 · 识别材料转折

[杭州档案馆](https://www.hzarchives.org.cn/info/6791)和[杭州网的历史图文](https://hznews.hangzhou.com.cn/wghz/content/2019-12/27/content_7650195_0.htm)记录了 1921 年重修的桥面、混凝土拱券和单孔。这里的 8.8 m 主体长度与引擎包含两侧缓坡的 120 m 段口径不同。采用原轴、8.6 m 宽、6.1 m 净跨和原步行坡线。用户原片 1526 对应西泠桥，不参与断桥几何估计。

| 补证帧与许可 | 视点与用途 |
| --- | --- |
| [Suicasmo，2025-05-05，5184 × 3456，CC0](https://commons.wikimedia.org/wiki/File:Broken_Bridge_%28Hangzhou%29_20250505.jpg) | 雨天朝坡顶斜看，长边 35 mm 镜头。原图 (1930,1220) 起的 1030 × 571 读数窗中，券腹内顶约 y=195，压顶上缘 118，水位约 450–470。拱心下端有一处明显掉皮。外墙红褐、灰黄和少量浅色补石相间，砌缝不齐，券内灰面较连续。在固定廊道内不新增水口横挡。 |
| [Yinweichen，2017-07-21，5472 × 3078，CC BY-SA 4.0](https://commons.wikimedia.org/wiki/File:Duanqiao.jpg) | 日间从相近方向低角度补看。原图 (3330,1720) 起可见肩部高低错缝、石缝草和水渍，矮栏上缘平直，局部有柱脚灯。画面另一种较高护栏可能为临时设置，无法确证常年状态。 |
| [CatOnMars，2022-12-01，4096 × 3072](https://commons.wikimedia.org/wiki/File:舟游断桥.jpg)及[同日另一张](https://commons.wikimedia.org/wiki/File:断桥与两艘船.jpg)，CC BY-SA 4.0 | 舟上远望，雨雾与船体遮挡严重。可核双灯、低坡、桥心及石面明暗，无法据此判断背侧券厚或排水件准确数量。 |
| [Leiem，2019-10-05，3968 × 2976，CC BY-SA 4.0](https://commons.wikimedia.org/wiki/File:Tourists_at_Duanqiao.jpg) | 沿坡步行近景，临时围挡和人群遮挡两侧。路面较平整，不能从该图证明每块面石缝宽。 |
| [94rain，2018-12-09，1440 × 1080，CC BY-SA 4.0](https://commons.wikimedia.org/wiki/File:Duanqiao_on_a_snowy_day,_Westlake,_Hangzhou_-_20181209.jpg) · [O04](https://ywhz.hangzhou.com.cn/hssj/images/2016-06/20/001ec94849ef190110e200.jpg) · [T04](https://cdn.theworldofchinese.com/media/images/4-Lingering-Snow-on-the-Broken-Bridge_FuBen.width-800.jpg) · [D01](https://z.hangzhou.com.cn/2021/syjy/content/content_8149418.html) | 补雪景、近岸参照物和高角度堤桥关系。积雪的实况取决于降雪强度、清扫及温度，路中、墙根、灯脚差异为场景推定。 |

上表的历史资料和实物照片支持分开做石质券脸与拱腹衬层。内腹大面没有证据支持整面深凿横缝，不能把苏堤的外露块石照搬到断桥。照片横栏和浮筒会挡住船行，原课程通道继续保留。仅使用可辨的石墙、压顶与积雪关系。未辨清的护栏更替时期、修补年代、灯具型号和排水构造不作史实复原。

## 长桥 · 按栏下透空的视高核对

[O07](https://ywhz.hangzhou.com.cn/hssj/images/2016-06/20/001ec94849ef190110ef03.jpg)为杭州网景区资料，740 × 430 的夏日斜视。与 [TWOC T07](https://cdn.theworldofchinese.com/media/images/9-pagoda.width-800.png) 的 800 × 529 黄昏图及[Sinéad Yi 的雪景反向照片](https://commons.wikimedia.org/wiki/File:Pont_Long.jpg)交叉看。后者原幅 1382 × 921，页面标注日期 2016-01-15，EXIF 中的生成时间为 2022 年，拍摄日未核实，授权 CC BY-SA 4.0。用户新图第 5 张 1440 × 960 用于校验桥下反光断续、暗面分量与矮栏节奏，第二拱身份未定。不能据单张压缩透视增设一座桥。

[13 列读点](rail_reads.csv)避开立柱，记录近侧扶手顶部 t、底部 b 和桥面前缘 d，在同一列取 (d−b)/(d−t)。O07 的近侧水平段约 0.667–0.750，T07 约 0.688–0.714，反向雪景约 0.682–0.739。合并中位数 0.714。压缩图横栏本身只有 3–7 个像素，灯光溢出和后排扶手交叠会影响手读，结果用于约束通透程度。原平段从地栿顶到灯下只留 0.303 m，扶手顶 0.571 m，净空比约 0.53。拱段由低横石和外露灯架进一步压缩。目标是在原折线和立柱节距上把灯槽收回扶手，下降下缘阻挡，同时保留立柱和梁架的暗色投影。[2025 年夕影亭维护报道](https://mdaily.hangzhou.com.cn/mrsb/2025/02/26/article_detail_3_20250226A034.html)只用于确认八柱亭与拍摄方向。亭、桥、塔的相对位置不变。

相应公开照片许可见 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) 和 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)。照片仅用于本地几何读点与观察。本册提供来源链接、手读点和独立建模参数。

## 岳湖 · 玉带桥的三道天光

[杭州网的西湖申遗资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3772927.htm)支持三跨和桥亭的关系。[杭州档案馆](https://www.hzarchives.org.cn/info/6747)记录重建与雪花白石栏。[旧资料转载](https://www.newsmth.net/bbsanc.php?path=%2Fgroups%2Fregion.faq%2FZhejiang%2Froot5%2Fzone%2Fhangzhou%2FM.1110710468.Z0)与[Y08 二手条目](https://baike.baidu.com/item/玉带晴虹)的主要尺寸一致，可能同源，不能算两份独立测绘记录。按长 32 m、宽 9.4 m，中孔 4.6 m、两侧约 3.2 / 3.0 m 作为墩帽和脚座内缘的约束候选。资料没有给出测量层、两边孔的方向辨识、墩身逐层退进和分水鼻厚度。仍需施工详图或桥底近照。

以桥亭正下方 (−1347.490, −578.986) 为 E、S，局部 x 轴归一化前为 (0.955, −0.298)。保持首轮平桥 y=4.475 m、两端接坡 x=±4.45 m、桥端 x=±16 m、桥墩中线 x=±3.386 m。对用户同日原片的两个视角作联合读点。

| 原片、拍摄时间及方向 | 实机画幅与手读位置 |
| --- | --- |
| _K1A1595.jpg，5589 × 3735，2026-12-05 16:33:40，EXIF 40 mm，向南稍偏东，秋末冬初 | P1595，1863 × 1245。原片 y=2095，水面上方，较正。左孔外侧有近岸树，右孔上部有悬枝。用桥墩内缘和立式桥台边线读孔宽。 |
| _K1A1603.jpg，4640 × 6960，2026-12-05 16:41:06，EXIF 40 mm，向东南，岸前有残荷 | N1603，1504 × 2256。原片 y=3681。左孔和中孔可见桥墩背侧线，右孔外沿有树枝，近侧另有枯叶。双眼栏板、灰白分水石、分层墩帽较清楚。 |

用[原机位矩阵](../survey/cameras.json)按原片和实机像素比重投影。每条孔边均在 z=±4.718 m 两端求投影，按遮挡取内侧交集。[读点表](yudai_edges.csv)按目标手读、旧形体、候选形体列出像素和带符号残差。候选把水面以上中段半墩宽从 0.918 改为 0.598 m，两侧桥台在该高度的内脸退至 |x| 8.045 m，梁底降至 3.588 m。作为局部拟合，这一组数不具备测绘精度。真正的压脚、支座、分水鼻、砌缝和枝叶还会遮住若干像素，不能把下表当作最终画面的自动分割结果。

| 镜头 | 读得的三孔宽度 px | B0 投影 px | 候选投影 px |
| --- | --- | --- | --- |
| 1595 | 97、151、91 | 66.90、115.27、49.52 | 93.20、135.66、81.64 |
| 1603 | 79、190、103 | 37.85、155.28、67.35 | 83.67、191.93、127.38 |

两幅共十二条可见边的绝对残差均值从 18.50 降到 7.17 像素，六个孔宽的绝对差均值从 36.47 降到 9.91 像素。最明显的剩余误差是 1603 右孔偏宽约 24.38 像素，其内缘和 1595 的右侧读点不支持继续对称收墩。孔顶纵向残差分别为 +0.19 和 +1.94 像素。六个平段柱位在投影中保留，横向最大偏差 15.56 像素。原片存在裁切、透视、拍摄位置和镜头模型误差。两视角相机固定，未通过移桥或单独改焦消除这些误差。

[后岸射线](yudai_land.csv)按每孔 1/8、1/2、7/8 三处横坐标，在平面上每隔 1 m 查询同一场景的实际岸线。depth 是从桥心沿局部 z 量得的深度，x、z 为引擎世界东、南坐标。water_y_px 是这一处水位 y=0 在原图上的重投影，top_m 为该处射向孔顶附近所达高度。岸边低枝、倒影和干荷的遮挡仍需由实机复拍判断。

- 1595 中孔延伸至 z 约 1826 m 的南岸，跟踪到 E、S 约 (−1048.55, 1240.57)，水线纵坐标约 2073，手读约 2068。孔内大部应见远水与远岸，底部受桥体和栏灯反射影响。
- 1603 中孔延伸至 z 约 323 m 的苏堤，E、S 约 (−1178.78, −293.27)，水线纵坐标约 3674，原片岸前有枯梗，明暗分界约 3697。孔顶之下可见约 7 m 高的近岸柳枝。左、右孔后岸分别在 z 约 228、422 m 处。三孔中出现树枝是正常情况。不能整片清空植被或在桥洞后加自发光片。

YH-04 另对 _K1A1601.jpg（6960 × 4640，16:40:13）与 _K1A1604.jpg（4262 × 5683，16:41:18）使用 N1601、P1604 固定机位留照。这里的桥侧与栏杆受树挡，保留现有跨虹桥轴、岸线和常宅相对位置。桥下仰角 under 用于复核跨虹，与本节的玉带三孔分开。

## 可重放的采样

在工程根目录使用已构建的库。以下为本机 macOS 配置。若构建目录或 GLM 依赖路径不同，可改 B 与对应 -isystem 路径。诊断只读引擎数据和机位。镜头脚本沿用工程 Python 依赖。保存首轮二进制旁原来的着色器和资源，换新执行文件时两者也一并切换。

```sh
set -eu
B=build-atelier-bridge
D=build-studio/bridges/survey
A=final/art/bridges
mkdir -p "$D"
c++ -std=c++17 -O3 -Iinclude -Ifinal/include -Ifinal/westlake \
    -isystem "$B/vendor/glm-1.0.3" "$A/bank_probe.cpp" "$B/liborchard.a" \
    -framework AudioToolbox -o "$D/bank_probe"
"$D/bank_probe" final/assets > "$D/bank.csv"
python3 "$A/survey_routes.py" --out "$D" --bank "$D/bank.csv"
python3 "$A/sightlines.py" --probe "$D/bank_probe" --out "$D"
APP=build-studio/B0/bin/CGFinalProject
OUT=build-studio/bridges/precheck
R=final/tools/studio/retake.py
python3 "$R" "$APP" "$OUT" $(cat "$D/reference_keys.txt") --slate "$D/routes.txt" --size 1440x900
for WH in 1480x860 1600x1162 1920x1080
do
    python3 "$R" "$APP" "$OUT-$WH" --slate "$D/states-$WH.txt" --size "$WH"
done
```

首轮共 258 帧，其中目录固定帧 46 张、桥体近景与斜视 131 张、天气与望柱视距补拍 81 张。17 批均在原 OpenGL 隐窗中输出，日志中 GL_errors=0，保留相机、采样、全景提交统计及图像 SHA-256。读点与几何拟合均先于本轮资产替换，替换后的同机位结果见[原 258 幅配对表](evidence/pairs.csv)。
