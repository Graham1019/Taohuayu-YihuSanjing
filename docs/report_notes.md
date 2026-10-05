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


# Stage 1D：等距柱状天空纹理（2026-10-05）

## 映射与朝向

等距柱状图将经度与纬度展开成矩形：u=theta/(2π)，v=phi/π。U 环绕球体一周，V 从北极到南极，2:1 图像与 360°×180° 角范围对应。
复用 Stage 1C SphereMesh 拓扑和重复接缝顶点；未改动球体。sky vertex shader 继续插值 UV，fragment shader 按 UV 直接采样，无光照、无额外颜色处理。
实际查看原始 JPG：图像顶部是天空，地平线约在中间。stb_image 不翻转，图片第一行上传为 v=0，与本项目北极 V=0 一致；shader 不反转 V。U 直接使用，无水平镜像修正；球内看向 +X 时 U 增大对应屏幕向右，与图像从左到右一致。用户实际确认天空未倒置、地平线和水平朝向正常，因此保留无垂直翻转、无水平 UV 镜像。

## 图像来源与加载

素材为 Poly Haven 的 Kloppenheim 05 (Pure Sky) 官方 8K tone-mapped JPG，8192×4096，RGB 三通道；作者 Greg Zaal（原始拍摄）、Jarod Guest（天空编辑），CC0。来源、下载地址、授权、访问日期和校验信息见 assets/ATTRIBUTION.md。本次直接使用官方 LDR JPG，不在程序中加入 HDR 映射。
stb_image v2.30 固定到提交 2c980bb59875b0d32144a71867fbdebb2f77cd20。原 GitHub raw 下载超时，改用同一提交的完整镜像文件。头文件及许可证 vendored；唯一实现翻译单元为 stb_image_impl.cpp，构建不需要全局 stb 安装。
Texture2D 加载原始通道，1/2/3/4 通道分别用 GL_RED/GL_RG/GL_RGB/GL_RGBA，内部格式为 R8/RG8/RGB8/RGBA8；灰度通道设置纹理 swizzle，双通道保留灰度及 alpha。天空实际使用 GL_RGB/GL_RGB8。检查图像尺寸不超过 GL_MAX_TEXTURE_SIZE。
CPU 图像内存使用 stbi_image_free 在上传后释放；Texture2D 析构删除 GL 纹理，禁止复制，生命周期早于上下文销毁结束。

## 采样与 OpenGL 状态

水平 S 使用 GL_REPEAT，将接缝两边连续采样；垂直 T 使用 GL_CLAMP_TO_EDGE，避免南北极互相重复。放大过滤为 GL_LINEAR，缩小为 GL_LINEAR_MIPMAP_LINEAR，上传后生成 mipmaps。
上传时保存 GL_UNPACK_ALIGNMENT，临时设为 1，随后恢复，避免 RGB 行字节数不能被 4 整除时产生错位；同时恢复上传前当前纹理单元的 2D 绑定。
天空明确使用纹理单元 0，sampler skyTexture 显式设置为 0。绘制前保存活动单元以及单元 0 的 2D 绑定，绘制后恢复。天空视图去平移、朝内绕序、深度写入与剔除状态恢复仍沿用 Stage 1C；Ground 正常绘制。

## 资源路径与失败行为

从带路径的 argv[0] 经 filesystem::canonical 定位可执行文件，加载其旁 assets/textures/sky/sky_panorama.jpg。运行代码没有远程 URL 或源码目录绝对路径。
copy_assets 自定义目标保持每次构建复制，无生成器专有事件。源图与运行副本 SHA-256 均为 a09c8bb8f362ec5bb584b49c2b6332f9b3cffc1edf26801e7eb0c96178256b7b，逐字节比较一致；MD5 与官方元数据 eb5ccb8e34091820dbe96679bcbc6e4f 一致。
加载失败抛出带文件路径和解码错误的异常，主程序捕获、清理并以 1 退出，不使用替代天空。

## 实际测试

基线 HEAD=77c890f，工作区开始时干净。Texture2D/stb_image 添加后 Debug 编译通过；接入 sampler 与纹理状态后再次编译通过，无编译警告。
缺图测试仅将运行目录 sky_panorama.jpg 临时改名，源资源未变。实际输出 Texture loading failed（包含运行 JPG 完整路径）及 can't fopen，退出码 1；finally 恢复运行图片，未遗留改名。
恢复后实际启动，诊断输出 width=8192, height=4096, channels=3, format=GL_RGB；球体计数仍为 2145 顶点/12288 索引/4096 三角形。
用户人工确认真实纹理、上下和水平朝向、接缝、南北极、Ground、W/A/S/D、右键、滚轮、resize、ESC 全部通过；天空平移无视差、旋转方向自然。首轮正常退出码 0，resize 日志由 2560×1440 变化到 1074×1344。
从 /private/tmp 以正式可执行文件绝对路径再次实际启动，仍从可执行文件旁运行 assets 加载天空 JPG，并打印同样的 8192×4096 / 3 channels / GL_RGB 诊断。用户确认异目录天空显示正常并使用 ESC 关闭；第二轮退出码亦为 0。
本阶段不验证 HDR 动态范围、曝光或最终草地视觉；官方 tone-mapped JPG 为 LDR。当前 8K 图片约 15.9 MB，未做降采样。Windows/Release 未验证。


