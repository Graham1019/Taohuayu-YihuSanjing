# 曲院风荷 · 岸杉与迎薰阁

在西湖按 **P → 曲院近观**，点机位后再按 **P**。用 `;`、`'` 前后切换。上半区的十处先看树，按 **F7** 切到秋季。从第 1 处沿右侧天际线看向梢顶，第 3、4 处看侧面与背面，再从第 5、6 处沿低枝找到成对的线形叶。按 **F6** 看夏季。下半区前八处从门左一跨转到柱础、台阶、格扇、铜件、匾额和东檐。最后两处是阁后杉林与树池。按 **A/D** 横移，左拖转向，Shift 加滚轮变焦。**F2** 开统计，**K** 切换艺术与均衡档。

## 本轮改了什么

- [岸杉形态说明](../../../art/botany/redwood/README.md)和[编辑方法](../../../art/botany/redwood/workflow.md)记录树形、四株差异、低枝与 16 组立体枝样。保留林带位置。同景的[桥外孤杉与檐后树群](../../../art/botany/redwood/stand.md)从四种树形延伸到双梢两株。十株按成熟水杉的初冬色建模，实拍不能逐株定种或断龄。另修[水口垂柳](../../../art/botany/landing/drape/)。地面见[根颈、土层与邻枝](../../../art/botany/landing/README.md)。
- [迎薰阁](../../../art/architecture/Quyuan.md)保留原址、上层和大屋面走势。重点为[东次间、六级石阶与门扇](../../../art/architecture/yinxun/README.md)。向临池侧、[翼角和茶舍邻檐](../../../art/architecture/yinxun/court/README.md)接续。匾额从右往左读。榫缝、铜件、木种与修补位置按可见结构推定。
- [表面与用料](../../../art/sources/quyuan/README.md)记录五项 CC0 取样、原尺寸、授权和打包方式。可见倒角与搭接来自网格，法线与粗糙度由贴图和运行材质保留。天光、局部反射和檐下遮蔽随既有照明更新。全局曝光、季节逻辑、调色和后处理强度保持基线参数。近处铜底板单独提高接触遮蔽的采样精度。
- [程序挂接](../../../westlake/flora/QuyuanDawn.inl)、[阁楼挂接](../../../westlake/architecture/Yingxun.inl)、[模型目录](../../../assets/studio)、[资源清单](../../../catalog.json)与[逐件审计](../../../art/audit)可按资源名对应。重新编辑母版后按[全量复建流程](../README.md)在空目录生成、检查并比较，保留手工校准过的母版。

## 如何判断一次改动

第一轮终点 `2ded3045a407dcd022896003b9f5ed727c3ce3d7` 为对照。先查材质链路，再冻结材质做形态小样，最后回到原环境转动、顶光和背光复看。下表记录决定保留或退回的观察。屏幕数值用于复现特定现象，不能替代视觉检查。

