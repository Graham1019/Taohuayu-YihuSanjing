# 曲院风荷 · 双檐阁、白台与东岸茶舍

本组处理 QY-01 和 QY-04，保留既有场景的两条建筑轴线。阁楼、临水台和茶舍都在自由游览场景中绘制。桥、荷、树和场景光照沿用工程各自的资产入口。第二轮精修集中在[迎薰阁东次间、临池折扇与六级踏步](yinxun/README.md)，第 96 集合可从局部相机独立查看。

## 如何改模型

在 Blender 5.3.1 中打开 [双檐阁与白台](QuyuanPavilion.blend) 或 [东台与茶舍](QuyuanTerrace.blend)。选择构件后进入编辑模式，悬停在瓦垄、梁、窗扇或单一挂件上按 L 可以单独选中相连的网格。需要调整复用构件时，先看修改器中的「间距与重复数」。几何节点里保留了线性分布数量与步距，导出时才将实例展开。

| 集合 | 用途 |
| --- | --- |
| 00 | 根对象包含坐标、高程和朝向。保持单位米，保持根变换不动 |
| 10、20、30、40 | 依次增加主体、木作及支承、窗芯与瓦垄、滴水与接头。四层叠加绘制。层号来自对象的 `wl_asset` 属性 |
| 80 | 默认隐藏。显示后能检查步面、墙柱碰撞和遮雨范围，线框不导出到美术网格 |
| 90 | 匾额、桌椅和收伞定位。题字与漆框从独立的 [GardenBoard.blend](GardenBoard.blend) 导出，桌伞由 `TeaLanding.inl` 生成 |
| 95 | 1575、1566、1558、O02、T02 复拍机位，显示后按相机的 `survey_frame` 属性设置对应输出尺寸 |
| 99 | 检查用相机和日光。预览采用 AgX，曝光 0，Blender 工厂白平衡。预览颜色与照明不烘入资产 |

西湖水面高程设为 0，双檐阁和茶舍共用项目平面中心 East −1697.8、North 893.4。阁楼原点位于 2.005 m 台面，局部 X 方向沿引擎平面的 (0.98915, 0.14695)。东台原点高 1.218 m，沿 (0.998, 0.058)。数组通过 `(X, Z, −Y)` 装入引擎，V 方向保留。高度及方位的小数只供工程定位。不要把两座建筑的根轴对齐，否则台阶与茶台接头会移位。

## 形制证据

