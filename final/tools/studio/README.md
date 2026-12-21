# 从母文件回到可游览的西湖

这里的起点是 [final/art](../../art) 中保存的可编辑场景。运行包已带编译过的资源，游览不需要 Blender。以下命令在源码根目录运行。使用装有 CMake、C++17 编译工具链和 Blender 的机器。此次复建环境为 Blender 5.3.1、Python 3.12.16、NumPy 2.3.5 和 Pillow 13.0.0。Blender 使用自带 Python。外部 Python 负责索引、校核和图像统计。精确重现应尽量使用相同版本与架构。

## 曲院近观

本轮从[四株岸杉](../../art/botany/redwood/README.md)、[根际与邻枝](../../art/botany/landing/README.md)到[迎薰阁东次间](../../art/architecture/yinxun/README.md)，都能从保存的母版继续编辑。查看[贴图来源、米制尺度与烘焙](../../art/sources/quyuan/README.md)和[固定机位、运动路线与成本复核](quyuan2/README.md)。程序内按 P，点「曲院近观」。

## 一次重建

```sh
python3 -m venv build-studio/venv
source build-studio/venv/bin/activate
python3 -m pip install numpy==2.3.5 Pillow==13.0.0
python3 final/tools/studio/build.py build-studio/round1 --threads 10 --compare
```

已具备依赖时只需最后一行。Windows 可把 `python3` 换为 Python 的完整路径。若找不到 Blender 可加 `--blender "/Applications/Blender.app/Contents/MacOS/Blender"` 或传 Windows 的 blender.exe。工作目录要放在 final 之外，每次指定新目录。不要将多个工程指向同一个 CMake 构建树。

- `--compare` 比对全部重建运行数据及逐件回执。差异会使命令返回非零。先读输出的 result.json 和分步日志。跨 Blender 版本的切线、光线命中和浮点取整可能产生差异。
- 修改时可以先运行 `python3 final/tools/studio/build.py build-studio/draft --quick`。这一步跳过天空可见度与局部间接光，仅用于检查。输出包括 masters 清单、interchange 中间件、audit 回执、paint 通道、assets 资源，以及灯位和檐线投影。原目录保留。
- 确认修改后运行 `python3 final/tools/studio/build.py build-studio/install1 --build build-refine --threads 10 --install`。它完整生成资源，完成检查后备份变化文件至输出下的 previous，逐文件替换本地资源及回执，刷新清单并重编程序。工程中的路径或资产标识如有删除，需要先检查挂接位置。命令不删除淘汰文件。可加 `--cache build-studio/skycache` 复用未变的空间页。正式校核建议再做一次无缓存复建。
- 第一个命令和 `--install` 互斥。重建使用原工程的地理数据、其他运行材质和代码。光照步骤在同一套新网格上运行。CMake 需要原工程的完整依赖。请保留仓库中的第三方库和授权文件。

## 在 Blender 里改哪里

| 目录 | 入口与用途 |
|---|---|
| [survey](../../art/survey) | WestLake.blend、实机相机表和独立锚点，查构图与尺度。参考照片不会作为朝向相机的布景加载 |
| [panel](../../art/panel) | LotusCrest.blend 含实际贯穿口、活动倒角与投影节点，GLB 供交换检查 |
| [architecture](../../art/architecture/Review.md) | 阁、厅、塔、山门和楼群，可按檐口、梁架、墙窗校对 |
| [bridges](../../art/bridges/Review.md) | 券腹、桥面、栏板、落岸、刻字，检查通行面以及水线 |
| [botany](../../art/botany/Review.md) | 树干、枝簇、荷叶、岸草等原型。摆放、风与季相由程序共同完成 |
| [lakeside](../../art/lakeside/Review.md) | 石塔、舟、钟、鱼、山径、升降灯具和常宅等独立网格与交互物 |
| [sources/samples](../../art/sources/samples) | 八套高低模、绘制数据和烘焙接收面。修改后重新烘焙 |
| [audit](../../art/audit) | 逐个资源的用料、面数、轴向、界限与摘要，可用资产名反查 |

使用保存的母文件直接编辑。各资产的初始造型脚本用于另存和实验，重新运行造型会重新创建初始形状。导出工具逐一打开现有母文件，禁用自动脚本，不保存修改，不在母文件中应用修改器。

## 导出约定

