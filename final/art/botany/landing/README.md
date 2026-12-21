# 曲院岸边的树脚、岸石与邻枝

在程序内按 P，进入「曲院近观」。迎湖高杉的根际在第 7 个机位，沿径杉在第 10 个机位。最后两处是阁后杉林与树池。镜头在原场景里，按 F7 可看变色期。岸内邻枝在第 4、8、9 个机位更清楚。树种判断与模型尺度见[杉树形态说明](../redwood/README.md)。

## 在 Blender 里改

| 母版 | 局部坐标原点（引擎的东、南，米） | 可编辑内容 |
| --- | --- | --- |
| [LandingBed.blend](../LandingBed.blend) | −1655.48，−892.718 | 桥畔向水面展开的土肩、碎石、散落的羽状枝和草 |
| [LeeBed.blend](../LeeBed.blend) | −1661.23，−911.77 | 步道与根沟间的细土缝和四簇地被 |
| [QuyuanVerge.blend](../QuyuanVerge.blend) | 细冠 −1657.32，−898.72，展冠 −1657.643，−907.021 | 两处贴路的土肩、草束、石子和落叶，分别展开「岸侧细冠」或「林缘展冠」 |
| [WestVerge.blend](../WestVerge.blend) | [孤杉与阁后三株](../redwood/stand.md)的四个原点 | 四处表土、18 道露根、三边树池、五块缘石及细草 |
| [QuyuanPrivet.blend](../QuyuanPrivet.blend) | 桥头杉周围五处原有的单株坐标 | 每株一组，五档，枝条、修剪顶和对生叶可分别编辑 |
| [Bank.blend](../Bank.blend) | 沿用原岸石的实例坐标 | `botany/schist-0` 靠路石肩的三个面接到顶面 UV，保留断崖锐边和形态键 |
| [Underbranches.blend](../Underbranches.blend) | 沿用樟树和浅金小乔的局部坐标 | 林内两处背光枝。樟树与浅金小乔各用四档 |
| [Waning.blend](../Waning.blend) | 两株迎湖小乔各自的原树位 | 中远景冠形和对应近档交替方法见[浅金小乔](waning/README.md) |
| [Inlet.blend](../Inlet.blend) | −1641.211，−846.688 | 荷塘西侧一株，见[原枝端和五档修形](inlet/README.md) |
| [Quay.blend](../Quay.blend) | −1632.529，−833.079 与 −1634.379，−827.729 | 林隙两株共用五档枝条，见[枝隙与叶束](quay/README.md) |

四处树脚的 Blender 轴依次为东、北、上，Z 为相对水面的高度，不叠加树的朝向和缩放。集合 0 最细，1 留给步道，2 留土层，阁后四处还保留浅根或缘石。移动石块或修草时同时查看 0、1 的收边。根沟和草皮之间要有一圈衔接，步砖和驳石外侧没有悬出的泥片。草束可在编辑模式下按 L 选连通网格移动。保留活动 UV、`wl_asset` 和点属性。日常复导直接使用母版，制作脚本只用于在空目录重建起点。