## Stage 1D 审查修复：GPU 上传错误检测

仅修复纹理构造过程，不进入 Stage 2；8K 资源未降采样。glGenTextures 的非零名称不能保证显存分配成功。
初始化前检查并明确报告已有 GL 错误；创建纹理、上传、参数配置、mipmap 生成和状态恢复后分别读取 GL 错误。失败异常包含图片路径、操作名及十六进制错误码，对常见错误含名称；全部检查通过才输出 Texture loaded。
纹理 ID 先由局部 pendingTexture 持有，try/catch 在异常时恢复原 alignment 与绑定并删除该 ID，成功日志完成后才交给成员持有。因此新增异常路径及日志异常都不会依赖未完成对象的析构函数清理。
明确当前上传前置条件：pixel-unpack buffer 未绑定，unpack row length/skip 使用默认值；本项目满足此条件。Windows 非 ASCII 路径支持仍未扩展。
Debug 编译通过。临时测试程序在真实隐藏 GL 上下文中分别向 glTexImage2D 和 glGenerateMipmap 提供非法参数，两次驱动返回 GL_INVALID_ENUM (0x500)，均被转换为带路径与操作名的异常。
测试预设非默认 alignment=8、活动纹理单元=3 以及已有纹理绑定；失败后逐一检查恢复，glIsTexture 确认新纹理删除，glGetError 确认无残留错误；正常上传及析构同样通过，测试进程退出码 0。
未实际耗尽显存，未实测 GL_OUT_OF_MEMORY；其检测使用相同错误检查路径。测试代码只存于 /private/tmp，未添加项目测试框架或改变正式 GLAD 指针。
修复后正式窗口实际启动，所有 GL 检查通过并打印 Texture loaded。用户确认天空和 Ground 正常、ESC 正常关闭；正式程序退出码 0。


# Stage 2A：三种草地纹理（2026-10-05）

## 目的、UV 与采样

地面原有 position、normal 和 UV，无需修改 Ground 几何。vertex shader 将 texCoord 传给 fragment shader；fragment shader 使用 groundTexture 和插值 UV 输出原图颜色，不加 tint 或光照。
公式：C_ground = texture(T_ground, uv)，uv_ground ∈ [0,10]²。
S/T 都设为 GL_REPEAT，每轴重复 10 次。20×20 地面对应每块约 2×2 世界单位，避免一张图片铺满地面而严重拉伸。边缘采样也使用重复环绕，不使用 clamp。
缩小采用 GL_LINEAR_MIPMAP_LINEAR，放大为 GL_LINEAR，初始化时生成 mipmaps。远处或斜视时使用较小层级，降低纹理采样的高频走样；本轮不加入各向异性过滤或比较模式。

## 来源与一次性加载

三张官方 1K diffuse JPG：Leafy Grass（Charlotte Baglioni）、Sparse Grass（Amal Kumar）、Withered Grass（Charlotte Baglioni），均为 Poly Haven CC0。下载及本地尺寸为 1024×1024，RGB 三通道；图片未修改，仅重命名为 grass_01/02/03.jpg。
官方大小、MD5 已核对；作者、授权、直接下载地址、原始版本尺寸及校验信息逐张写入 assets/ATTRIBUTION.md。未下载其余 PBR 通道或增加库。
复用 Stage 1D Texture2D 的解码、上传错误检测、mipmap 和析构。三张纹理在渲染循环前构造为固定数组；任一缺图会抛出异常，已构造资源随异常展开释放，不允许只加载两张继续运行。

## 状态与临时键盘验证

selectedGrassTexture 存储于 WindowState，默认值 0；previousGrassKeyPressed 数组保存各数字键的上一帧状态。
1/2/3 的松开到按下边沿将选中索引更新为 0/1/2，只有真正改变选中项才打印一次。初始化打印默认选中 1；长按不重复切换，相同已选项不重复报告。
切换只改变绑定的数组索引，不重新读文件、上传或删除纹理。此接口为 Stage 2A 临时验证；后续 Stage 2B 再加入作业要求的草地双击交互，本阶段没有左键、拾取或射线逻辑。
地面 sampler 显式设置为单元 0。天空绘制恢复状态后，保存活动单元和单元 0 原绑定，绑定当前草地、绘制 Ground，再恢复纹理绑定和活动单元。相机、天空几何、天空图片与 UV 约定未改变。

