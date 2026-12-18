# 壶中西湖的制作与复拍

## 入口与版本

主入口是源树根部的 CMake 工程，桌面目标为 CGFinalProject。Windows x64 交付包由 Apple Silicon 主机交叉编译。需要重建同一身份时，先将下列 REV 设为发行清单里的 40 位提交号。若在 Git 检出里重建，先确认没有本地修改，再用 git rev-parse HEAD 读出。省略身份会写入 development，适合开发。

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DWESTLAKE_SOURCE_ID="$REV"
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
python3 final/tools/assets.py
python3 final/tools/assets.py --negative build-release/bin/CGFinalProject
```

Windows 交叉编译时，以 [工具链目录](../vendor/README.md) 的绝对路径设置 LLVM_MINGW。在主机复跑 PE 验证，无需在 Windows 上启动编译器。

```sh
cmake -S . -B build-windows -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
  -DCMAKE_TOOLCHAIN_FILE=cmake/WinLLVM.cmake -DWESTLAKE_SOURCE_ID="$REV"
cmake --build build-windows --parallel
python3 final/tools/check_pe.py build-windows/bin imports.json
```

不要把源码、测试机的 Mesa、Wine 或 Python 放进运行目录。源码中的 HW1/HW2 为历史记录，构建时不启用。Windows 原生 MSVC 路线见 [首页](../../README.md)。无论平台，用发布程序旁的 assets 目录重建内容，避免按当前工作目录寻址。公开数据及二次利用说明见 [资源目录](../catalog.json) 和 [地形及月面](../assets/WestLake-credits.md)。

## 共同世界

- [几何档案](../westlake/geo/atlas/README.md) 区分建筑锚点、区域、步道与相机。局部 x 向东、z 向南，湖面为 y=0 米。经度 λ、纬度 φ 用度表示。x = 96250(λ − 120.145)，z = 110850(30.245 − φ)。经纬度输入为 WGS84。不要直接套入经过偏移的互联网地图坐标。
- 先由水面关系、岛岸、堤桥和高程场生成地形及查询索引，再放建筑、树木与行走面。道路、树池和桥头做过局部整形。建筑开间、细部、许多树木及市区体量含推断和取舍。[桥梁](../westlake/architecture/README.md) 和 [植物](../westlake/flora/README.md) 分别记录参考与处理。画面中出现的环境船、灯柱和动物均为此场景设计。
- 书签是可交接给玩家的镜头。数字键换位置，I 应用意境，N 轮换近景。Z 可选独立的气候、时段、季节及能见度。F4 在十景间切换，每景约 9 秒。F9 从当前书签沿局部弧线走约 12 秒。F10 可跟随白鹭飞行。三者均可接管。地图上的经纬度和光学对照表仅用于理解场景。
- 乘坐小舟沿小瀛洲和苏堤之间的航道运行。船头方向随航线变化，可以自由环视、选择前后或停泊。O 可以前往船上。G 负责附近登岸，J 前往当前景的步道。自由飞行给摄影留足空间，可以穿透实体，步行模式有地面、坡度和碰撞约束。

## 从一只壶到三处景

鼠标先从逻辑窗口变换到真实帧缓冲。可选物与景物用同一深度和实际轮廓写入，红色覆盖度在屿、林指题石，在西湖指茶书，绿色指茶壶。近水和钟有自己的命中条件。只有一个题石候选时，沿用原岛每个采样点的题石布尔遮罩，先前景测试再取反得到覆盖率。茶壶的包围球由实际网格全部顶点求得，只要有可能进入当前视锥，便连同题石使用独立的红绿两通道。西湖始终使用双通道。各通道半覆盖为阈值，同值冲突不触发。无悬停及过渡高亮时可以把双通道解析推迟到首次按键取样，读取的仍是刚显示的那帧。镜像只参与颜色。按下与抬起要来自同一境的有效画面、同一身份，时长至多 0.28 秒、移动不超过 4 个逻辑像素。面板优先处理，右键、失焦、重设视口等使待决手势失效。

云气沿用上一版的时序。0.76 秒合拢，0.91 秒开始交接，目标帧通过后才揭开，总长标称 2.08 秒。进出时停放原景的相机、季节、风、动画、环境与导航状态。压力场另记发起处。旧岛仅在茶席附近或明确发起时请求西湖。工作线程生成网格、植被与纹理数据，主线程按帧提交 GPU 资源。未就绪时延长遮盖，准备失败则退回原境。独立的 --verify-assets 参数按编译时清单核对文件大小和 CRC32。外部核验脚本另查 SHA-256。

## 环境与成像

气候、日月与物候使用独立权重。天气和光线按 1 − exp(−Δt/τ) 追随当前目标，τ 分别为 0.86 与 1.04 秒。地表雪、湿度使用累积和消退的解析解。即使取消降水，地面也要经过一段时间才能融雪和干燥。屋顶深度场用于局部遮蔽。水陆与树梢共享风速和连续积分的漂移量。右键可叠加阵风，水面点击影响局部波纹和鱼群。空间声场由天气、时段、位置和事件共同控制，声音运行时合成。雨和雪各自保持独立的粒子编号。雨停后，檐滴会随表面干燥减弱。脚步按落地时刻的路面、屋檐、积雪和湿度合成，地表雪层能在转晴后继续压低踩水声。

日落和月夜方向分开，在蓝调时刻减弱直接照明再交接阴影。月面投到朝向观察者的球面上，反射使用同一片天。方位、月相、视直径和星野均为艺术设定。水由镜像场景、透射底色、深度与法线扰动组成。湿地反射还会使用当前屏幕的信息，遮挡物和屏幕外的对象可能缺失。雾按高度沿视线积分，辅以低云和山间云带。

艺术档请求四重采样，主阴影 3072，镜面宽高各取主画面的 2/3。均衡档关闭多重采样，主阴影 1536，镜面宽高各取 1/3，并精简若干屏幕效果。两档保留相同的主分辨率和地标。GPU 驱动、图形上下文与测量时的真实缓冲区为准。大场景有 LOD 和裁剪，长焦、最高空或快速切换时能观察到层级变化。雪、受潮、积水及雾为视觉近似。

## 复拍与复测

所有脚本从源码根目录运行。常规程序没有外部数据服务依赖，测试和图册脚本另需相应的 Python 环境。可执行文件路径可替换为独立运行包里的同名文件。Mac 应用的程序在 Contents/MacOS 内。

```sh
EXE=build-release/bin/CGFinalProject
"$EXE" --lake pinghu --intent
"$EXE" --lake jingci-strike --season 2 --weather 0 --hour 1
"$EXE" --hidden --no-vsync --width 1920 --height 1080 --clean --intent --survey build-tour
"$EXE" --hidden --no-vsync --width 1920 --height 1080 --clean --slate final/tools/westlake/board/slate.txt --survey build-board
python3 -B final/tools/westlake/board/build.py --frames build-board --out build-board-html
```

- 季节 0 至 3 为春夏秋冬，天气 0 至 3 为晴雨雾雪，时段 0 至 3 为午、霞、夜、晓。`--intent` 取景点意境，`--grey` 看灰模，`--eco` 选均衡档。相机名称见 [机位表](../westlake/geo/atlas/Viewpoint.csv)。
- 分镜表每行按空格分隔，依次为输出名、书签名、季节、天气、时段、灰模开关、模拟秒。书签填 @ 时紧接眼点 xyz、对准点 xyz、垂直视角度数。可再接 `track 0.5` 沿运镜移动至一半，或 `hour-to 2 1.162` 记录从指定时段向星夜过渡了 1.162 秒的状态。还可追加 `focus 0.42` 让焦面落在相机前方 42 厘米处，使用与 C 键相同的景深。每张照片的焦面单独设置，输出表末两列记录距离与光圈系数。参照组的图片由渲染器直接读回，无视频插帧或外部上色。独立复拍时鱼群最多预跑 30 秒，不能据此把不同静帧宣称为同一段游览。
- 游湖时 X 同时保存 PNG 和版本 8 的西湖机位数据。用 `--restore 文件.json` 读取第 1 至 8 版湖区记录，以冻结的视点重看，空格继续。原作照片的 JSON 是记录，不支持本轮西湖复拍入口。不同 GPU 的抗锯齿和舍入可能造成差别。
- 资源排错可运行 `"$EXE" --verify-assets asset-report.txt`。几何与状态测试在 CTest 内，绘制、拾取和真实窗口循环还需 GL 设备。负例、照片和复测输出使用新目录，避免与旧样本混写。独立的 CG_PORTAL_TEST 构建还可以在相同视点强制开关第二个颜色附件，逐像素检查命中，并用恒定时钟下的前后两帧检验雨雪切换的连续性。

```sh
python3 -B final/tools/westlake/course-regression/run.py --exe "$EXE" --logs build-course/logs --frames build-course/frames
python3 -B final/tools/westlake/west-regression/run.py --exe "$EXE" --logs build-visit/logs --frames build-visit/frames
python3 -B final/tools/westlake/lens-regression/run.py --exe "$EXE" --logs build-optics/logs --frames build-optics/frames
python3 -B final/tools/westlake/retake.py --exe "$EXE" --out build-retake
python3 -B final/tools/westlake/sample.py --exe "$EXE" --base "$ACCEPTED_EXE" --out build-meter --revision "$REV"
python3 -B final/tools/westlake/measurements.py build-meter
```

性能采样的 ACCEPTED_EXE 为题石版 Release 的绝对路径。计时用实际绘制的隐藏窗口，关闭同步，不回读整幅画面。录屏、单帧和性能各有独立记录。拍片参数 `--record 片名.raw` 输出从底行开始的 BGRA 画面、PCM 声轨和时隙记录，按 30 Hz 采样。输出帧率不能作为实时帧率的证据。

## macOS 窗口测试与双端打包

在单独的目录配置 `-DCG_MAC_INPUT_TEST=ON` 后，GroveInputTest 的普通测试覆盖开花、拖动、缩放、失焦、最小化、题石往返与留影。在相同命令前设置环境变量 `CG_CHECK_TEA=1` 并给出至少 26 秒，另一组测试会向本应用的 Cocoa 视图发送茶壶、翻书、选景、压力场、失焦与回程事件。窗口会显示并改变大小。此工具仅在测试构建启用，不能把其事件回放当作真人输入。

用同一提交号完成上述两个平台的 Release 构建后，在 Mac 上使用新的输出与中间目录。打包脚本检查资源成员与 SHA-256、Mac 应用签名、Mach-O 架构与系统库、Windows GUI 子系统与 DLL 导入。带 --check-draw 时需要可用的本机 OpenGL 环境。程序将从独立解压包启动，以相对路径读取分镜、写入中文目录，随后再次核对临时签名和整个应用目录的内容。Windows 实际绘制验证另行进行。

```sh
python3 -B final/tools/westlake/packages.py --mac build-release/bin --windows build-windows/bin \
  --revision "$REV" --out build-distribution --work build-packaging --check-draw
```

## Windows 首帧与大图输出

在 Wine 的 WGL 环境中，隐藏窗口改过尺寸后，首个交换前的后缓冲可能仍只有旧的绘制范围，即使 GLFW 已经报告新尺寸。Windows 版在创建窗口时就给足所需像素。隐藏窗口不申请桌面边框，避免较小桌面的边框约束。下面的额外测试检查两张实机画面的上沿、右侧和角落像素，可识别这种无 OpenGL 错误的裁切。传入解压目录中的程序，输出到新目录，需要实际 GL 上下文。

```powershell
python final/tools/westlake/viewport.py --exe WestLake/CGFinalProject.exe --out check-initial-draw
```

常规统一提交的打包命令不变。若仅更新了 Windows 端，可在 packages.py 的 --revision 填入原 Mac 源码标识，另附 --windows-revision 给出 Windows 补丁的完整提交标识。两者分别由可执行文件内容和打包记录核对。