贴图按 2.35 米幅宽使用 [eye-candy.xyz 的 Mud Forest](https://polyhaven.com/a/mud_forest)，[Poly Haven CC0](https://polyhaven.com/license)。四个原始图层嵌在四份土层母版中，`landing.py` 核验散列。高度信号参与土面塑形，底色、起伏与粗糙度进入[运行图集](../../sources/quyuan/README.md)。草被、碎石、根脚形状和湿度变化由地形和临水关系推定。实拍能支持栽植关系，未覆盖此处的厘米级细节。

## 沿荷塘变焦时检查什么

从 `K1A1566` 左侧树冠顺岸看向桥头。`inlet` 复核西侧的外轮廓，`quay-angle` 复核两株叠在一起时的枝隙。用[实机路线](../../../tools/studio/quyuan2/film.py)的 `--inlet` 在 9° 与 57.28° 间变化，`--eco` 单独复看网点。三株的造型依据是画面投影与原有树形。实拍只支持冠形、相对位置和深浅关系。

[种植挂接](../../../westlake/flora/QuyuanDawn.inl)以原点和分类确认实例。除两株共用的阔叶树外，另有 42 株仍在原种植组内，仅在换档时按各自的投影尺寸交接。后者包括金色小乔和经过枝隙投影的背景树。东侧一株矮篱保留原四档，以空档收尾，解决均衡档退远时画面最右侧整团消失的问题。调整参数时核对主画面、倒影及投影，实际树位和四元数保持一致。

## 樟树与浅金小乔的伸枝

林内两组枝条保留原树位。制作者以[上海数字植物志的樟树条目](https://shflora.ibiodiversity.net/Pages/Cinnamomum_camphora.html)辅助判断叶形。樟树叶长基础取 7.2–11.3 厘米，再按枝位修正。浅金小乔沿用原模型的物种分类和季相，两株的实际枝序均属推定。

在 [Underbranches.blend](../Underbranches.blend) 中逐档显示同名集合。樟树 38 处、3,452 枚叶，浅金小乔 45 处、1,406 枚叶。L0 的 `互生叶与叶柄` 每枚用 32 个三角形，叶柄从 `伸枝` 的真实节点长出。樟树原先穿过背风杉枝隙的 5 组、309 片叶在 L1 和 L2 仍各用 10 和 8 个三角形。其余 4,549 片叶在 L1 用 6 个三角形，保留叶柄与两对轮廓点。L2 用 4 个三角形，叶柄并入从同一芽位伸向叶肩的三角面。L3 把全部 4,858 枚叶各简化为两个三角形，保留叶基、叶尖和季相，按柄长修正轮廓宽度。

[制枝脚本](skirts.py) 在 L0 选取伸枝并记录所在母枝的顶点位置、旋转、颜色、`wl_part` 和近端着生点。换档时，上一档的原始叶簇可能被拆分或省去。脚本仅移除承自这些母枝的叶簇，按原有节点重新连接细梗，同一接点只加一次连接。修改时保持叶片的 `wl_part` 与各档一致，UV 的 U 自叶柄根部 0 增至叶尖 1。换档后在 [曲院机位](../../../tools/studio/quyuan2/stations.txt) 的 `back2` 和 `green-spring` 检查从杉林中伸入画面的叶片。用 [rings.py](../../../tools/studio/quyuan2/rings.py) 的 `honey-tip`、`laurel-tip` 对照同一眼点退远和靠近时的枝隙与边缘。

| 母版内的运行资源 | L0 | L1 | L2 | L3 |
| --- | ---: | ---: | ---: | ---: |
| `qy-honey` | 92,305 | 25,818 | 16,953 | 8,579 |
| `qy-laurel` | 220,307 | 56,395 | 37,022 | 19,391 |

表中计整株三角形。L0 按表头的资源名导出，L1、L2 分别加后缀 `-1`、`-2`。L3 加后缀 `-tip-3`。L4 沿用原树。另两株迎湖小乔的 `qy-honey-3` 由 [Waning.blend](../Waning.blend) 单独导出。

根际旧灌丛及岸石草束的挪动量写在[种植代码](../../../westlake/flora/QuyuanDawn.inl)，保留桥面、原行走代理和地形。

## 桥头低灌木和路边两株杉

在 `privet-light` 看左边，再用 `ground-eye` 贴近。第一版只换圆阔叶外形，侧看仍像扇片。现取 [南京大学小叶女贞条目](https://tian.nju.edu.cn/plantae/61/7e/c25117a418174/page.htm)的椭圆至倒卵形叶和常见叶长 1.5–5 厘米为参考，对照[上海数字植物志](https://shflora.ibiodiversity.net/Pages/Ligustrum.html)的叶序、[江苏省林科院](https://www.jaf.ac.cn/index.php?s=%2FMobile%2FShow%2Findex%2Fcid%2F41%2Fid%2F385.html)的半常绿与叶质描述及 [Will Cook 的实拍](https://www.carolinanature.com/trees/liqu.html)。仅作造型依据。私照无法核实这五处的物种、树龄和修剪史，未复制网上图片。

[privet.py](privet.py) 以独立的枝丛、冠幅、倾斜和剪桩生成五株。L0 分别有 3,179、2,135、2,345、2,698、2,602 片叶。L0–2 沿相同梢轴保留芽点，L3–4 合并小枝。蜡面、叶脉和微风沿叶柄作用，保留种植变换和阴影。分档及碰撞见 [QuyuanDawn.inl](../../../westlake/flora/QuyuanDawn.inl)。曲院其它绿篱沿用原资产。

在 `reed-path`、`flare-path` 看根脊与路边线。两株的根颈朝路内收，向湖面舒展。`rootbed.cpp` 按 1 厘米步长复测，两处低根与铺面的最小间距约为 78、46 毫米，精度限于模型与网格步长。四株根脚另有共 24 处小范围行走阻挡，近地面的细草及低碎石仍可跨过。可用 `--verge` 沿路检查，用 `--macro` 看桥头换档。

## 重建制作起点

在仓库根使用 Blender 5.3.1 和带 NumPy 的 Python 3。复演输出与人工编辑分开。`ledge.py` 只适配现有石肩拓扑，若顶点编号变化，应复查接缝。新生成的岸石也由 [riparian.py](../riparian.py) 调用同一修正。

```sh
BL=/Applications/Blender.app/Contents/MacOS/Blender
B=final/art/botany
L="$B/landing"
D=$(mktemp -d ./build-bank-XXXXXX)
run_bank_blender() {
    "$BL" --factory-startup -b -t 1 --disable-autoexec --python-exit-code 1 "$@"
}
run_bank_blender -P "$L/landing.py" -- "$B/LandingBed.blend" "$D/landing"
run_bank_blender -P "$L/landing.py" -- "$B/LandingBed.blend" "$D/lee" --lee
run_bank_blender -P "$L/verge.py" -- "$B/LandingBed.blend" "$D/verge"
run_bank_blender -P "$L/privet.py" -- "$D/QuyuanPrivet.blend"
run_bank_blender "$D/verge/QuyuanVerge.blend" -P final/tools/studio/export.py -- "$D/verge/wlx"
run_bank_blender "$D/QuyuanPrivet.blend" -P final/tools/studio/export.py -- "$D/privet/wlx"
run_bank_blender -P "$L/skirts.py" -- "$B/Grove.blend" "$D/skirts"
run_bank_blender "$B/Bank.blend" -P "$L/ledge.py" -- "$D/ledge"
run_bank_blender "$D/ledge/Bank.blend" -P final/tools/studio/export.py -- "$D/ledge/wlx"
for name in landing lee verge privet skirts ledge
do
    path="$D/$name"
    input="$path/wlx"
    if test -d "$path/interchange"
    then
        input="$path/interchange"
    fi
    python3 final/tools/studio/cook.py "$input" "$path/studio" "$path/audit"
done
```

本轮从已打包母版独立复演，上述 3、3、6、25、8、35 份 WLM 分别与正式资源逐字节一致。可用 `preview.py` 在 Blender 检查模型。实际环境、季节、气流和渲染效果在程序内验收。

## 地形或根颈改动之后

`landing.npz`、`lee.npz`、`reed.npz` 和 `flare.npz` 各冻结 361 × 361 个 1 厘米采样点，每点六个有符号 16 位毫米值。各通道依次记录土面高、根部高、岸石高、距水岸、距步道和可行走表面高，原始列名以 [rootbed.cpp](../../../tools/studio/quyuan2/rootbed.cpp) 为准。沿径杉只取地表上 83 毫米内的根脚，另循离地 1 厘米的截面描边，避免把斜伸高处的树干投到路上。

下列为 macOS 重新测量示例，沿用上段的 `D`、`L`。改动后的主树和岸石需先导到待测的完整资产目录。示例使用 Release 构建树 `build-real`。核实桥畔和沿径两份栅格后可向重建命令加 `--profile "$D/lee.npz"` 或 `--profile "$D/landing.npz"`。新栅格均不会自动覆盖本目录文件。

```sh
c++ -std=c++17 -O3 -DNDEBUG -Iinclude -Ifinal/include -Ifinal/westlake \
    -isystem build-real/vendor/glm-1.0.3 final/tools/studio/quyuan2/rootbed.cpp \
    build-real/liborchard.a -framework AudioToolbox -o "$D/rootbed"
"$D/rootbed" final/assets "$D/landing.csv"
"$D/rootbed" final/assets "$D/lee.csv" --lee
python3 "$L/freeze.py" "$D/landing.csv" "$D/landing.npz"
python3 "$L/freeze.py" "$D/lee.csv" "$D/lee.npz"
for name in reed flare
do
    "$D/rootbed" final/assets "$D/$name.csv" "--$name"
    python3 "$L/freeze.py" "$D/$name.csv" "$D/$name.npz"
done
run_bank_blender -P "$L/verge.py" -- "$B/LandingBed.blend" "$D/verge-checked" --profiles "$D"
```

## 树池与西岸

`west.py` 读取 `arch`、`ridge`、`hollow`、`brink` 的厘米测量格。原有主干、步道和岸线控制范围。实景只支持树群轮廓和站位。以下露根、铺边、积叶和潮痕均为按模型接触面作的园林补全。

* 孤杉、隙间、圆肩分别增加 7、4、7 道浅根。`ROOTS` 中每行给出角度、根颈半径、外延、宽度、起拱和侧偏。`Flare` 从对应 L0 运行网格投射接缝，按面内位置取主干的 UV、法线与颜色。根面弯向土里，草高按距根的余量约束。风动按植床身份排除木质部分。
* 临岸高梢保留原有伸到水边的根形。两块小岸石与三丛草沿坡就近移入根隙。高处投影会把悬挑石下面的土遮住，补一段伸入石下的土裙，沿坡长展开纹理，向草地逐渐淡出。
* 树池沿原有三排铺石分缝，条宽 72 毫米，间缝 3 毫米。仅五块低矮短缘石不写远景地形阴影，以免斜视时在铺地上出现跳动细线。主画面和倒影保留实形、深度与受光。植穴由土层压住原路面，路面网格本身保持连续。
* 在 `west-low` 贴地向土边看。隙间树池开向草地的一侧原有竖直土裙。按距路缘和树池外沿的距离，让壤土向草皮延展最多 98 毫米，压低边沿高度，沿坡减去突出的落枝和碎石。其余三处保留原边界。检查 `west-road`、`west-open` 的反向视角和 `west-snow` 的积雪边。
* `fitLandingRoots` 给西侧四株加 29 个低矮碰撞体。按步行半径 195 毫米验算，在每处 361 × 361 的 1 厘米格上检查静止 L0 木质部分，脚面上方 90 毫米到地面上方 1.93 米为检查区间。可站立点与高根重叠由 7,288 个降到 0。树池外 43,916 个原可走的铺地采样点均仍可走。此检查不涵盖网格点之间的任意精度或游客移动。

以下从新目录复演。沿用上文的 `B`、`L`、`D` 和编译好的 `rootbed`。`--walk` 单独存步行检查，`wood_mm` 无命中时为 −10000。普通栅格用于建模，`--walk` 表不能代入 `freeze.py`。只重建母版时可跳过循环并省略 `--profiles`。更换主干后，`--meshes` 应指向与所测场景相同的树木网格目录。

```sh
for name in arch ridge hollow brink
do
    "$D/rootbed" final/assets "$D/$name.csv" "--$name"
    python3 "$L/freeze.py" "$D/$name.csv" "$D/$name.npz"
    "$D/rootbed" final/assets "$D/$name-walk.csv" "--$name" --walk
done
run_bank_blender -P "$L/west.py" -- "$B/LandingBed.blend" "$D/west" \
    --profiles "$D" --meshes final/assets/studio/botany
run_bank_blender "$D/west/WestVerge.blend" -P final/tools/studio/export.py -- "$D/west/wlx"
python3 final/tools/studio/cook.py "$D/west/wlx" "$D/west/studio" "$D/west/audit"
```
