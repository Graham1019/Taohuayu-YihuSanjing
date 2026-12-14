# 桃花源 · 交互式桃林与自然落花

从完整 HW2 的 Windows 修复分支继续开发。[基线记录](final/docs/baseline.md) · [植物几何](final/docs/botany.md) · [石刻与剖面](final/docs/stone.md) · [风场与落瓣](final/docs/wind.md) · [离线依赖](final/vendor/README.md)

在完整提交包内解压后打开 **Release_Windows_x64/CGFinalProject.exe**。单独下载 Windows 运行包时直接打开其根目录下的同名程序。保持 assets 和 Licenses 同级。64 位 Windows 需要提供 OpenGL 3.3 Core 的显卡驱动。界面和刻字均有随包资产。启动默认 24 株含苞桃树，按 B 约 11.3 秒达到最后一朵花的开放时刻。按 F4 可看约 2 分 23 秒的实时路线回放。机器负载高时可用命令行参数 `--eco`。

## 操作

| 控制 | 作用 |
|---|---|
| B、R、空格 | 启动花期，重置后重播，暂停或继续。重复 B 保持当前进度，暂停时可移动镜头 |
| 右键按住滑动 | 左右对应相机水平左右，上下对应水平前后。滑得快则风强。按住不动或松开会衰减。捕获光标以便连续拖动，松开、换镜或失焦时归还 |
| W S、A D、E Q | 沿视线前后、水平左右、竖直升降 |
| 左键、Shift 加左键、滚轮 | 环顾、在相机平面平移、沿视线前后移动。两键同按时右键优先，之后须重新按左键 |
| 1、2、3、4 | 林口、单树、花正面、叶正面 |
| 5、6、7 | 整石、槽壁斜视、全部树冠 |
| 8、9、0、半角逗号、半角句号 | 花背、叶背、低机位、花侧、叶侧 |
| P、T、L | 切换朱砂和石纹、花瓣透射、光向。L 按日光、刻字侧光、花背光、叶背光循环 |
| F1、F2、H | 操作说明、帧时间与绘制统计、隐藏或显示所有提示。界面不接管鼠标 |
| F3 | 在 24、64、128、256、512 株之间切换，保持花期进度，清除活动落瓣并恢复缺瓣。大规模重建有短时停顿 |
| F4、Esc | 开始或退出实时导览，退出程序。导览采用模拟输入，仅响应 F4 和 Esc，系统关闭亦有效 |

观测顺序建议为 B → 2 → 右键慢拖和快拖 → 3 与 8 → 4 与 9 → 3 后按两次 L、再按 T 对照 → 6 后按 P → 7 和 F3。光向和材质开关在手动切镜时保留。若花瓣已飘尽，按 R 重新观测。切换尺寸或焦点后需重新按下移动键和鼠标。Mac 键盘可能需同时按 fn 才能发送功能键。

## 从源代码离线构建

Windows 使用 Visual Studio 2022 的桌面 C++、Windows SDK 和 CMake 3.20 以上。在源码根目录执行以下命令。

```powershell
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure
.\build-win\bin\Release\CGFinalProject.exe
```

如需生成运行包，用 PowerShell 7 执行 `./final/tools/windows.ps1`，附加校验工具需要 Python 3.9 以上标准库。Windows 运行包使用静态 CRT，脚本检查 AMD64、GUI 子系统、普通与延迟导入、许可证和 18 份运行资产。软件图形回归脚本仅供一次性 CI，另行解压同一个包并注入独立的 Mesa 测试环境。请勿将测试 DLL 放在正式程序目录。

macOS 使用 Command Line Tools 和 CMake。

```sh
cmake -S . -B build-final -DCMAKE_BUILD_TYPE=Release
cmake --build build-final --parallel
ctest --test-dir build-final --output-on-failure
build-final/bin/CGFinalProject
```

工程在构建目录中解压并校验本地依赖。运行资产以可执行文件所在目录为基准。重烘焙资产后执行 `python3 final/tools/assets.py --refresh` 并重建，`--stage` 检查实际目录，`--negative` 后接程序路径测试丢失和篡改。重新制作界面图集时先用 `python3 final/tools/atlas.py 字体文件`。运行和日常构建均无需此步骤。

## 可复核的窗口测试与性能数据

- `--trees 1..2560` 设启动树量，`--view 0..11` 选择镜头，`--full` 满开，`--clean` 隐藏提示。树量上限是本程序的保护值。60 和 30 FPS 目标分别取全帧 P95 不高于 16.67 和 33.33 毫秒。可见量为通过包围球视锥测试的树数，包括相互遮挡的树。
- `--width 1920 --height 1080` 表示目标像素数。系统可能根据显示器缩放或限制窗口，实际分辨率以逐帧记录为准。默认请求 4× MSAA、3072 方形阴影和垂直同步。`--eco` 取消 MSAA，请求 1536 阴影，缩短细节可见距离。`--no-vsync` 请求取消垂直同步。`--stream` 保留相同分组，每帧重新上传远景数据，用于和默认缓存路径比较。
- `--case` 可选 static、bloom、wind、walk、mixed、wide、scale、cycles。分别在满开固定机位、延迟 2 秒启动花期、强风、林中移动、移动开花和强风、全景、规模切换、持续强风下采样。`--log 文件.csv` 记录条件、逐帧数据和事件，`--seconds 秒数` 限制墙钟时长。计时不插入逐帧强制同步。GPU 结果 -1 表示未取到。
- `--snapshots 目录` 从实际帧缓冲输出 25 张固定检查图，`--capture 图.ppm --at 5` 在指定秒数读一帧。`--tour` 从程序启动时进入导览。`--record 路径` 以每秒 30 个墙钟时隙写出底行在先的原始 BGRA 和采样时刻。适合接命名管道及 FFmpeg，直接写普通文件会占用约 36 GB。帧率低时保留上一帧，禁止用这种录制估算无读回性能。
- `--smoke` 在正常窗口中执行短输入序列。独立的 macOS 事件测试用专用构建目录，增加 `-DCG_MAC_INPUT_TEST=ON`，入口改为 `GroveInputTest --seconds 13 --log appkit.csv`。此目标只驱动自己的 AppKit 视图。Windows 工作流另向子窗口投递 Win32 消息。二者均为合成事件，不能代替实际使用设备的人工确认。
- 手工运行性能记录器前需保留当前源码提交或在无仓库的源码包内通过 `--sha` 明确对应的 40 位源码 SHA。每次运行独立程序和窗口，保留原始 CSV。汇总器采用线性插值分位数。

```sh
python3 final/tools/measure.py build-final/bin/CGFinalProject build-samples
python3 final/tools/analyse.py build-samples
```

## 历史成果

[HW1](README_HW1.md) · [HW2](README_HW2.md)。完整仓库中的旧课程材料仅供参考。复现 HW2 时按旧说明准备 Assimp 等依赖，使用另一个构建目录并加 `-DCG_BUILD_HW2=ON`。旧版构建、测试记录及 scripts 下的 HW2 打包脚本不用于此次交付。
