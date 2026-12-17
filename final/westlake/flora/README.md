# 西湖植被、荷区与庭院

## 空间与取舍

`wl::flora(Model&)` 在地形和建筑注册后运行。采用项目统一米制坐标，原点为 WGS84 东经 120.145°、北纬 30.245°。X 向东，Z 向南，湖面 Y 为 0。岸线、堤桥、岛屿、山体和视点均由上游场景给定。植被层只在这些条件下布置树、花、草、石与荷区围桩。

岸边实拍主要指导树冠比例、分枝方向、层次和色温。单株树位、树龄、物种比例、荷区边界和花期曲线都含艺术估计。公开图片及用户照片仅作视觉参考，程序未加载这些照片作为背景或材质。场景中的树木总数也不能用于推断现场树木存量。

| 景区与视点 | 主要处理 | 参考 |
| --- | --- | --- |
| 苏堤春晓、白堤 | 沿实际道路分段交错桃柳，在桥头、分路、建筑外留空 | O01、T01、用户实拍 `_K1A1503` 的林下节奏 |
| 曲院风荷 | 浮叶、卷叶、立叶、花苞、重瓣荷花、莲蓬、残茎和枯叶分组，迎薰阁后衬杉林，临水低处穿插常绿树 | T02、`_K1A1558`、`_K1A1566`、`_K1A1575` |
| 平湖秋月 | 平台原有三个树穴各置一株疏枫。深秋只在梢头留下少量红叶，冬季露出裸枝。茶席盆枫近景逐叶构造七裂掌状叶 | [O03](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm)、[D10](https://z.hangzhou.com.cn/2021/syjy/content/content_8149418.html)、T03，枫枝借景参考 `_K1A1468`、`_K1A1471`、`_K1A1473` |
| 断桥残雪 | 北山街老悬铃木横枝、悬垂果球、枝上积雪与残荷围桩 | T04 |
| 柳浪闻莺 | 沿园内斜向步道列植垂柳，根部刷白，低处留出步行和看桥的空间 | T05、`_K1A1503` |
| 花港观鱼 | 石平台八盆花，西侧池岸低分枝红枫、金色对岸、苔石与麦冬草丛 | T06、`_K1A1352`、`_K1A1365`、`_K1A1398`、`_K1A1404` |
| 雷峰夕照、南屏晚钟 | 雷峰塔八角台基按冠幅避让，南向阶梯分层设灌木。净慈寺前古树、两盆整姿松和左右各四级草坛上的 48 株球形绿篱 | O07、D03、O09 |
| 双峰插云、三潭印月 | 山脊以连续常绿林压低杂色，局部留杉、黄叶和枫树。小瀛洲按临水步道留出亭和月门视线 | T08、O10、T10 |
| 小瀛洲南岸与苏堤系舟处 | 临水弧形金枝与垂柳分立栈桥两侧，曲折岸石间布置莎草、芦穗和浮叶 | `_K1A1459`、`_K1A1460`、`_K1A1613` 的岸景层次和色调。两处栈桥是游览设施，照片仅作构图参考 |
| 西泠桥、玉带桥与西里湖 | 收拢桥旁树冠，岸线带中布置芦草、乱石和枯荷 | `_K1A1459`、`_K1A1526`、`_K1A1595`、`_K1A1601`、`_K1A1603`、`_K1A1613` |

`huagang-maple` 是从红鱼池西岸观看斜枝和倒影的创作机位。取景点为 (-927.91, 2.39, 1368.69)，朝 (-963.7, 2.58, 1354.22)，垂直视场角 56°。实拍 `_K1A1398` 的准确拍摄点尚未确认，画面只借用逆光和树形。平湖茶席盆枫与净慈寺盆松也是场景设计。

## 建模与渲染

- `Planting.inl` 用空间网格查询屋檐、台基、墙柱、已放置的树干。乔木以树干半径向行走系统登记碰撞。程序检查地面、路径边距、视线与坡度，平台树穴和盆栽另按结构高程放置。枝叶、根系和低矮地被采用简化碰撞，极近距离转动相机仍可能见到局部相交。
- `Landmarks.inl`、`Shore.inl`、`Woodland.inl` 先放置重点树，沿零水面地形三角形求岸线与朝向，最后补山林空隙。随机种子由区域、世界坐标与植物类别派生，换天气、换镜头时保留树位。补林时保留桥头、码头、寺院和游览主视线。
- `Shapes.inl` 和 `Trees.inl` 沿空间曲线扫出带根张和锥度的树干与分枝。断桥、花港、茶席、净慈寺的专用形态分别见 `Plane.inl`、`Maple.inl`、`TeaMaple.inl`、`Courtyard.inl`。地被、盆花、盆松和修剪灌木见 `Groundcover.inl`、`Topiary.inl`。
- `Terrace.inl` 按十组分叉控制点构造疏枫，沿木质主枝向外分生细梢。近处有七裂单叶和积雪脊线，远处逐级精简。平台的四季保叶权重依次为 0.864、1、0.092、0。
- `Landings.inl` 使用 `Life.cpp` 的两处停舟点 (-502, 543)、(-884, 644)，沿栈桥朝岸的方向求地形与水面的交点，再依岸坡布置石、草与落叶。树干避让停舟点周围 7.12 米，西泠桥另留顺桥轴双向各 43.45 米的通道。`BoatTree.inl` 将金色侧枝伸向水边，两侧轻柔的芦穗在 `Groundcover.inl` 中生成。会随风飘落的树叶由 `../Drift.cpp` 从高细节树冠上采样。
- `Pond.inl`、`Ponds.inl` 以分层曲面生成荷叶、花瓣、花托和莲蓬，茎叶使用相同物候序号。夏荷与残荷取自同一片有岸距限制的水域，允许二者密度不同。残茎在秋冬分批显现。雨滴高光按荷叶局部坐标计算。
- `leafAtlas()` 程序绘制 1024×1024 RGBA 图集，内含 15 格预乘透明度的叶簇、花和枝条，以及一格树皮裂纹和苔斑。近景保留实体枝条、部分单叶与花瓣，细小叶簇用有弯曲和法线变化的裁切曲面。远景使用固定朝向、多面交叠的简化树冠。大多数乔木有五级细节，极远处可见树冠轮廓简化，快速移动偶有级别切换痕迹。
- `plantVertex.glsl` 以四季权重、积雪、风速和每株相位控制色调、保叶率、花期、荷叶出水、枝条弯曲与叶尖颤动。`plantFragment.glsl` 处理叶簇、树皮、叶脉和水珠。观察、反射及阴影使用同一组顶点变形，透明轮廓复用同一遮罩。修改源码后须同步到 `final/assets/shaders/` 中的同名文件，再重新构建或刷新运行资产。

## 复测

从仓库根目录运行。下列命令使用已有 Release 构建，生成独立的原始 PPM 截图和 CSV 帧记录。窗口虽隐藏，仍需能创建 OpenGL 上下文。

```sh
cmake --build build-release --config Release --target CGFinalProject
mkdir -p build-release/plant-review
cat > build-release/plant-review/slate.txt <<'EOF_VIEWS'
spring sudi 0 0 3 0 3.125
pond quyuan-lotus 1 1 0 0 3.125
fog shuangfeng 2 2 0 0 3.125
arch duanqiao 3 3 0 0 3.125
maple huagang-maple 2 0 1 0 3.125
tea tea 2 0 0 0 3.125
terrace @ 2 0 0 0 4 -337.2 2.73 -1039 -328 3.1 -1035 55
isle canal 2 0 0 0 3.125
landing landing-su 2 0 0 0 3.125
alder @ 2 0 0 0 3 -872.7 1.93 648 -890 1.25 643.8 25
court jingci 1 0 0 0 3.125
hill jingci-aerial 2 0 0 0 3.125
night santan-walk 2 0 2 0 3.125
hall @ 2 0 0 0 4 3.11 41.77 1256 1.42 42 1235 54
EOF_VIEWS
build-release/bin/CGFinalProject --hidden --silent --clean --no-vsync \
  --width 1280 --height 720 --survey build-release/plant-review/shots \
  --slate build-release/plant-review/slate.txt
build-release/bin/CGFinalProject --hidden --silent --clean --no-vsync \
  --width 1280 --height 720 --lake leifeng-overview --season 2 \
  --weather 0 --hour 0 --seconds 12 --log build-release/plant-review/frames.csv
```

检查荷花与莲蓬是否随风同向、冬雪下有无盛荷、月门和匾额是否可辨、塔基遗址馆内是否有枝叶穿墙。检查日志中的 `GL_errors=0`，预热后统计 `frame_ms` 中位数和第 95 百分位，同时看 `triangles`、`shadow_triangles` 与 `thread_cpu_ms`。整帧时间与 CPU 线程时间各自表示不同指标。

开发机 Apple M5 Pro 的植被专项检查中，独立构建统计到 94,470 个乔木碰撞体，合计 220,929 个植物及园林实例。37 组原型累加全部细节级别共 443,468 个三角形。此数包括共用原型的各级网格，实际帧绘制数量随镜头、焦距、阴影和镜面反射变化。地形、建筑和机位更新也可能改变实例数。独立几何检查涵盖索引、法线、有限值、退化面、同一三角形的季节标记、乔木落点与荷区水陆边界。含十景的 19 个初版样本和复核两岸、平台、茶席与西泠桥的 27 个实机样本均未记录 OpenGL 报错。运行包性能应在最终整合版本上复测。

两岸共增加 2,289 个实例，包含 2 株垂柳、2 株金叶树和 145 丛芦穗。专项检查取最高细节网格上距湖面 -0.06 至 3.25 米的静态顶点，在栈桥纵向 3.65 至 9.40 米范围内，两岸植物离板边最近约 0.11 和 0.14 米。这个数值未计风吹变形。步行复测沿西泠桥轴线从中心前后各 42 米处双向穿越，并从两处登船点朝岸各走 8.25 米再返回。茶席入口、平台步道及上述路线均可通行。

## 公开资料

图号依任务包中的参考索引、实拍分析及图片清单。额外参考如下。

- [杭州网《苏堤春晓》](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3772923.htm) 说明长堤、六桥与春日桃柳的组合。[白堤树木和种植间距报道](https://fashion.hangzhou.com.cn/rdzx/content/content_8705461_0.html) 给出约 10 米的柳树间距。程序采用桃柳交错的候选点，遇桥、步道和视线冲突会跳过。
- [李忠摄影《桃红柳绿醉西湖》](https://hznews.hangzhou.com.cn/chengshi/content/2024-03/28/content_8707648.htm) 与[西湖早春物候报道](https://hznews.hangzhou.com.cn/chengshi/content/2018-02/28/content_6809041_0.htm) 用于春桃、垂柳新叶及早春疏密关系。
- [西湖立叶报道](https://hznews.hangzhou.com.cn/chengshi/content/2024-05/12/content_8727918.htm) 和[杭州政协网《今夏西湖第一朵荷花开了》](https://www.hzzx.gov.cn/content/2025-05/27/content_9004102.htm) 用于浮叶、立叶和花期先后次序。
- [杭州网的花港赏枫、残荷路线](https://hznews.hangzhou.com.cn/chengshi/content/2022-11/03/content_8390563.htm) 与[红鱼池秋色取景建议](https://travel.hangzhou.com.cn/lyzx/content/2026-11/25/content_9376657.html) 支持池岸红枫和低角度倒影的题材。
- [北山街悬铃木秋色](https://hwyst.hangzhou.com.cn/xwfb/content/2026-11/17/content_9372636.htm) 与[断桥附近柳树补种报道](https://hwyst.hangzhou.com.cn/xwfb/content/2022-05/12/content_8252125.htm) 用于北侧街道与湖岸树种的区分。