## 实际构建、资源和失败测试

开始时工作区干净，HEAD=1564768。地面采样与一次性加载接入后 Debug configure/build 通过；数字键边沿接入后再次编译通过，无编译警告。
copy_assets 不作修改，运行三张 JPG 位于 executable 旁 assets/textures/grass；逐一与源文件比较，字节及 SHA-256 均一致。
缺图测试仅将运行草地 grass_03.jpg 临时改名；程序成功加载天空和前两张草地后报告 Texture loading failed（含 grass_03.jpg 的运行路径）及 can't fopen，退出码 1，未进入渲染循环。finally 恢复运行文件，源资源未修改。
恢复后实际启动，三张草地逐张输出 1024×1024、channels=3、format=GL_RGB；shader 编译链接和纹理 GPU 错误检查均通过。默认 Grass texture selected: 1。
静态 diff 确认 Texture2D 的 Stage 1D 错误检测、SphereMesh、sky shader 和 sky_panorama.jpg 均未修改。
用户人工确认三种草地均可见且可区分、纹理重复铺贴、地面边缘无明显破损；天空、W/A/S/D、右键、滚轮、resize、ESC 全部正常。用户确认按 2 长按约两秒后切换 3、1 无重复刷屏。
终端首组切换为 2→3→1，其后用户继续测试多次切换，共 20 条状态改变日志，相邻日志均非同一选择；切换期间没有新增 Texture loaded 日志。初始化四张图只各加载一次。resize 最后记录 2370×1454，程序正常清理、退出码 0。未加入非 mipmap 对比模式，不宣称定量闪烁改善或性能提升。


## Stage 2B：左键双击与有限地面拾取

### 功能和事件
正式操作为左键双击草地循环切换已有纹理。GLFW_MOUSE_BUTTON_LEFT 的 PRESS 事件计为点击，RELEASE 不参与。两个按下间隔不超过 0.30 秒且逻辑坐标距离不超过 8 像素才配对；匹配后清除首击状态，避免三连击重叠。过慢或过远的点击成为新首击。失去焦点清除未完成点击和待处理请求。右键保持独立相机拖动。
回调只记录待拾取光标位置，主循环一次性消耗请求；无鼠标轮询、深度读回或屏幕矩形近似。

### 坐标与数学
逻辑屏幕 → NDC → 逆投影/观察变换 → 世界射线 → 平面交点 → 有限边界。
当前逻辑窗口宽高为 W、H，光标 x、y 从左上角计：

- x_ndc = 2x/W − 1
- y_ndc = 1 − 2y/H

Retina 光标和点击距离使用逻辑窗口坐标；viewport 和 perspective 的宽高比使用实际 framebuffer。拾取时重新查询窗口尺寸，复用本帧地面绘制的 P、V、FOV 和裁剪面，不使用 skyView。零尺寸时忽略请求。

近远裁剪点分别为 (x_ndc,y_ndc,−1,1) 和 (x_ndc,y_ndc,+1,1)。乘 inverse(PV) 后分别除以 w，得到 nearWorld 和 farWorld；检查 w 接近零及非有限数。射线原点 o 为相机世界位置，方向 d = normalize(farWorld−nearWorld)。

- p(t) = o + td
- Ground：y = 0
- t = −o_y/d_y

|d_y| 小于 10⁻⁶ 时拒绝近似平行射线；t 必须严格大于零，拒绝相机后方及自身交点。有限地面接受 |x_hit|≤10、|z_hit|≤10。尺寸由 Ground::HALF_SIZE 同时用于顶点与拾取，避免边界不一致。
命中后 selected = (selected+1) mod 3，复用三张初始化纹理，不再加载图片。命中打印坐标与选中项，未命中只打印一条诊断。

### 问题与解决
逻辑坐标与 Retina 像素不可混用；NDC 使用当前逻辑窗口尺寸。天空观察矩阵移除了平移，不适合拾取；直接复用普通 Ground 的完整 view/projection，避免重复投影公式。CPU Picking 模块不拥有 OpenGL 资源。

### 测试记录
两次小步 Debug 编译成功，无编译警告。临时 CPU 数学检查通过：Retina 中心、平行/后方拒绝、地面边界内外、零窗口、奇异矩阵、改变相机位置/FOV及窗口比例；测试文件位于临时目录，不加入工程。
真实窗口运行初始逻辑尺寸 1280×720、framebuffer 2560×1440。用户人工确认全部测试通过：单击、慢双击、相距超过阈值不切换；中心及左右/远近边缘内双击命中；天空和地面外不切换；连续循环 1→2→3→1；三连击不重叠；改变相机位置/朝向/FOV后拾取正确；天空、WASD、右键、滚轮、数字键与 ESC 正常。
终端实际记录 framebuffer 缩小到 848×600 后仍命中，如 (−2.62261,0,8.48495)。resize 后逻辑窗口尺寸未打印，不能提供实测数值；处理每次请求时仍实际调用 glfwGetWindowSize。日志记录连续纹理 2、3、1；用户确认天空/范围外未切换，但终端已获取输出中未见 miss 行，不能将该项声称为独立日志验证。正常关闭与 GLFW 释放已打印，退出码 0。