| 位置 | 试验与取舍 |
| --- | --- |
| 隔岸 `K1A1566` 与侧背 | 只细化距离档次后，侧面和低枝仍有成排的大尖片。保留主干、枝领、曲折渐细的分枝、下垂梢与不对称缺口。中景由附着在枝端的弯曲载体承接，低枝按独立距离展开。 |
| `frond` 和 `blade-top` | 连续 alpha 覆盖在斜向亮边产生细密网纹。改用四档覆盖和长轴取样。侧视仍显成线的 27 处换成立体梗。给近叶加折脉、收圆钝端，降低斑点强度。极近个别端部仍能看出折角。 |
| `--cuticle` 夏季第三段 | 更改近枝影图范围仍有亮斑跳变。将大冠与局部阴影分通道后定位到大冠采样。保持模型不动，仅改近处滤波。15 帧/秒时第 143、150、164 帧附近，三个固定小区的相邻帧亮度变化峰值约从 9.86、7.37、5.84 降到 2.01、2.21、1.05，满量程 255。统计仍包含叶片和水面运动。 |
| `--under` 低枝后方 | 对准背景绿树的深色丫杈，变焦时局部换档。保持其落叶锚点，单独调整投影阈值和过渡。10 帧/秒时两次交界的重投影差约从 18.0、17.6 降到 5.1、4.4。 |
| `root` 与 `lee-shore` | 实测树根已入土。移开穿根草丛，按岸线补根趾、裸土、枯枝和岸边草。第四株右下亮石有一道暗边，回查具体三角形，修正石料 UV。 |
| `bay`、`post`、`step` | 第一版石侧面出现黑块，修正接收面的连接。木纹横带读成石纹，调整柱面方向、孔隙频率与端面。阶鼻、常走路径和础脚的潮痕各自定位。保留檐下局部回光，未用全屏提亮。 |
| `handle`、`plaque` | 删掉突出的圆片式连接，多次调整环、销、钉帽和反射方向。匾字保留笔锋与侧壁，退回掠射时出现三角斑的版本。极斜角仍可见屏幕空间遮蔽的暗边。 |
| `wing-rake`、`tea-low` | 只修局部三垄会把缝推到隔壁。翼角接到角脊，茶舍南侧和东侧继续补搭接。检查 `--court` 前 1.5 秒右上瓦当与滴水交界。 |
| `fork-edge`、`fork-turn`、`fork-cross` | 逆光时两组相交梢轴曾读成折线。回投主路线第 182、202、223 帧，调整末级分叉、弧度和枝端承托，保留透空。 |
| `back2`、`peak` | 位于天空前的侧枝末端偏直，横移时两处短枝侧向缩成橙色长刃。保留各自分叉，改用带分叶的实梗，弯曲空节间，复看两段各 61 帧的移动。短枝间的负形比原来窄，枝轴仍能从树冠中辨出。 |
| `privet-light`、`root-shift` | 低灌木换叶型后仍有大扇面，按对生枝叶重做桥边五株。近档交替时主根外沿有重影，将三档低处截面和起伏对齐。 |
| `reed-graze`、`flare-graze` | 根脊伸上步砖。按厘米网格检查，向土侧收根趾，补地被。四处树脚的补充阻挡避开桥面和路面。 |
| `north-lip`、`north-tip` | 主路线第 487 帧掠过东北翼时旧瓦切回。沿相邻九列续到角脊，以原有勾头圆心和半径为准。 |
| `roundel`、`tip-rim` | 一排亮圈过齐，八瓣尖削。重做 45 处近景浅浮纹，44 片滴水的折边收细。上肩原有顶点藏在勾头里，照度在整片三角形内偏低。仅补 72 个采样点到每片滴水，用相同 256 条射线重算。局部恢复灰陶，保留边缘接触。 |
| `shaft`、`stone-cut`、`--casting` | 柱纹过直，同块石料重复。分别调整柱芯附近的弧纹、手触区反光和晶粒方向。在原有曝光、雨、晚霞和夜灯下看柱体转面及阶鼻。 |
| `--showcase` 第 172、185、209 帧 | 低枝迎光一面的叶肩排得太齐，先保留 5 根短枝的修整，再按同样尺度补到 15 根、591 枚叶。复查叶柄、叶轴和侧光，保留弯曲的轮廓。极侧向仍可能压成一线。 |
| `back2`、`green-spring` | 低分辨率下，眼前枝叶提前换成远景整簇。用两段真实伸枝的范围补充树冠中心判断，再沿相同生长点简化单叶。保留其他树的原判定。 |
| `--overhang` 均衡档 | 向树外退，延续到第三档仍会在浅金树上看到整块网点。让同一枚叶片的柄和叶身按生长点一起换档。较大的旧簇按局部纹理分区，错开交接。720p 第 95 帧整片变淡的现象减轻，310 帧樟树左上仍有细点。 |
| 主路线 117–149 帧，`--coast` 87–95 帧 | 只拓宽叶缘过渡会使叠叶漏白。四点直接裁切能打开逆光细梢，但轻风下单帧亮点增多，换档中还出现整片透白。先在完整像素组内求纹理导数，再执行换档裁切。按四点平均覆盖率和枝条固定顺序分配样本。检查右侧和中央树冠、定机位左上白云前的小枝。 |
| `handle`、`clasp`、`pull` | 铜环内侧的暗圈在关闭屏幕遮蔽的临时诊断中消失。原 6 对采样在这块 7 毫米粗的环内形成分层。仅在 516 号背板上测 30 对，混合像素分别按环和背板深度求遮蔽。第 300 帧内侧的断续亮点减轻。 |
| `tile`、`step` | Windows 程序在软件渲染的多重采样下出现条纹。直射阴影诊断复现了条纹，底色和间接光正常。简单地回到像素中心会让 Mac 之前的边缘接缝重现。改在同一覆盖位置插值相对位置除以齐次 w 和 1/w，再还原接收点。 |
| `back2` 均衡档 | 低成本路径提前执行枝丛裁切，本机的 OpenGL 画面在侧梢上留下整块实色。把需要导数的取样移动到分支前，主画面和深度路径保持同一顺序。960 × 540 的 Mac 与 x64 软件渲染在右上角同一 20 × 20 区域的通道平均绝对差从 64.67 降到 4.57，仍需实体 Windows 驱动复查。 |
| `arch-view`、`row-over`、`row-winter` | 实拍对应的偏锋和窄梢在原版像巨型交叉叶片。直接代换迎湖四杉会抬高梢顶，保留原栽植与干形，另做四种冠形。冬梢调整承托。保留枝头不规则的小空隙。 |
| `--spires` 240–359 帧 | 左边另有四株老树换档时切掉侧枝。两株常绿树更换切换方式，两株杉树复用偏锋和隙间的五档。六版盲审取左侧剪影较稳、透空较好的组合。侧逆光时细枝仍有闪点。 |
| `--footing` 155、217、234 帧 | 水边小石和草曾穿根。换位后发现悬挑石下还有黄带，垂直投影遗漏了侧面的坡。延展湿土，按坡长校正落叶比例，接回草丛下的裸土。 |
| `--footing` 322、335–339、408 帧 | 浅根的 UV、色调和法线从主干的实机网格取样。分叉方案在极近处出现针尖或草丝，保留逐渐入土的单根，草丛按距根余量收短。该处逆光仍偏暗。 |
| `hollow-left`、`hollow-right` | 树身曾压住步砖。沿原砖缝做三边树池，略低的短缘石在远景阴影中跳动，保留可见实体及受光，仅排除五块短缘石的投影。 |
| `west-low`、`--understory` | 树池开口朝草坪的一边像一张裁开的土皮。硬切、等高收边和缓坡同位对照后保留缓坡。树根没有跨上步道，短枝和碎石随土边退回。 |
| `arch-back`、`arch-view` | 两根迎着天空的细梢在侧看时只剩叶子。依据原连接点让木轴向上微弯，交叉面共用同一段枝节和季相。上方金梢在均衡档仍有零星间断。 |
| `K1A1566`、`--bank-light` | 五组秋色在同刻检查。最红的一组让逆光亮梢连片，单独加透射时内层仍偏灰。留下一组温和的叶色变化和来自相邻叶片的暖光。只作用于变色杉叶，保留其他季节。 |
| `--inlet`、`--bank-light` | 左缘旧树缩成刺，低档整个树顶缺失。一株保留 225 个短梢端点，另两株共用枝架并独立换档。沿岸第 270–271 帧金叶和均衡档林隙第 493–494 帧右侧矮篱属于另外两株，沿用原树位与网格，改按投影交接。 |
| `--inlet` 第 42–62 帧 | 同一枝隙忽明忽暗，固定风仍复现。定焦后亮度稳定。放大阴影滤波核会冲淡冠层层次。让两处树冠在长焦共享固定尺度的局部影图。21 像素检查窗的相邻帧绿色均值最大跳幅约从 66 降到 3.4，均衡档从 45 降到 3.3。数据来自同一版树形开关局部影图的对照，原版此处的树形不同。 |
| `wire`、`twin` | 固定眼后留暗斑，环内侧反射近处底板。`--macro` 第 455、457 帧的小亮点在单独钳制背面时仍存在。517 细铜件改在有覆盖的采样点读法线，极斜边缘不再用三角形外的值。 |
| `tea-join-wet`、`wing-rake-wet` | 增加屋檐取样后，雨中瓦背出现锯齿横纹。分查受雨量、法线和天空方向权重，后者把上檐和天空交界映得过锐。扩大反射积分范围，依入射角衰减筒瓦擦边的高光，内折边按原始外法线遮挡。 |
| `--runoff` 第 6–10 帧 | 筒瓦侧面有一条平切亮斑。只关瓦面雨点即可消失。保留原雨点时序，沿瓦肩连续减弱。两组入选候选中，盲审偏爱稍亮的一组，制作复核与逐帧投影检查更偏向温和的一组。保留后者。天际窄缝、前景雨丝仍可能出现亮点。 |
| `--double-top`、`--treetop` | 检查两株次梢与临水主梢。在原树位重排承托枝，顶部保留空隙。仰拍时个别细梢仍会随覆盖率略变粗细。 |
| `--curtain` | 从水口看对岸，旧柳冠像块平板。让枝条分层垂落。少数细枝从远处仍读成线。 |
| `--north-return`、`--gable` | 沿东北翼角回看迎薰阁，再看茶舍两侧山墙、托木与收边。校正面朝向和檐口搭接。贴近背檐仍能看见几段深色短线。 |
| `--inscription`、`hall-dusk`、`title-night` | 朱雀仿宋的三字保留正面、收边和厚度。沿院内亮面至廊下核对反射、接触阴影和檐下回光，检查夏日、雨雾和夜景。夜间匾额随环境变暗。 |