1. 场景单位为米，Blender 使用东、北、上。先把对象变换作用在顶点上，法线用逆转置。烘制时一次性转成程序的东、上、南，点 `(x,y,z)` 对应 `(x,z,-y)`。原型局部原点、LOD、父子关系和挂接位置要一起检查。负尺度在转换前纠正绕序。不要手动再交换一次轴。
2. 参与导出的对象有字符串属性 `wl_asset`，形如 `architecture/…`，各段限字母、数字、连字符和下划线。同文件中多个对象可以归入同名网格。不同文件不能共享这个标识。几何节点实例要在导出求值时有实际网格。保留活动 UV、材质槽和逐角法线。需要轮廓的柱、窗、券、花瓣都应直接调整网格。引擎的自定义材质不会执行任意 Blender 节点树。
3. [export.py](export.py) 用依赖图求值并导出未量化的三角角点 WLX。材质用整数 `wl_kind`、浮点子件号 `wl_part` 和 `wl_srgb`，缺省底色从 diffuse_color 转 sRGB。几何属性 `wl_color` 乘底色，`wl_part` 可逐面覆盖子件号。同一三角形的种类和子件号须恒定。雪堆 26/337 的 `wl_thaw` 存储湿态形变键，颜色通道专门编码位移，不能重排湿态拓扑。
4. [cook.py](cook.py) 生成 WLM1 小端索引网格。40 字节顶点保留米制位置、归一化短整型法线、类别、UV、颜色、部件号与带符号切线。优先使用 Blender 的 MikkTSpace。多边形等情况用三角形 UV 导数和正交化。仅无子件号的普通硬表面允许按主轴重新投影退化 UV。特殊字面、弧腹和叶片的 UV 要在母文件修好。C++ 校验范围、字节数和 CRC。重复面、零面积面、反法线和未消除的退化 UV 会阻止全量安装。
5. [模型类型](../../westlake/Model.hpp) 和 [载入端](../../westlake/Studio.cpp) 管理语义与事务。静态件由原建筑或地形组摆放，动态件由实例组（位置、缩放、旋转、附加参数）驱动。C++ 挂接处指定近中远范围、细节尺度、投影、遮雨和拾取。新建标识需在对应组注册，替换时去掉旧几何。倒影和阴影沿用可见模型的细节选择。步行、船行边界和互动对象的控制点单独核对。

## 通道与实机

[高低模烘焙](../../art/sources/cast.py) 用 Cycles 从细模投射到接收面。运行材质的 R、G 为切线空间法线 XY，正绿，B 为粗糙度，A 为中灰上下的明暗绘制。全部按非颜色数据读取。贴图从下向上，无二次翻转。底色与时段照明分离。下表对应 [relief.glsl](../../assets/shaders/relief.glsl) 默认查找，特定部件可以覆写。

| 类型 | 片层 | 重复范围（米） |
|---|---|---|
| 4 石作 | 0 錾石 | 0.64 × 0.64 |
| 5、14、19 木作及船体 | 1 杉木 | 1.12 × 0.48 |
| 6 漆木 | 2 朱漆 | 1.12 × 0.48 |
| 7 瓦 | 3 青瓦 | 0.47 × 0.47 |
| 8 墙体 | 4 白灰 | 0.85 × 0.85 |
| 9、10 金属 | 5 旧铜 | 0.36 × 0.36 |
| 3 铺装 | 6 青板 | 0.76 × 0.76 |
| 2、15 山石及苔面 | 7 岸石 | 0.91 × 0.91 |

17 号鱼使用独立的鳞片绘制和 [koi.glsl](../../assets/shaders/koi.glsl)。21 号题字、22 号落叶与 32 以上植物有专门的纹理或轮廓逻辑。植物材质查看 [plantFragment.glsl](../../westlake/flora/plantFragment.glsl)。场景光照需要同时更新 `Skylight.bin`、`studio/daylight.bin` 和 `studio/court.bin`。庭院在 `west_daylight --court` 下单独采样。局部光照按模型身份和顶点绑定，几何变化后不能沿用旧映射。

## 校核

```sh
cmake -S . -B build-refine -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-refine --config Release --parallel 8
ctest --test-dir build-refine -C Release --output-on-failure
python3 final/tools/studio/retake.py build-refine/bin/CGFinalProject build-studio/front K1A1575 K1A1566 K1A1558 O02 T02 --trace
python3 final/tools/studio/retake.py build-refine/bin/CGFinalProject build-studio/panel --slate final/art/panel/stations.txt
```

复拍需普通图形会话和真实 OpenGL 上下文。多配置生成器请传入实际的 Release 可执行文件。省略键名与 `--slate` 即重拍 baseline.csv 中的整套机位。使用 `pair.py 旧帧目录 新帧目录 结果.csv` 比较元数据与帧内容。`--old` 只关闭本版镜头细节提升，做版本比较仍须使用首轮程序和它自身的资源。不要在录制视频时测帧率。测试输出和历史组内帧保存在工作目录，正式交付只保留必要证据。
