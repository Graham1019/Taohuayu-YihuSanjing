# 曲院岸边的树脚、岸石与邻枝

在程序内按 P，进入「曲院近观」。迎湖高杉的根际在第 7 个机位，沿径杉在第 10 个机位。镜头在原场景里，按 F7 可看变色期。岸内邻枝在第 4、8、9 个机位更清楚。树种判断与模型尺度见[杉树形态说明](../redwood/README.md)。

## 在 Blender 里改

| 母版 | 局部坐标原点（引擎的东、南，米） | 可编辑内容 |
| --- | --- | --- |
| [LandingBed.blend](../LandingBed.blend) | −1655.48，−892.718 | 桥畔向水面展开的土肩、碎石、散落的羽状枝和草 |
| [LeeBed.blend](../LeeBed.blend) | −1661.23，−911.77 | 步道与根沟间的细土缝和四簇地被 |
| [Bank.blend](../Bank.blend) | 沿用原岸石的实例坐标 | `botany/schist-0` 靠路石肩的三个面接到顶面 UV，保留断崖锐边和形态键 |
| [Underbranches.blend](../Underbranches.blend) | 沿用樟树和浅金小乔的局部坐标 | 林内两处背光枝。`qy-laurel` 有三档，`qy-honey` 只替换最近一档 |
| [Waning.blend](../Waning.blend) | 两株迎湖小乔各自的原树位 | 中远景冠形和对应近档交替方法见[浅金小乔](waning/README.md) |

两个树脚的 Blender 轴依次为东、北、上，Z 为相对水面的高度，不叠加树的朝向和缩放。集合 0 最细，1 留给步道，2 仅留土层。移动石块或修草时同时查看 0、1 的收边。根沟和草皮之间要有一圈衔接，步砖和驳石外侧没有悬出的泥片。草束可在编辑模式下按 L 选连通网格移动。保留活动 UV、`wl_asset` 和点属性。日常复导直接使用母版，制作脚本只用于在空目录重建起点。

贴图按 2.35 米幅宽使用 [eye-candy.xyz 的 Mud Forest](https://polyhaven.com/a/mud_forest)，[Poly Haven CC0](https://polyhaven.com/license)。四个原始图层嵌在两份母版中，`landing.py` 核验散列。高度信号参与土面塑形，底色、起伏与粗糙度进入[运行图集](../../sources/quyuan/README.md)。草被、碎石、根脚形状和湿度变化由地形和临水关系推定。实拍能支持栽植关系，未覆盖此处的厘米级细节。

林内两组枝条保留原树位。制作者以[上海数字植物志的樟树条目](https://shflora.ibiodiversity.net/Pages/Cinnamomum_camphora.html)辅助判断叶形。樟树叶长基础取 7.2–11.3 厘米，再按枝位修正。最近档替换 38 处、3,452 枚叶，五根最容易穿过背风杉空隙的细枝在相邻两档也保留 309 枚叶的轮廓。浅金小乔替换 45 处、1,406 枚叶，种类与季相沿用原工程。两者的实际枝序均属推定。根际旧灌丛及岸石草束的挪动量写在[种植代码](../../../westlake/flora/QuyuanDawn.inl)，保留桥面、原行走代理和地形。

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
run_bank_blender -P "$L/skirts.py" -- "$B/Grove.blend" "$D/skirts"
run_bank_blender "$B/Bank.blend" -P "$L/ledge.py" -- "$D/ledge"
run_bank_blender "$D/ledge/Bank.blend" -P final/tools/studio/export.py -- "$D/ledge/wlx"
for name in landing lee skirts ledge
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

本轮从已打包母版独立复演，上述 3、3、4、35 份 WLM 分别与正式资源逐字节一致。可用 `preview.py` 在 Blender 检查模型。实际环境、季节、气流和渲染效果在程序内验收。

## 地形或根颈改动之后

`landing.npz` 和 `lee.npz` 各冻结 361 × 361 个 1 厘米采样点，每点六个有符号 16 位毫米值。各通道依次记录土面高、根部高、岸石高、距水岸、距步道和可行走表面高，原始列名以 [rootbed.cpp](../../../tools/studio/quyuan2/rootbed.cpp) 为准。沿径杉只取地表上 83 毫米内的根脚，另循离地 1 厘米的截面描边，避免把斜伸高处的树干投到路上。

下列为 macOS 重新测量示例，沿用上段的 `D`、`L`。改动后的主树和岸石需先导到待测的完整资产目录。示例使用 Release 构建树 `build-real`。核实两栅格后可向重建命令加 `--profile "$D/lee.npz"` 或 `--profile "$D/landing.npz"`。两份新栅格均不会自动覆盖本目录文件。

```sh
c++ -std=c++17 -O3 -DNDEBUG -Iinclude -Ifinal/include -Ifinal/westlake \
    -isystem build-real/vendor/glm-1.0.3 final/tools/studio/quyuan2/rootbed.cpp \
    build-real/liborchard.a -framework AudioToolbox -o "$D/rootbed"
"$D/rootbed" final/assets "$D/landing.csv"
"$D/rootbed" final/assets "$D/lee.csv" --lee
python3 "$L/freeze.py" "$D/landing.csv" "$D/landing.npz"
python3 "$L/freeze.py" "$D/lee.csv" "$D/lee.npz"
```
