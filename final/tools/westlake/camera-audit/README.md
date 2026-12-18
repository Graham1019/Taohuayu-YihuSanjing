# 曲院取景复算与西湖运镜检查

本目录包含三项可独立使用的工具。照片、遥感切片、原图时间、用户文件路径和编译产物均不在其中。输入的相机位置是作品的候选视点。图上读数来自人工辨认。地图点、构造尺寸和画面控制线不能视作现场测量值。

## 只复算曲院风荷

在本目录下使用 Python 3.9 或更新版本。只需标准库，第一条命令不依赖整个工程、照片或网络。

```sh
python3 -B src/lotus.py result
python3 -B src/ridgeline.py /path/to/WestLake.bin result
```

第二条命令读取工程 `final/assets/WestLake.bin`。表格写到 `result`。随附的 `reference` 只保留候选参数的数值复算结果，不代替每次构建实际使用的机位。

- `lotus_anchors.csv` 给出 WL1 坐标和对应经纬度。原点为东经 120.145°、北纬 30.245°，x 向东，z 向南，y 相对水面向上。每度经度换算 96,250 米，每度纬度换算 110,850 米。
- `lotus_bearings.csv` 用镜头焦距、传感器长边 22.3 毫米和 6960 像素宽度换算水平角差。沿九曲桥相应直段二分求解，1566 和 1575 分别对应 z 约 −804.127 和 −803.408 米。两张图取同一候选站位，优先长焦解。图像裁切和镜头畸变会影响角差。
- `lotus_trees.csv` 用 1558 与 1566 同名的四株树顶水平射线交会，再按各照片的仰角分别反求高度。第一种假设只发生裁切；第二种假设导出缩放约 86%，将摄影点放到九曲桥中段。两种解的高度差中位数约为 2.598 和 0.651 米。缩放流程未经核实。交点代表树梢投影，不代表树根测量。
- `lotus_lenses.csv` 是候选眼点、目标、垂直视角及实际焦距像素值。`lotus_projection.csv` 列出各控制点在画面上的投影、手工读数及两者之差。像素原点在左上，u 向右，v 向下。遮挡处只记录可信的水平坐标，v 留空。`lotus_rms.csv` 仅在所有点均有两维读数时报告二维均方根误差。
- T02 取七个近桥点、四个远亭点和一个被遮挡的估计水线点。拟合联合求解三维眼点、朝向、仰角、焦距。脚本以带阻尼的最小二乘迭代计算，权重分母依次为顶柱 3 像素、坡趾和平桥 4 像素、远檐及正脊端 7 像素、水线 15 像素。软约束对应茶台东沿附近站位和参考焦段。12 点二维均方根误差约 2.683 像素，各分量合计约 1.897 像素。点位参与了拟合，此误差不表示独立摄影测量精度。
- `lotus_ridges.csv` 对当前地形三角网逐面求射线所在垂直平面与地形的交线，再沿水平距离 350 米起每 10 米取一点，至 7,490 米或可用网格边界。固定眼高 2.60 米，早期北向候选的地形最大仰角约 6.64°。从九曲桥南段看双檐阁 A 的背景约为 3.28°，看东拱 B 的背景约为 3.40°。仅计地形，未计树木、建筑和气象折射。

### 来源与范围