## 固定画面和录像

在工程根目录使用 [上层说明](../README.md) 的 Python 环境，另备 ffmpeg。以下示例为单配置 Release。`BASE` 指向首轮独立构建，使用那一版自己的资源。`X` 与 `BASE` 均指向实际程序。输出目录每次换新。不要用新版关闭细节的选项代替首轮。

```sh
S=final/tools/studio
T=$S/quyuan2
D=build-look/session-1
X=build-real/bin/CGFinalProject
BASE=../CG-WestLake-Refine/build-refine/bin/CGFinalProject
mkdir -p "$D"
shoot_quyuan() {
  python3 "$S/retake.py" "$1" "$2" K1A1566 K1A1566-clay K1A1558 K1A1575 \
    quyuan-fir quyuan-walk quyuan-walk-clay --slate "$T/stations.txt" --trace
}
shoot_quyuan "$BASE" "$D/before"
shoot_quyuan "$X" "$D/after"
python3 "$S/pair.py" "$D/before" "$D/after" "$D/pairs.csv"
python3 "$T/film.py" "$BASE" "$D/a" --fps 30 --ffmpeg ffmpeg
python3 "$T/film.py" "$X" "$D/b" --fps 30 --ffmpeg ffmpeg --before "$D/a"
python3 "$T/film.py" "$BASE" "$D/wide-a" --showcase --ffmpeg ffmpeg
python3 "$T/film.py" "$X" "$D/wide-b" --showcase --ffmpeg ffmpeg --before "$D/wide-a"
```