| 来源 | 采用信息与限制 |
| --- | --- |
| 用户原片 1575、1566 | 陶宝顶、双檐曲率和出挑、南面窗下槛、东面匾额与分间。原片分辨率分别为 4640×6960、4013×3010。前后两张接近同一眼点，视差不足以恢复独立三维尺寸 |
| 用户原片 1558 | 保留两桥与杉树遮挡、不同镜头取景下的露出比例。原片 3862×5149，裁切缩放存在多解。没有用树梢或桥的画面大小推算阁台坐标 |
| [杭州网 O02](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm) | 南面开间、四个承重脚、两翼高差和台下负空间。图幅小，承台背后做法无法确认 |
| [新华社 2023 年航拍](https://www.news.cn/foto/20230612/df1ea1517733427495bbe9e02aca4b8b/c.html) | 翁忻旸摄。辨认阁楼、茶舍、桌伞和东侧平台的相邻关系，以及屋面转角和两轴夹角 |
| [T02](https://www.theworldofchinese.com/2017/04/top-10-scenes-of-west-lake/) | 从茶台向东南望过短拱的候选反向视线。画面中白山墙属于对面九曲桥南段单层亭的候选解释，和双檐阁分开处理 |
| [杭州新闻导览](https://apiv4.cst123.cn/cst/news/shareDetail?id=395214228333527040)、[杭州网当地报道](https://ori.hangzhou.com.cn/ornews/content/2012-08/13/content_4333878.htm) | 迎薰阁为地点候选，称谓有异写。保留原有第 25 号匾额，未依据低清像素另作题字 |
| 首轮附件第 1、6–12、15 张 | 借鉴廊内框景、回纹栏杆、柱梁交错、薄檐暗面与暖光尺度。这些照片涉及不同地点，未用作本阁的尺规 |

[人工读点表](photo-controls.csv) 给出 22 处视觉控制点及像平面距离，左上角为原点。A 表示宝顶尖端，B 为可辨的角点和构件中心，C 为低分辨率或遮挡较多处的檐尖估点。1575 在原尺寸读点，宝顶偏差 6.68 px，四处檐尖 34.62 至 63.14 px。1566 按 1800×1350 读点，最大偏差 16.98 px。O02 按 740×430 读点，最大偏差 13.00 px。相机来自 [工程相机表](../survey/cameras.json)，未再施加畸变校正。原片 EXIF 焦距不直接用作复拍镜头。读点参与造型取舍，不能据此声称独立测绘精度。缺少西北立面、内梁、茶舍内部、檐角近照、台下接头、水痕与夜间灯位测绘，相关细节为可修改的推定。

## 构造与检查

- 四坡屋面各走同一转角线。筒瓦沿坡铺排，在斜脊处分段截断。瓦唇、滴水、椽头、起翘角梁和收尖的灰脊分层。窗后保留空间，西北一扇转开，斜看能穿过两层窗。上层下槛在水面上 6.74 m，底层屋面最高控制线 6.57 m。
- 白台南面保留四支承之间的开口。台面、挑梁、压顶、退台和桩脚可分别编辑。近水表层用连续截面修出磨损、石坑和高低不同的潮线，`wl_color` 逐点调节藻色与矿物沉积。水下段沿用 `kind=4, part=60`。木条 U 轴顺构件展开，端面单独平投。石材与瓦面按米展开。共享细纹、法线、粗糙度和局部照明由运行时材质与烘焙数据提供。
- [灯位表](light-sources.csv) 由导出三角片按面积加权求得。四条上檐暗灯长 0.427 m，六条下檐暗灯长 0.529 m，门楣和茶舍各一条，均宽 0.04 m。五件梁下罩灯直径约 0.20 m，高约 0.102 m。17 处发光面统一使用 `kind=12, part=-1`，门洞和上层窗保留暗部。
- [离线验证](validation.json) 将 C++ 局部代理参数与已保存的 Blender 线框逐顶点比对。87 段墙柱、5 片步面和 4 片屋盖代理的最大差异约 0.0000011 m。可见表面另做采样，10 个平地样本误差不超过 1 mm，12 个踏步中心到连续行走坡面的最大距离约 65.6 mm，约半个踏步高度。屋盖是遮雨近似平面。
- 通过求值网格的 BVH 检查南面台下 27×15 条视线，405 条全部穿过，同时命中四个柱脚中心。1575 正对上下通间各取 39×27 条视线，分别穿过 566 和 563 条。该测试只评估阁楼自身几何，实机中树、桥、茶具等仍可遮挡。
- 阁台、茶台、匾额三份母文件各有 366、133、14 件带标记的对象。求值后共 513 件，阁台 560,470、茶台 252,620、匾额 15,174 个三角形，共 828,264 个三角形和 1,053,513 个顶点。九份 WLM 合计 52,080,084 字节，按层记录见[转换审计](../audit/architecture)。这九份的退化、同位置重复面、法线反向、UV 退化与自动修复均为 0。桌伞另计。

## 东檐题字

保留原来第 25 号牌的锚点与字序，改用朱雀仿宋。面对牌面从右向左读「迎薰閣」。[匾额母版](GardenBoard.blend)的三个集合分别控制挂接与漆地、压边阶线、凸字。局部 X 朝读者右侧，−Y 朝湖，安装中心高 5.029 m。笔画的孔、侧壁、倒角与背板各有几何，构件号 528–534，见[材质回执](../audit/architecture/qy-board.json)。漆层、边线与挂钉依据构造补全，未从照片认定材质或年代。调色和刻字反射见[实机材质](../sources/quyuan/README.md)。

重导只需保存的母版。重建起稿使用[朱雀仿宋 0.212](https://github.com/TrionesType/zhuque/releases/tag/v0.212)、fontTools、Shapely 2.1 和 Pillow。将 `FONT` 指向 [SHA-256 匹配的 TTF](../../vendor/README.md)，`BL` 指向 Blender。[轮廓脚本](gilt/outline.py)以独立字体栅格结果检查加厚前的字形。迎、薰、閣在每 em 1000 像素处的交并比分别为 0.99919、0.99925、0.99897。题字按 [SIL OFL 1.1](../../assets/OFL-Zhuque.txt) 使用。

以 404 mm 字身、1.05 横向比例和 535 mm 中心距起稿，沿轮廓外扩 2.20 mm。给「薰」中部两笔留空，保留斜横和笔锋。字侧先立起 4.6 mm，再用两级斜肩托住 6.68 mm 高的贴金字面。漆面按字口开孔，避免远距离出现双层闪烁。局部厚度和漆金为造型推定。

```sh
mkdir -p build-quyuan-type
python3 final/art/architecture/gilt/outline.py "$FONT" build-quyuan-type/strokes.json
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P final/art/architecture/gilt/board.py -- build-quyuan-type/strokes.json build-quyuan-type/new-board
python3 -B final/tools/studio/cook.py build-quyuan-type/new-board/wlx build-quyuan-type/new-board/studio build-quyuan-type/new-board/audit
python3 -B final/tools/imprint.py final/assets/plaques.png build-quyuan-type/new-board/studio/architecture/qy-board.wlm build-quyuan-type/plaques.png
```

[投影脚本](../../tools/imprint.py)把实际的字面和倒角投到牌匾图集第 25 项，用于贴金表面横向起伏。其余题字、钟铭像素保持原样。随整套母版构建时这一步自动执行。

## 复现

在仓库根执行。Python 需安装 NumPy，实机转存另需 Pillow。以下写入新工作目录，保留已编辑的母文件和正式运行资源。

```sh
BL=/Applications/Blender.app/Contents/MacOS/Blender
A=final/art/architecture
T=final/tools/studio
D=build-quyuan-review
mkdir -p "$D"
for item in QuyuanPavilion QuyuanTerrace GardenBoard
do
  "$BL" -b "$A/$item.blend" -t 1 --python-exit-code 1 -P "$T/export.py" -- "$D/wlx"
done
python3 -B "$T/cook.py" "$D/wlx" "$D/studio" "$D/audit"
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/check_quyuan.py" -- "$A" "$D/validation.json"
python3 -B "$A/lights.py" "$D/wlx" "$D/light-sources.csv"
python3 -B "$A/registration.py" "$D/photo-controls.csv" --slates "$D/slates"
```

要从控制截面重建初始母文件，在新目录执行下列命令。脚本会拒绝覆盖既有母文件。手工修改仅存在于编辑后的 .blend 中，更新成品时从该文件重新导出。若改变可行走面、遮雨或碰撞，需同步修改 `quyuan.py` 中的代理参数，把生成的 `coverage.inc` 对应段与 [LotusCourt.inl](../../westlake/architecture/LotusCourt.inl) 的 BEGIN 和 END 标记间内容对照更新，再运行验证。正式替换 WLM 后还需重建索引、光照缓存与运行包。

```sh
"$BL" -b --factory-startup -t 1 --python-exit-code 1 -P "$A/quyuan.py" -- "$D/fresh"
```

令 EXE 指向本工程编译且已装入对应资产的程序。下列脚本从 OpenGL 帧缓冲转存 PNG，检查原始画幅、已登记机位、游客关闭状态与 GL 错误。`oblique` 含 13 机位的彩色及灰模，`seams` 含 12 处收头和接合，`lighting` 侧重室内与檐口，`weather` 在水面、上檐、阁内、台下和茶舍分别覆盖晴雨雾雪与日暮夜的十二种组合。

```sh
python3 -B "$T/retake.py" "$EXE" "$D/reference" K1A1575 K1A1575-clay K1A1566 K1A1566-clay K1A1558 K1A1558-clay O02 O02-clay T02 --trace
for group in oblique seams lighting weather
do
  python3 -B "$T/retake.py" "$EXE" "$D/$group" --slate "$A/$group.txt" --trace
done
```
