# 阶段 1A 报告素材

## 目的与环境

建立可审阅的最小现代 OpenGL 工程，不加入场景几何。
环境：macOS 26.5.1、arm64、Apple clang 21.0.0、CMake 4.4.3、GLFW 3.5.1、GLM 1.0.3。

## 技术方案

- CMake 描述源码、语言标准与依赖目标，降低 IDE 和平台专有配置的影响。
- GLFW 创建窗口与 OpenGL 上下文，提供事件处理、framebuffer 查询和交换缓冲区功能。
- GLAD 根据当前上下文加载 OpenGL 函数地址；使用 vendored GLAD v0.1.36，只生成 OpenGL 3.3 Core 接口。
- 请求 OpenGL 3.3 Core；macOS 设置 forward-compatible。创建窗口后，先将上下文设为当前，再初始化 GLAD。
- 检查 GLFW 初始化、窗口创建与 GLAD 加载结果；错误时报告并清理。正常结束时销毁窗口并终止 GLFW。
- 开启深度测试，每帧清除颜色与深度缓冲区。当前没有几何体，纯色背景是本阶段预期。

## Retina 原理

逻辑窗口坐标与 framebuffer 像素坐标属于不同空间，不能假定二者相等。
启动时查询实际 framebuffer 尺寸并设置 viewport；注册尺寸回调以更新尺寸状态和 viewport。
本机实测每个方向的像素倍率为 2：2560/1280 = 1440/720 = 2。
未来透视投影的宽高比应为 framebufferWidth / framebufferHeight；尺寸为零时不绘制。

## 测试方法与实际结果

2026-09-29：Debug configure/build 首次通过，编译器未输出警告；file 确认为 Mach-O arm64。
程序实际启动并成功查询 OpenGL：Vendor=Apple，Renderer=Apple M5 Pro，Version=4.1 Metal - 90.5，GLSL=4.10。
窗口逻辑尺寸 1280×720，framebuffer 尺寸 2560×1440。请求版本与实际返回版本分别记录，不预设驱动返回值。
GUI 自动化工具无法按名称或可执行文件路径定位此未打包应用。用户已人工确认窗口实际出现且 ESC 正常关闭。调整窗口大小的回调交互尚未人工验证。

## 问题与处理

本轮没有构建失败。Homebrew 依赖由用户提前安装，本轮仅验证；GLAD 使用本地固定版本生成器附带的规格文件，构建不依赖 Python 或网络。
未验证 Release 或 Windows，不作成功声明。


# 阶段 1B：Shader、Camera 与 Ground

## Shader Pipeline

CPU 将顶点数据上传到 GPU。Vertex Shader 将模型空间顶点变换到裁剪空间；三角形经过图元装配、裁剪和光栅化后，Fragment Shader 输出固定灰绿色。当前不使用纹理或光照。GLSL 固定为 330 core，与请求的 OpenGL 3.3 Core 接口一致。
Shader 类读取两个文本文件，分别编译，检查编译日志，再链接并检查链接日志。任一步失败抛出异常，由主程序报告并以非零状态退出；成功或失败都清理中间 shader 对象。程序对象在上下文仍有效时析构。禁止复制持有 GL 资源的对象，避免重复释放。

## MVP 与透视投影

核心公式：p_clip = P × V × M × p_model。
M 为单位矩阵，因为地面顶点已位于 y=0。V 使用 lookAt，由相机位置、前向量与上向量确定，将世界空间转换到观察空间。P 使用 perspective，将观察空间坐标转换到裁剪空间；随后由 GPU 进行透视除法和 viewport 映射。
默认垂直视场角为 45°，近裁剪面 0.1，远裁剪面 100。透视投影使远处尺寸缩小。宽高比每帧取实际 framebuffer 宽除以高，而不是固定窗口初始尺寸。

## Camera coordinate system 与输入