`stations.txt` 含 315 行，另加 7 个原始机位，共 322 组。主表 `stations.csv` 由实机回写。`pair.py` 检查两侧机位、种子、钟点、天气、画幅、视场角、光照和模拟时间等 44 个字段及帧文件。`K1A` 开头的游戏画面是相机复拍。私人实拍仅作同景对照，未提供像素级配准，也不随源码分发。

默认视频 19 秒。两端加相同参数可切到 `--macro` 低枝与材料、`--passage` 廊下、`--needles` 枝梢与根、`--coast` 迎风与背风、`--sweep` 往返换档、`--bank-light` 临岸树冠、`--court` 相邻檐口与匾额、`--under` 仰视变焦、`--cuticle` 叶面、`--verge` 根际、`--casting` 柱、石与瓦、`--spires` 阁后树冠及 `--footing` 树池和岸石。`--understory` 检查窄梢、树池和草皮，`--inlet` 检查林隙与两侧枝影，`--runoff` 沿夏雨中的檐口拍摄 15 秒。`--overhang --width 1280 --eco --fps 30` 沿两处伸枝依次往返，各 9 秒。新增 `--double-top` 双梢与 `--north-return` 东北翼角各 16 秒，`--curtain` 垂柳、`--gable` 山墙、`--treetop` 梢顶、`--inscription` 匾额各 12 秒。配合 `--ffmpeg ffmpeg` 传入 `--compact` 可使用临时目录编码，保留视频、机位和核对表。需要逐帧查看原始图时省略这一项。`--showcase` 为 20 秒的七段宽画幅路线，默认 3840 × 1608、24 帧/秒。石阶和铜环使用实机镜头的对焦，其余五段不启用景深。两版用同一参数表，编码仅转换色彩格式，不调色、不插帧。`--eco` 改用均衡档。`zoom.py` 接受多个 `--under` 的原始输出目录。视频时间由引擎步进，不能用于推算帧率。

