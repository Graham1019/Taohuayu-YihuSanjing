# 迎薰阁东面两翼、茶舍南檐与粉墙

这三处沿用首轮角脊、屋面曲线和定位。实拍 1575、1566 用于核对檐口轮廓和相邻开间。局部的压口深度、仰瓦弧度、瓦当唇及披水方式按现有构件推定。下列间距来自模型，不能当作现场测绘。

## 从母版续改

- [QuyuanPavilion.blend](../../QuyuanPavilion.blend) 中搜索「东南翼」或「东北翼」。[wing.py](wing.py) 依两翼各 9 处原圆心和半径，将东坡中央的筒瓦、仰瓦、八瓣浅纹勾头与滴水接至两端角脊。各垄独立收短，尾端埋入斜脊。保留原角梁、飞椽、其余屋坡与下方灰床。
- 东北翼 9 个瓦当的圆面仍在「下檐 · 东瓦 · M」，可用材质 `508` 选中。保留瓦当与木椽所在的原组，导出时仍使用原先的切线算法。近景窄边和浅纹在「东北翼 · 下檐 · 勾头收口 · F」。
- [QuyuanTerrace.blend](../../QuyuanTerrace.blend) 中搜索「南檐」或「南檐东段」。[fit.py](fit.py) 先按原轴位修整西侧至正中 20 个素瓦当。[extend.py](extend.py) 从第 0 垄旁的半格起补完东侧 19 个瓦当，两段合计 39 个勾头、38 块滴水与 39 个朱漆椽头。滴水两肩向后退入圆口，杉椽沿用原几何。
- [slope.py](slope.py) 读取西侧至正中 284 处、东段 259 处旧搭口的位置，用连通截面取代悬空短片。筒瓦近端半圆 18 段，过约 0.82 m 收至 12 段。两段分别保留独立的网格和 UV，收进各自角脊。
- 同一茶台母版中搜索「粉墙」。压顶保留 25 处几何节点复用，轴距 220.83 mm。双向排水的筒瓦共用截面，24 道仰瓦两端折回板沿。两面 50 个素勾头各自可选。
- 在编辑模式用 L 选一件相连网格。材料、UV、点色和导出属性沿用[东次间约定](../README.md)。修改粉墙的源截面会同时影响所有副本。不要在已装配母版上重复运行装配脚本。

## 分区与米制展开

| 局部 | kind / part | 展开与测量 |
| --- | --- | --- |
| 阁楼东面两翼筒瓦、板瓦 | 7 / 518、519 | 与东坡中央共用 227.91 mm 的轴距，沿局部 +Y 排列，U 沿坡上行。筒瓦中心为第 −22 至 −14 及 +14 至 +22 垄，仰瓦朝中央偏半格。东北翼斜切末端的 V 取上一完整横断面的弧长，避免重复计入沿坡的长度 |
| 茶舍南檐筒瓦、仰瓦 | 7 / 535、536 | 沿局部 +X 排列。筒瓦中心为 `12.159 + i × 0.2403` m，i 取 −19 至 +19。仰瓦在相邻中心之间。U 从檐口沿坡向 +Y 积分，V 跨弧面，各垄有独立偏移 |
| 粉墙压顶 | 7 / 507 | 筒瓦与仰瓦的 U 从院内檐口经中央脊线走到另一侧，V 横向。继续与旧屋面共用灰陶 |
| 瓦当、滴水及收口 | 7 / 508 | 素勾头端面绕各自圆心旋转并平移 UV，侧壁沿唇弧展开。圆唇与凹面的明暗来自截面。两翼窄折边由 [arris.py](arris.py) 逐面展开 |
| 茶舍椽身与椽头 | 5 / 502、6 / 506 | 保留原椽身 UV 与椽端 46 mm 长度，椽头按斜切面和倒角展开 |

茶台地坪为水面上 1.218 m，阁楼地坪为 2.005 m。两者采用各自的局部朝向，见 [registration.py](../../registration.py)。

## 复演与验证

按[母版导出及复演](../README.md)执行。[replay.sh](replay.sh) 从首轮 Git 提取母版，先生成完整东次间和下檐中段，再分别装配两份母版。重建目录的 `base` 保存装配邻檐前的一对文件，`south` 保存东南翼已接至斜脊的阁楼，`partial` 保存东段接续前的茶台，`fitted` 保存装配后的一对文件。手工续改须另存，历史复演不会拾取后续手工编辑。

可从 `d8cb3d6` 中已完成东南翼的阁楼直接升级。在仓库根目录接上级命令运行。下列命令输出独立副本。装配另存时，[stamp.py](../stamp.py) 会将 Shading 工作区遗留的文件浏览目录清为 `//`，不改资产链接。

```sh
mkdir "$D/south"
git show "d8cb3d6:$A/QuyuanPavilion.blend" > "$D/south/QuyuanPavilion.blend"
run_bay_blender "$D/south/QuyuanPavilion.blend" -P "$Y/court/north.py" -- "$D/extended"
```

[verify_court.py](verify_court.py) 核对八份 WLM1 的索引与顶点，在 288 组位置比较筒顶与仰瓦沟底，并检查各类 UV、分区和切线。传入装配前的导出目录 `--pavilion-base` 和 `--terrace-base` 时另比对未改件。`--pavilion-south` 分别检查两翼装配前后的保留件及东北翼 9 个原瓦当的中心和半径，`--terrace-partial` 检查最终接续前后的保留范围。两次独立导出与步骤复演的八个文件均逐字节相同。

- 邻檐装配相对东次间完成时增加 91,086 个三角形，两个 S 文件均无变化。阁楼合计保留 415,290 个三角形，展开索引后顶点字节一致。
- 仅装配东南翼时，阁楼保留 418,434 个三角形。继续装配东北翼时，保留含东南翼在内的 428,298 个三角形，替换 3,144 个旧瓦件三角形，新增 13,104 个。9 处原瓦当中心和半径的最大变化均小于 0.0007 mm，18 道筒瓦和仰瓦的 U 已按弧长核对。
- 茶台相对首轮有 125,880 个三角形顶点字节一致。单独接续东段时，西段、正中瓦当、粉墙等 181,550 个三角形顶点保持一致。39 根椽身的位置、法线与 UV 未改。旧多边形瓦当移除后，椽身组全为四边面，导出器切换为 MikkTSpace，量化切线分量最大相差 3 档，手性不变。
- [checkviews.py](checkviews.py) 在 Python 中输出 16 个实机机位，在 Blender 中可另查原有的 `quyuan-walk`、`plaque-left` 和 `tile`。以下命令接上级说明运行，渲染只写预览目录。

```sh
python3 -B "$Y/court/checkviews.py" > "$D/court-stations.txt"
run_bay_blender "$A/QuyuanTerrace.blend" -P "$Y/court/checkviews.py" -- "$D/preview" tea-face tea-rake tea-low tea-join tea-run tea-turn wall-face wall-rake wall-back quyuan-walk plaque-left
run_bay_blender "$A/QuyuanPavilion.blend" -P "$Y/court/checkviews.py" -- "$D/preview" wing-face wing-rake wing-above north-face north-rake north-above north-tip tile
```

[outline.py](outline.py) 接收 WLX 目录和一份或多份实机 `stations.csv`。它对最大半径环的每条边取 8 等分，测量投影圆弧到弦的距离。按 32 个固定机位和 180 帧移动轨迹，茶舍外圈 24–42 段、粉墙外圈 20–38 段，最大误差分别为 0.4671、0.4673 像素。此值仅覆盖这批机位。