初始位置 (0,3,7)，Yaw=-90°，Pitch=-25°，朝地面观察。
前向量由 yaw 和 pitch 的三角函数得到；Right=normalize(Front×WorldUp)，Up=normalize(Right×Front)。Pitch 限制为 [-89°,89°]，避免前向量与世界上向量平行导致叉乘退化。滚轮控制 FOV，限制为 [1°,90°]。
移动距离 = movementSpeed × deltaTime；速度为 4 单位/秒，时间来自 glfwGetTime 相邻帧之差。保留真实帧间隔与时间戳更新，仅将传给相机交互的 deltaTime 限制为至多 0.1 秒，避免调试暂停或系统卡顿后突然远移；这不是固定时间步长。W/S 沿 Front，A/D 沿 Right，因此这是可升降的自由相机，不是约束于地面的步行相机。
只有右键按住时鼠标位移才更新 yaw/pitch；右键按下重置历史鼠标位置，释放或窗口失焦结束拖动。未禁用鼠标光标，为后续左键交互保留自由鼠标。屏幕 y 向下，pitch 增量需反转鼠标 y 差值。

## Ground geometry

地面大小 20×20，x、z 范围均为 [-10,10]，y=0。
4 个顶点、6 个索引，组成两个朝 +Y 的逆时针三角形。每个顶点包括 position、normal、texCoord；法线为 (0,1,0)，UV 两轴范围 [0,10]。normal 与 UV 已保存在顶点布局中，但本阶段纯色 shader 不使用它们，编译器可能将其优化掉。
VAO/VBO/EBO 只初始化一次，每帧以 glDrawElements 提交 6 个索引，结束时删除资源。

## Retina、资源路径与生命周期

resize 回调更新 framebuffer 尺寸和 viewport。每帧从当前尺寸计算投影宽高比；零尺寸时等待事件，恢复时重置计时以避免累积暂停时间。
CMake 使用独立 copy_assets 自定义目标，每次构建都将 assets 复制到可执行文件旁；CGHomework1 依赖该目标。资源刷新不依赖重新链接，不使用 LINK_DEPENDS 或 POST_BUILD。
通过带相对或绝对路径的 argv[0] 和 filesystem::canonical 定位可执行文件，拼接 assets/shaders；不使用源码目录作为运行时路径。不支持仅通过 PATH 裸名称启动，此阶段请使用 README 中的显式路径命令。
Shader/Ground 的作用域早于 GLFW 窗口销毁结束，因此资源释放发生在有效上下文中。

## 实际测试记录

- 开始前工作区干净，阶段 1A 提交 a05f305。
- 新模块添加后编译通过；接入主循环后再次编译通过，无编译警告。
- 两个输出目录 shader 文件已逐一与源文件比较一致。
- 实际启动打印 Ground shader loaded. Ground ready.；GLSL 编译链接通过。
- OpenGL：Apple / Apple M5 Pro / 4.1 Metal - 90.5 / GLSL 4.10。
- 初始逻辑窗口 1280×720，framebuffer 2560×1440。
- 用户人工确认 Ground 外观与透视、W/A/S/D、右键门控及重按无跳变、滚轮、resize 比例、ESC 全部通过；进程正常退出，退出码 0。首轮未捕获 resize 日志，已完成第二轮补测。
- 临时程序副本的缺文件、GLSL 语法错误、顶点/片段接口类型不匹配测试均得到对应错误日志，退出码均为 1；未修改正式 shader。
- 从 /private/tmp 以正式程序绝对路径启动，仍输出 Ground shader loaded. Ground ready.，证实资源不依赖项目当前工作目录。
- 系统输出过键盘输入法诊断信息（TSM/IMK）；用户确认交互正常，程序正常退出，未观察到对应功能故障。

- resize 补测真实日志节选：初始 framebuffer 2560×1440，拖动中 2076×934、392×392、290×690，最终 2188×1016。回调实际触发；用户确认各比例下地面无异常拉伸，ESC 正常关闭，进程退出码 0。
- 保留 framebuffer resize 日志以便课程审阅；连续拖动时输出较多。

## 阶段 1B 提交前小清理验证

将资源复制改为独立 copy_assets 目标，交互 deltaTime 上限设为 0.1 秒。Debug 配置与编译通过。
仅删除 build/debug/bin/assets 后重建，copy_assets 再次运行，运行资源全部恢复且哈希与源资源一致；源资源哈希与可执行文件修改时间均未改变，确认恢复不依赖重新链接。
此复制方案使用通用 CMake target dependency，不依赖生成器的链接后事件；本机实际验证仍为 Unix Makefiles，未运行 Xcode 或 Visual Studio 构建。
程序已实际启动，并输出 Ground shader loaded. Ground ready.；用户确认本轮地面显示、W/A/S/D、右键拖动、滚轮 FOV 和 ESC 全部正常；进程正常清理，退出码 0。