## 定位材质问题

先在 Blender 打开 [BaySurfaces.blend](../../../art/sources/quyuan/BaySurfaces.blend)，看 0.5 米方板的纹理方向、比例与斜光。`samples.py` 只在本次内存副本里把额外的原图对照格改成纤维通道。`diagnose.py` 复制构建目录中的查看器和同级 assets，在副本上替换纹理，保留结果供比对。请用构建目录中的程序。

```sh
BL=/Applications/Blender.app/Contents/MacOS/Blender
A=final/art/sources/quyuan
"$BL" -b --factory-startup -t 1 --disable-autoexec --python-exit-code 1 -P "$T/fixture.py" -- "$D/axes"
python3 "$S/cook.py" "$D/axes/loops" "$D/axes/studio" "$D/axes/audit"
python3 "$T/diagnose.py" "$X" "$D/axes" "$D/debug"
P=$D/boards
"$BL" -b "$A/BaySurfaces.blend" -t 1 --disable-autoexec --python-exit-code 1 -P "$T/samples.py" -- "$P"
python3 "$S/cook.py" "$P/loops" "$P/studio" "$P/audit"
for mode in 5 11 14; do
  WL_INSPECT=$mode WL_MATERIAL_RIG_DIR="$PWD/$P/studio" python3 "$S/retake.py" \
    "$X" "$P/gl-$mode" --slate "$P/board.txt" --size 2560x1280
done
python3 "$S/compare_swatches.py" "$P" final/assets/studio/bay.bin
python3 "$T/leaflight.py" "$X" "$D/shadows"
```

检查 `kinds` 的构件身份、`grid` 的 40 厘米方格和方向、`unreplaced/replaced` 的寻址变化。`roughness` 含 31/255、232/255 两个极端。`flat/direction` 对照四组变换，方向法线在两轴、镜像与反射变换下符号应为 ++、−+、+−、−+。`alpha`、`face`、`normal`、`pigment` 与 `tint` 核对叶簇裁切、正反面、法线与季色。八块板各取 12,769 点，读取实际 OpenGL 输出与 CPU 采样结果对比。此次平均绝对误差在 0.334–0.345 级之间，故意上下翻转后为 3.85–7.91 级，满量程 255。

## 细节与成本

四点过滤只在主画面请求并实际取得四倍多重采样、着色器支持 `GL_ARB_sample_shading` 时用于杉树图集。四个点用来估计像素内短枝的面积，不依赖驱动给出的采样顺序。图集在制作时按 0.479 的轮廓校准每层缩小纹理。四点分别取预乘数据，按覆盖加权还原叶色。枝条的固定次序与细节交接共用原来的深度测试。其他多重采样使用原来的透明度转覆盖，均衡档、阴影和倒影保持单次裁切。诊断 `alpha` 看图集的原始轮廓，`footprint` 的蓝通道看实际覆盖比例。

[细节计算](../../../westlake/Detail.hpp)按画面高度、垂直视场、范围和实例缩放换算冠层投影。建筑使用包围盒近端深度和构件尺寸。主画面、倒影、遮雨与阴影使用同一帧的选择，保留远距上限。伸枝用树冠中心距离和枝段包围球表面距离两倍的较小值，再按同一投影公式换算。系数 2 来自背光与春季近枝的窗口尺寸对照，离开局部后仍按冠心选档。`rings.py` 固定风相位在每个边界两侧取样，结合往返视频核对。细枝落到一个像素以下时，均衡档的高反差轮廓仍会有颗粒。