## Stage 3A：Assimp 静态树模型导入

### 目的、来源和方案
使用 Assimp 将真实生成的无叶树 GLB 转换为统一顶点和三角形索引，避免手写各文件格式解析。素材为 Summer Engine 的 Stylized Gnarled Dead Tree，Texas Ritter，页面明确 text-to-3D 和 CC0；原始文件保留，未用程序化圆柱代替。具体文件、下载地址和校验值见 attribution。

处理标志：Triangulate（三角化）、GenSmoothNormals（缺少时生成平滑法线）、JoinIdenticalVertices（合并相同顶点）、ImproveCacheLocality（索引缓存优化）、SortByPType（分离图元类型）、PreTransformVertices（烘焙节点变换）。不启用动画、MakeLeftHanded 或 FlipUVs。源 GLB 的 NORMAL 属性实际存在；不据处理后结果推测原文件属性。
只接受三角形网格；逐面检查三索引、索引范围、有限顶点和有效法线；无 UV 时用零。不读取 tangent。空或退化 AABB 拒绝。VAO/VBO/EBO 初始化一次，drawElements 每帧复用；Mesh 禁止复制，Model 用独占所有权保存 Mesh，异常展开也能释放已完成资源，销毁发生在 context 仍有效时。

### AABB 与变换
p_min / p_max 为全部导入顶点的分量最小／最大，size=p_max−p_min。h=max_y−min_y，s=H_target/h，目标高度 H_target=6。
模型矩阵 M=T*S：translation_x=−s(min_x+max_x)/2，translation_y=−s min_y，translation_z=−s(min_z+max_z)/2。统一缩放、水平居中、底部 y=0；场景矩阵独立于导入几何，不改变后续模型局部坐标。
实测导入 1 个 mesh、2 个 Assimp materials、28,835 顶点、120,000 索引、40,000 三角形。min=(−0.455033,−3.62802×10⁻⁹,−0.277227)，max=(0.4618,1.05237,0.260295)，尺寸=(0.916833,1.05237,0.537522)。scale=5.70142，translation=(−0.0192908,2.06848×10⁻⁸,0.0482683)。打印精度下的近似值。

### Shader 和材质
p_clip=P V M p_model；法线矩阵 N=transpose(inverse(mat3(M)))。法线在世界空间归一化，与固定方向光做 Lambert：I_d=max(dot(n,l),0)。树皮 RGB=(0.34,0.25,0.18)，颜色为树皮色乘 (0.30+0.70 I_d)，只有 ambient+diffuse，没有 PBR／阴影／高光。
Assimp 两个材质均存在 diffuse/baseColor 值；材质 0 的 diffuse/baseColor 纹理引用均为 *0，同一张内嵌 PNG。没有发现外部纹理引用。当前统一颜色忽略这些材质纹理，不声称支持嵌入贴图。
天空、Ground 后绘制树；保持深度测试。树不改变 culling 状态（应用原本关闭模型背面剔除；GLB 材质也标双面），不隐藏额外状态修改。

### 路径、失败与测试
同一 executable-relative assets/models/tree 路径，copy_assets 每次构建复制模型。缺少文件或 Assimp 导入失败时抛出带路径的明确错误，不生成替代网格。两次小步 Debug 编译通过、无警告，实际运行得到上述统计。
用户在真实窗口确认树干、多枝、无叶、接触草地、尺度、几何完整性、法线与光照、深度遮挡均正常；天空、草地双击、1/2/3、WASD、右键、滚轮、resize、ESC 无异常。正常运行终端记录纹理循环并退出码 0；第二次异目录运行中也确认 resize，framebuffer 从 2560×1440 改为最后 2610×1184，之后日志仍记录草地命中。
缺失模型测试仅重命名运行副本，程序输出 Tree model loading failed、完整模型路径和 Tree model not found，退出码 1；随后自动恢复。异常展开中场景资源先析构、再销毁 context；未使用 GPU 泄漏分析器，不宣称进行了独立泄漏测量。
从 /private/tmp 使用可执行文件绝对路径再次启动，日志加载同一运行模型，用户确认显示正常并 ESC 关闭，退出码 0。源/运行 GLB 的 SHA-256 一致。仅 macOS Debug；Windows/Release 和运行库打包未验证，当前动态链接 Homebrew Assimp。