[2023 年 6 月新华社航拍](https://www.news.cn/foto/20230612/df1ea1517733427495bbe9e02aca4b8b/c.html)、[同组大图](https://zsrbapp.zsnews.cn/upload/20230612/bb7a324c56062e49d107971d0203e05a.jpeg)用于辨认双檐楼、茶台、矮屋及两侧短拱。[2019 年 7 月航拍](https://www.xinhuanet.com/english/2019-07/22/c_138248338.htm)和[九曲桥南段](https://5b0988e595225.cdn.sohucs.com/images/20190722/5910fbc6c54f410db3dd73ec1eae7361.jpeg)提供另一方向。[杭州新闻导览](https://apiv4.cst123.cn/cst/news/shareDetail?id=395214228333527040)提供园内建筑次序。O02 见[韵味杭州](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm)，T02 见 [The World of Chinese](https://www.theworldofchinese.com/2017/04/top-10-scenes-of-west-lake/)。相机规格参考 [Canon EOS R7](https://www.usa.canon.com/support/p/eos-r7)。

地图节点取自 [w51714392 东桥](https://www.openstreetmap.org/way/51714392)、[w51714399 西桥](https://www.openstreetmap.org/way/51714399)与 [w51714396 九曲桥](https://www.openstreetmap.org/way/51714396)，© [OpenStreetMap 贡献者](https://www.openstreetmap.org/copyright)，使用 [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) 许可。东拱 B 取轴线中点，西后拱 C 取南端向北约 73%，亭 R 沿南端向北约 24.75 米。楼 A 由多视角位置推定，名称暂记“迎薰阁候选”。旧 [w975869949](https://www.openstreetmap.org/way/975869949) 留作邻近无名建筑轮廓对比，未用于给 A 确址。

## 检查整套 F9 运镜

在 macOS 工程根目录用 CMake 生成与当前源码、资源匹配的 Release 库，然后执行本目录的 `run.sh`。编译需要 C++17、Apple Clang、AudioToolbox 和工程自带的 GLM。脚本不会创建 OpenGL 上下文。下面的命令在工程根目录运行。

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-release --target orchard
sh final/tools/westlake/camera-audit/run.sh . build-release build-release/audit
```

最后一行的参数依次为仓库根目录、相对于仓库的原生构建目录和输出目录。省略第三个参数会写到脚本所在目录的 `replay`。已有结果需要保留时请选择新目录。脚本使用静态库直接构建同一世界，复测所有已登记视点，输出文件路径相对于所选仓库。重建后的库字节摘要可能变化。请用同一轮的 `input.sha256` 和 `verify.log` 核对输入。

### 判读结果

1. `regular_rails.csv` 为 16∶9，`wide_rails.csv` 为 32∶9，`native_rails.csv` 采用各原画幅卡片的宽高比。每条使用实际 `wl::glide` 和地表高度对应的近裁距离，12 秒内每秒取 60 个时刻，含首尾共 721 姿。普通和超宽覆盖全部视点，原画幅另测所有取景卡。总数由该版程序生成的机位表决定。
2. `*_events.csv` 无事件时只有表头。CUT 表示三角面穿过近裁矩形，BEHIND_NEAR 表示落入眼点与近裁面之间的视锥。INSIDE 和 PROXY_CUT 分别表示眼点或近裁矩形进入柱墙碰撞包络。BELOW_WATER 检查最低角高度。TRANSPARENT 是切中叶片网格但交线处原始图集采样为透明的候选，仍报告复核。
3. `plane_gap_m` 和 `actor_plane_m` 为静态和动态候选到有限近裁矩形的最近间距。搜索距离分别截断在 1.45、0.35 米，来源为 `-` 时只表示搜索范围内未命中。s 后接静态批次，g 与 i 后接实例组和实例序号，均从零开始。`lowest_corner_y_m` 同样截断于 1.45 米。每行的 pose 是产生最小间距的测试工况。
4. 静态工况 0 为生成网格，1 为石木瓦等构件全部暴露时最多抬高 0.036 米的雪层，2 至 4 为撞木上提、接触和按当前时刻敲击，5 与 6 复查附加雪唇半融与初现。未通过 GPU 读回逐点积雪图。植物姿态 10 至 17 分别取春晴、夏雨、秋晴、冬雪、秋雨、春雨、夏晴、冬雾。20 至 22 检查动物、船、客车、行人和篷布积雪的若干时相。着色器中植物和人物位置由 `vertices.py` 提取为专用 C++，包含坡面站姿和雨刷。适配器只针对随附着色器，修改着色器后需要重查。
5. `native_views.csv` 由实际加载的相机导出。脚本自动以该表计算曲院五张图的 runtime 投影并与 reconstruction 候选、fit 复算分列。只重算此项可运行 `python3 -B src/lotus.py result --views path/to/native_views.csv`。
6. `model_mesh.csv` 单列建筑的机位、批次、顶点、三角形与碰撞检查。`model_edges.csv` 按 0.25 毫米网格量化无向边。单面相接的边可能来自入水构件、瓦片、门窗、铭文与装饰面，不能直接折算为可见裂缝数量。
7. `walk.log`、`garden.log`、`lotus.log`、`approaches.log` 直接运行本版 WestWalkCheck 的四个入口。曲院 70 段和堤道、净慈寺 34 段分别验证关闭与开启游客的情况。绕行只改变中间行进线，起终点保持不变。
8. CPU 抽样不替代实机美术验收或性能记录。测试优先使用近处实例的最高细节模型，动态工况有限。未穷举任意起始时刻、手动风力、季节混合、船只自主驾驶、漂移粒子、全部细节级切换及 GPU 逐像素透明度过滤。结果不覆盖两次采样之间的全部连续时间。

机器检查发现的碰撞会令脚本返回非零值，详情见事件表和步行日志。不能以清空事件表、移动建筑或放宽碰撞半径消除问题。应结合原始机位、目标和现场构造检查原因。