```sh
python3 "$T/viewbook.py" "$X" "$D/panel"
python3 "$T/rings.py" "$X" "$D/levels"
python3 "$T/rings.py" "$X" "$D/levels-eco" --eco
python3 "$T/rings.py" "$X" "$D/sprays" --height 720 --eco --group honey-tip laurel-tip
python3 "$T/outer.py" "$X" "$D/outer"
python3 "$T/outer.py" "$X" "$D/historic" --historic
python3 "$T/film.py" "$BASE" "$D/pull-a" --inlet --fps 30
python3 "$T/film.py" "$X" "$D/pull-b" --inlet --fps 30 --before "$D/pull-a"
python3 "$T/inlet.py" "$D/pull-a" "$D/pull-b" "$D/jumps"
python3 "$T/outer.py" "$X" "$D/outer-zoom" --slate "$D/pull-a/route.txt"
python3 "$T/benchmark.py" "$BASE" "$X" "$D/after/stations.csv" "$D/timing" \
  --seconds 20 --skip 2 --keys K1A1566 side back2 frond blade-top root quyuan-walk handle step tile tea-rake row-over arch-view hollow-right ridge-bank inlet quay-crown
python3 "$T/benchmark.py" "$BASE" "$X" "$D/after/stations.csv" "$D/inventory" \
  --inventory-only --keys blade-top quyuan-walk
python3 "$T/coverage.py" build "$D/probe"
python3 "$T/coverage.py" capture "$D/probe"
python3 "$T/coverage.py" capture "$D/probe" --eco
```

近景阴影以 51° 为参考角度固定覆盖宽度，飞高后逐渐扩大。镜头视场角和树木换档仍由玩家控制。`WL_NO_CANOPY_DEPTH=1` 关闭长焦局部影图，`WL_KEEP_INNER_SHADOW=1` 保留被近景影图覆盖或落在两株群外的提交，`WL_KEEP_PLANT_ORDER=1` 恢复原树组顺序。这些开关供直接调用程序时诊断。`outer.py` 在两个质量档核查裁剪前后逐像素相同，保留不一致的原图。`film.py` 等配对工具会清除外部诊断开关。

单独运行计时，关闭录屏、视图诊断和其他重负载。固定为 1920 × 1080、关闭垂直同步，分别读取主画面与全帧的提交、帧时间和 GPU 计时可用性。库存记录 OpenGL 各类存储的逻辑大小，驱动额外开销和实际驻留未测。用 `coverage.py build` 的 `--source` 参数指向另一棵首轮源码树可以建立对照。它另建带采样查询的程序，按十一株、35 个机位统计主画面的栅格样本、通过 alpha 与通过深度的样本。用屏幕像素数乘每像素样本数归一。层间有遮挡，`layers_at_depth` 记录通过透明裁切的样本数除以通过场景深度测试的样本数。不能把十一株相加当作唯一可见面积，也不能用查询程序报告实际帧时间。

## 渲染器交叉检查

`ports.py` 只用于驱动排查。它用同一组 54 个机位，每档 960 × 540。此处的 `K1A1566` 不用作构图验收，正式横幅仍为 1840 × 1380。每边需要与各自构建配套的资源。两端均生成 `art` 和 `eco` 子目录并保留原始 PPM。下例把第一端写到 `host-a`，另一端重复后带回 `host-b`。

```sh
python3 "$T/ports.py" plan "$D/portable.txt"
mkdir -p "$D/host-a/art" "$D/host-a/eco"
"$X" --hidden --no-vsync --clean --silent --slate "$D/portable.txt" --width 960 --height 540 --survey "$D/host-a/art"
"$X" --hidden --no-vsync --clean --silent --slate "$D/portable.txt" --width 960 --height 540 --survey "$D/host-a/eco" --eco
python3 "$T/ports.py" compare "$D/host-a" "$D/host-b" "$D/drivers.csv"
```

先核对模式、画幅、镜头与环境，两端 CPU 归一化方向容差为 0.00001。表中记录各自的提交、原帧散列、八位通道绝对差、任一通道相差超过 20 的像素数以及最显著的 20 × 20 区块。用差异大的位置返回实机复看，未要求跨驱动像素一致。此轮第二端为 x64 程序经 Wine 和 Mesa 软件渲染。实体 Windows 驱动、显卡性能与音频仍需另测。