# Stage 1C：程序化 SphereMesh

## 参数化、UV 与索引

半径 r=50，经度分段 L=64，纬度分段 B=32。参数 u=x/L，v=y/B；theta=2πu，phi=πv。
位置公式：x=r sin(phi) cos(theta)，y=r cos(phi)，z=r sin(phi) sin(theta)。v=0 为 +Y 北极，v=1 为 -Y 南极；u=0 位于 +X，经度朝 +Z 增长。
U/V 均为 [0,1]。每一行保留 u=0 与 u=1 的两个独立顶点，它们位置完全相同但 UV 不同，为未来等距柱状纹理预留接缝。最后一列使用 theta=0 的位置确保几何闭合；两极使用精确坐标 (0,±r,0)。
顶点总数为 (L+1)(B+1)=2145。每个经纬格子使用两个朝内三角形，共 6LB=12288 个索引、4096 个提交三角形。每个极点行保留 64 个退化三角形，两极共 128 个，非退化三角形为 3968。退化三角形无面积，不生成片段；相邻非退化扇形覆盖极区。
启动时实际遍历全部索引验证不越界；对非退化三角形，检查叉积法线与径向量的点积小于零，确认朝内。索引数量直接作为 glDrawElements 计数。位置与 UV 使用 sizeof/offsetof 描述布局。
CPU 几何生成、检查和 VAO/VBO/EBO 上传只在构造阶段执行；每帧只提交绘制，析构在上下文有效时释放 GPU 资源，禁止复制。

## 内表面、视图与深度

选择方法 A：生成朝内绕序，从球心观察是逆时针。天空绘制显式启用背面剔除（GL_BACK、GL_CCW），不依赖默认关闭剔除才看见球内。
V_sky = mat4(mat3(V_camera))。提取左上 3×3 旋转部分再扩成 4×4，删除相机平移；球心等效跟随相机，旋转仍改变观察方向，WASD 不产生天空平移视差。地面仍使用完整 V_camera。
继续使用相机 FOV 和实际 framebuffer aspect ratio，近/远面保持 0.1/100；半径 50 在远面以内。
绘制顺序：清除颜色和深度，绘制天空，再绘制地面。天空保留深度测试但关闭深度写入；因此地面不会被天空的深度挡住。
天空绘制前保存 depth write mask、cull enable、cull mode、front-face winding；绘制后逐项恢复。未更改 depth func、blending 或 polygon mode。没有使用 wireframe。
测试 Shader 使用 GLSL 330 core，根据 V 在顶部深蓝与底部浅蓝间线性渐变，不加载图片、不采样纹理。

## 实际构建与问题修复

基线 HEAD=e03a067，修改前工作区干净。新模块加入和主循环接入分别 Debug 编译通过。
首次运行被朝向自检中止：极点重合顶点的叉积有微小浮点残差，使用叉积精确等于零检测退化不可靠。临时 CPU 诊断确认出错三角形的两个位置相等。修复为先检测顶点重合，再对非退化三角形检查朝向；重新编译通过。
修复后实际运行输出：radius=50, longitude=64, latitude=32, vertices=2145, indices=12288, triangles=4096, pole degenerates=128。索引和朝向检查均通过；两个天空 shader 加载成功。
copy_assets 目标保持不变。构建后逐一比较运行目录的 sky.vert/sky.frag 与源文件，内容一致。
OpenGL 仍为 Apple / Apple M5 Pro / 4.1 Metal - 90.5，GLSL 4.10；初始窗口 1280×720、framebuffer 2560×1440。
用户已人工确认天空可见、南北极完整、无明显接缝或缺失三角形，Ground 可见，W/A/S/D、右键、滚轮、resize、ESC 正常；平移时地面移动而天空无平移视差。真实 resize 日志从初始 2560×1440 变化到最终 1130×448，进程正常清理，退出码 0。未使用 wireframe；无图片纹理，因此本阶段的接缝检查仅针对几何与渐变颜色连续性。
