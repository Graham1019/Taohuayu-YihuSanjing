# 桃花源 · 一石通幽

秋天留在岛上，山谷里的桃花仍可以慢慢开。鼠标移到古树左下方的“桃花源”题石，等淡金色沿石缘亮起，轻点左键入林。在林口按 **B** 唤花，按 **W** 顺路走。再点同一座石头，就回到岛上离开时的机位。迷路时按 **1** 回到当前一境的入口，按 **5** 近看石刻。

《一屿四时》的 [PR #12](https://github.com/Graham1019/CG-Homework1/pull/12) 合并后，本轮从 **codex/final-peach-grove** 的 **aac5d988** 分出。三个场景共用一个进程。桃花屿有 8 株桃树，桃花林采用 24 株谷地布局，F3 的规模测试另有独立布局。两处艺术场景在本次运行中分别保存，退出程序后重新开始。

Windows 请将独立运行包解压到新目录，双击 **CGFinalProject.exe**，保留同目录的 assets 和 Licenses。需要支持 OpenGL 3.3 Core 的显卡驱动。Mac 预览使用 arm64 应用。请保留旧版原目录。

[双场景与验收](final/docs/portal.md) · [林口与步行](final/docs/portal-grove.md) · [云气过渡](final/docs/portal-mist.md) · [石音](final/docs/portal-audio.md)

## 一屿四时原作资料

[基线](final/docs/baseline.md) · [场景约定](final/docs/contract.md) · [古树](final/docs/arbor.md) · [亭与石阶](final/docs/pavilion.md) · [水](final/docs/lake.md) · [桃花](final/docs/botany.md) · [石刻](final/docs/stone.md) · [风](final/docs/wind.md) · [创作目录](final/catalog.json) · [依赖](final/vendor/README.md)

## 第一次游览

开场停在含苞的春天。按 B，约 9.34 秒后最后一朵开放。按 2 靠近桃林，长按右键向湖面划动，松手后等花瓣落水。按 G 在可走处落脚，按 J 直达阶前，按住 W 顺阶走入亭中，靠近中央按 F 坐观。用 Tab 等一季，按 1 回到全景。Mac 功能键可能需要配合 fn。

| 观察与漫游 | 效果 |
|---|---|
| 1、左拖、滚轮 | 岛上回全景环绕，林中回林口步行，拖动转向，滚轮推拉。Shift 加左拖在环绕或飞行中平移 |
| G、J、I、F | G 就地步行或安全登岸。J、I、F 限岛上，分别到阶前、亭内、坐观与起身。移动或滚轮也会起身 |
| W S、A D、Shift | 前后、横移、加速。在环绕时移动会接管为飞行 |
| V、E Q | 自由飞行、升降。飞行能穿过建筑，地形下限仍生效。需要沿路避障时用 G |
| F4、F9 | 岛上的 117 秒艺术导览、60 秒沿岸步行。F4 从春初重放，F9 保留季节。移动键、鼠标按下、滚轮或再按导览键可接管 |
| 空格、C、[ ] | 暂停环境后仍可构图。中心深度对焦开关，调近或调远焦面。全景本身有轻景深 |
| X、H | 保存无界面 PNG 与同名机位 JSON 到个人目录的 Pictures/一屿四时，显隐提示。可用 --album 指定可写目录 |
| M、−、= | 静音、降低或提高音量。普通窗口保存偏好。启动时可传 --silent，缺音频设备时画面照常运行 |
| F1、F2、K、Esc | 帮助、统计、在艺术与兼容档之间切换、退出。帮助页拦截场景手势 |

| 互动与作业检查 | 效果 |
|---|---|
| B、R、Home | B 唤花，重复按保持进度。R 恢复缺瓣并重播。非春景会归春后开花。Home 恢复春初、正常光照与材质，保留相机 |
| 长按右键滑动 | 左右与前后按相机水平方向转换。速度影响风强，停住与松开有不同衰减。右键优先，左拖需重新按下 |
| 左键轻点题石或近水 | 按下和松开命中同一目标，时长至多 0.28 秒，最大偏移不超过 4 个逻辑像素。点水限 12 米，题石不限距离。左拖、右键、滚轮、Shift 等会取消单击 |
| Tab、F5 至 F8、N | 岛上下一季、直接选春夏秋冬、进入夏日荷塘。约 3.24 秒渐变，途中可改选 |
| 0、2、7 | 岛上为近岸、桃林、岛背。林中为低机位、桃枝与俯瞰。1 可随时归位 |
| 3、8、半角逗号 | 同一朵花的正面、背面与侧面。建议先在春天按 B 等到盛开 |
| 4、9、半角句号 | 同一片桃叶的正面、背面与侧面 |
| 5、6、P、L、T | 整石、刻槽、去除或恢复颜料与纹理、日光或碑侧光或花叶逆光、花瓣透光对照。可用 6 后按一次 L 再按 P，或 3 后从日光按两次 L 再按 T |
| F3、1 | 独立林场依次为 24、64、128、256、512 株，再按返回原景。1 直接回到发起测试的一境，规模重建可能有停顿。测试场内题石不切场景 |

## 从源代码离线构建

Windows 使用 Visual Studio 2022 的桌面 C++、Windows SDK 和 CMake 3.20 以上。在源码根目录执行以下命令。

```powershell
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure
.\build-win\bin\Release\CGFinalProject.exe
```

如需生成运行包，用 PowerShell 7 执行 `./final/tools/windows.ps1`，附加校验工具需要 Python 3.9 以上标准库。Windows 运行包使用静态 CRT，脚本检查 AMD64、GUI 子系统、普通与延迟导入、许可证和 26 份运行资产。软件图形回归脚本仅供一次性 CI，另行解压同一个包并注入独立的 Mesa 测试环境。请勿将测试 DLL 放在正式程序目录。

macOS 使用 Command Line Tools 和 CMake。

```sh
cmake -S . -B build-final -DCMAKE_BUILD_TYPE=Release
cmake --build build-final --parallel
ctest --test-dir build-final --output-on-failure
build-final/bin/CGFinalProject
```

工程在构建目录中解压并校验本地依赖。运行资产以可执行文件所在目录为基准。重烘焙资产后执行 `python3 final/tools/assets.py --refresh` 并重建，`--stage` 检查实际目录，`--negative` 后接程序路径测试丢失和篡改。重新制作界面图集时先用 `python3 final/tools/atlas.py 字体文件`。运行和日常构建均无需此步骤。

## 本轮复验

详见 [交互边界、输入轨迹和测量条件](final/docs/portal.md)。下列命令在本机生成测试输入，并用正式程序回放两次往返。轨迹只含鼠标与按键。完整性能复测另用 portal_measure.py 和基线可执行文件。

```sh
python3 final/tools/portal_tracks.py build-tracks
build-final/bin/CGFinalProject --hidden --no-vsync --replay build-tracks/film.txt --show-pointer --seconds 65 --log build-tracks/film.csv
cmake -S . -B build-probe -DCG_PORTAL_TEST=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-probe --target CGFinalProject --parallel
build-probe/bin/PortalCheck --hidden --no-vsync --width 1280 --height 720 --stills build-probe/views
```

## 实机采样与复核

- 默认艺术岛有 8 株桃树，春景共 11,348 个花位。压力林场用 `--trees 1..2560`，规模上限是输入保护值。另有 `--view 0..27`、`--season 0..3`、`--full` 盛开、`--clean` 隐去界面。可见树统计指通过视锥的树冠，可能部分受遮挡。
- 计时以实际 framebuffer 为准。默认请求 1920×1080 和垂直同步，普通窗口在小桌面自动收小。艺术档使用 4× MSAA、3072 方形阴影和横纵各 2/3 的反射。兼容档 `--eco` 使用单采样、1536 阴影、横纵各 1/3 的反射，缩短近景细节范围并关闭屏幕遮蔽和辉光。实际样本数受驱动上限约束。
- `--no-vsync` 请求取消同步，`--stream` 为按帧重传对照，`--passes` 把独立的 GPU 查询分配给五段渲染。GPU 空值以 −1 记。帧间隔为相邻交换完成时刻之差。计时与录制分开。
- `--case` 后可接 static、bloom、wind、mixed、climate、water、circuit、ascent、visit。林场另有 wide、scale、walk。使用 `--log 文件.csv` 记录条件、帧和事件，`--seconds 秒数` 设置墙钟时长。126 秒 visit 覆盖交互和恢复。超过保护值的时间步会被限制。
- `--snapshots 目录` 输出 53 张检查帧和相机表。`--tour`、`--case proof`、`--case shore`、`--case journey` 分别启动艺术片、课程检查、沿岸步行、跟随落瓣。录制用 `--record 路径`，30 个墙钟时隙每秒，底行在先 BGRA、同名 .csv 与 .wav。1080p 每分钟约 15 GB。低帧时保留上一采样，不将输出帧率作为性能数据。
- `--smoke --seconds 23.2 --album 检查目录` 运行含缩放、回岛、按键仲裁和冬景强风暂停的检查。macOS 可单独配置 `-DCG_MAC_INPUT_TEST=ON` 后运行 `GroveInputTest --seconds 24 --log appkit.csv --album appkit-photos`。只驱动自身 AppKit 视图，期间短时捕获指针，覆盖失焦、缩放、最小化和双向往返。Windows 工作流另向子窗口投递 Win32 消息。由操作系统派送的测试事件和真人手动验收分别记录。

- 手工运行性能记录器前需保留当前源码提交或在无仓库的源码包内通过 `--sha` 明确对应的 40 位源码 SHA。每次运行独立程序和窗口，保留原始 CSV。汇总器采用线性插值分位数。

```sh
python3 final/tools/measure.py build-final/bin/CGFinalProject build-samples
python3 final/tools/analyse.py build-samples
```

## 历史成果

[HW1](README_HW1.md) · [HW2](README_HW2.md)。完整仓库中的旧课程材料仅供参考。复现 HW2 时按旧说明准备 Assimp 等依赖，使用另一个构建目录并加 `-DCG_BUILD_HW2=ON`。旧版构建、测试记录及 scripts 下的 HW2 打包脚本不用于此次交付。
