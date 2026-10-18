# Stage 5A — macOS Release 验证记录

日期：2026-10-18（Asia/Shanghai）。基线 main / 61f146d，开始工作区 clean。
本文件是工程验收记录，不是最终学术报告。官方作业原文及提交格式尚未在仓库发现；要求映射基于本对话已知要求，不代表精确评分标准。Windows 可执行文件、报告格式和提交结构需后续与用户核实。

## 环境与实际构建

macOS 26.5.1 / arm64；Apple clang 21.0.0；CMake 4.4.3；Homebrew GLFW 3.5.1、GLM 1.0.3、Assimp 6.0.5。本次没有安装或升级依赖。
执行 `cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release` 和 `cmake --build build/release --parallel`。全新独立 Release 构建成功，添加可选统计后再次构建成功，无新增警告。实际 flags 为 -O3 -DNDEBUG -std=c++17 -arch arm64 -Wall -Wextra -Wpedantic；file/lipo 确认为 Mach-O arm64。
`otool -L` 显示直接依赖 Homebrew glfw、glm、assimp 动态库；Assimp 还依赖系统 zlib 等。当前 Release 仅在本机依赖环境验证，不是独立发行包。Stage 5B 未开始。

## 初始化与资源（PASS：日志/文件检查）

Release 运行返回 Apple / Apple M5 Pro / OpenGL 4.1 Metal - 90.5 / GLSL 4.10；初始逻辑窗口 1280×720，framebuffer 2560×1440。树 1 mesh、2 materials、28835 vertices、120000 indices、40000 triangles；bounds min=(-0.455033,-3.62802e-09,-0.277227)，max=(0.4618,1.05237,0.260295)。目标高度 6，scale=5.70142，translation=(-0.0192908,2.06848e-08,0.0482683)。锚点实际验证 count=15、signature=fb6b52c057cb5717；15 芽和 7.37399 秒日程初始化成功。
新建 Release 目录中 assets 的 18 个文件全部与源文件 SHA-256 相同，无多余文件，含全部 10 个 GLSL、天空、三草地、GLB、最终锚点及两份素材/配置说明。copy_directory 不会删除旧文件，未来打包必须使用干净 staging；不能盲目打包运行过的目录。

## 性能诊断

新增 --performance（默认关闭），采集 30 秒活动窗口的未截断 CPU 帧间隔，只输出一次汇总；退出过早标 complete=no。排除失焦、零 framebuffer、控制后重置间隔，不加入 glFinish 或逐帧 GPU 查询。平均 FPS=N/总间隔，平均帧时=总间隔/N；中位数按排序中间值，P95 取 nearest-rank ceil(0.95N)。VSYNC=1，统计含 swap/event 等待，不是 GPU 耗时或最大吞吐测试。成熟普通场景参考 18 次 draw call、53218 提交三角形（含天空128退化面），不是逐帧计数；调试线条另计。
实测 PASS：3089 帧，30.009 活动秒；平均 9.715 ms、中位数 8.302 ms、P95 16.913 ms、平均 102.936 FPS，complete=yes。普通初始场景，包含开头的生长及随后成熟状态；VSYNC 开启，无最大吞吐结论。临时纯 CPU 测试使用 1920 个 1/64 秒样本，检查均值／中位数／P95／64 FPS、无效与非活动排除、默认关闭，通过。

## 需求到实现映射

| 已知要求 | 实现/算法 | 验证证据与当前状态 | 限制 |
|---|---|---|---|
| 地面 | Ground、ground shader；4点/6索引，20×20 | Release 初始化及本次人工视觉 PASS | 无复杂地面光照 |
| 天空球 | SphereMesh、sky shader、Texture2D；经纬参数化、去 view 平移 | Release 初始化及本次人工视觉 PASS；2145点/12288索引 | 极点128个提交退化面；视觉待下表 |
| 三草地及双击 | Texture2D、AuthoringInput、Picking、main；UV[0,10]、有限平面射线 | 三图加载与本次人工交互 PASS | 拾取仍忽略树遮挡 |
| 生成的无叶树 | Model/Mesh/Assimp；原 GLB、PreTransformVertices | 几何统计/签名及本次人工视觉 PASS | 统一树皮色，内嵌纹理未渲染 |
| 15 个表面芽点 | BudAnchors/AnchorAuthoring；真实三角形重心附件 | 配置求值及本次人工视觉 PASS | 人工方向，固定IDs1–15 |
| 绿色三维芽 | BudGeometry/BudRenderer；306点/608三角形共享网格 | 初始化及本次人工视觉 PASS | 碰撞不是完整窄相检测 |
| 自然生长 | BudAnimation；错峰、smoothstep、独立尺度、slerp | 日程、视觉与本次人工控制 PASS | 0.1秒上限使墙钟耗时可能延长 |
| 报告/流程图 | docs/report_notes.md、flowchart.mmd | 阶段素材已有；正式报告 NOT TESTED | Stage5C 未开始，无官方格式 |

## Release 人工验收清单

用户在本次 Release 窗口确认“已全部测试，无异常项目”，下表 PASS 基于此次人工确认，不引用旧 Debug 测试替代；并非每项都有独立终端日志。

### A 场景初始化

| 测试项 | 结果 |
|---|---|
| 窗口正常打开 | PASS（本次人工确认） |
| Ground 可见 | PASS（本次人工确认） |
| 天空全景可见 | PASS（本次人工确认） |
| 真实树模型可见 | PASS（本次人工确认） |
| 树底贴地 | PASS（本次人工确认） |
| 无树叶 | PASS（本次人工确认） |
| 无明显破损或缺失几何 | PASS（本次人工确认） |

### B 天空

| 测试项 | 结果 |
|---|---|
| 上下朝向正确 | PASS（本次人工确认） |
| 无明显贴图反转 | PASS（本次人工确认） |
| 无严重接缝 | PASS（本次人工确认） |
| 随相机旋转改变方向 | PASS（本次人工确认） |
| 相机平移无天空视差 | PASS（本次人工确认） |

### C 草地

| 测试项 | 结果 |
|---|---|
| 三张草地均显示且可区分 | PASS（本次人工确认） |
| UV 重复铺贴 | PASS（本次人工确认） |
| 相机移动后地面仍正常 | PASS（本次人工确认） |

### D 地面双击

| 测试项 | 结果 |
|---|---|
| 草地双击循环切换 | PASS（本次人工确认） |
| 单击不切换 | PASS（本次人工确认） |
| 天空双击不切换 | PASS（本次人工确认） |
| 地面范围外双击不切换 | PASS（本次人工确认） |
| resize 后拾取正常 | PASS（本次人工确认） |

### E 树

| 测试项 | 结果 |
|---|---|
| 树皮光照正常 | PASS（本次人工确认） |
| 深度遮挡正常 | PASS（本次人工确认） |
| 无明显缺失三角形 | PASS（本次人工确认） |
| 尺度与位置合适 | PASS（本次人工确认） |

### F 生长

| 测试项 | 结果 |
|---|---|
| 15 芽均出现 | PASS（本次人工确认） |
| 出现错峰 | PASS（本次人工确认） |
| 生长平滑 | PASS（本次人工确认） |
| 长度厚度不同步 | PASS（本次人工确认） |
| 逐渐向外展开 | PASS（本次人工确认） |
| 根部固定 | PASS（本次人工确认） |
| 成熟外观与 Stage 4A 一致 | PASS（本次人工确认） |
| 完成后停止 | PASS（本次人工确认） |

### G 播放

| 测试项 | 结果 |
|---|---|
| SPACE 暂停 | PASS（本次人工确认） |
| SPACE 恢复 | PASS（本次人工确认） |
| R 重播 | PASS（本次人工确认） |
| 暂停时 R 重播 | PASS（本次人工确认） |
| 完成后 R 重播 | PASS（本次人工确认） |
| G 隐藏 | PASS（本次人工确认） |
| G 恢复显示 | PASS（本次人工确认） |
| G 不重置进度 | PASS（本次人工确认） |

### H 相机与窗口

| 测试项 | 结果 |
|---|---|
| W/A/S/D | PASS（本次人工确认） |
| 右键拖动 | PASS（本次人工确认） |
| 滚轮 | PASS（本次人工确认） |
| resize | PASS（本次人工确认） |
| framebuffer 比例正确 | PASS（本次人工确认） |
| ESC 正常关闭 | PASS（本次人工确认） |

### I 作者模式

| 测试项 | 结果 |
|---|---|
| B 开关 | PASS（本次人工确认） |
| 15 个标记贴正确枝条 | PASS（本次人工确认） |
| 点树与方向编辑/选择/删除正常 | PASS（本次人工确认） |
| 候选导出与最终配置分开 | PASS（本次人工确认） |
| 关闭调试恢复草地双击 | PASS（本次人工确认） |

### J 专项时间

| 测试项 | 结果 |
|---|---|
| 暂停数秒恢复无跳变 | PASS（本次人工确认） |
| 失焦数秒恢复无明显跳变 | PASS（本次人工确认） |
| 最小化数秒恢复有效且无明显跳变 | PASS（本次人工确认） |
| 暂停时 R 从零播放 | PASS（本次人工确认） |
| 完成后 SPACE 保持成熟 | PASS（本次人工确认） |
| 完成后 R 从头播放 | PASS（本次人工确认） |

## 错误路径与启动路径

六类真实错误路径均 PASS，使用同一正式 Release 的临时副本，工作目录 /private/tmp：

| 测试 | 退出码 | 结果 | 错误 |
|---|---:|---|---|
| missing_sky | 1 | PASS | Texture loading failed |
| missing_grass | 1 | PASS | Texture loading failed |
| missing_tree | 1 | PASS | Tree model loading failed |
| missing_bud_shader | 1 | PASS | Cannot open shader file |
| missing_anchors | 1 | PASS | Cannot open anchor configuration |
| invalid_signature | 1 | PASS | Anchor schema/geometry signature mismatch |

每项错误包含实际资源路径并打印 Window closed. GLFW terminated.，无信号崩溃、无替代资源。全部临时资源在 finally 恢复并与 source assets 逐字节一致。结果及日志保存在 /private/tmp/cg-hw1-stage5a-4wiuokgu/results.json 及同目录 *.log；未向源码或正式运行目录注入错误。静态析构顺序支持在 context 销毁前释放资源；没有使用 GPU 泄漏分析器，不声称独立泄漏测量。
项目根相对启动：PASS，人工确认场景／控制／专项时间，ESC 退出码 0。异目录绝对/相对启动：PASS。从 /private/tmp 分别执行 `/Users/grahm/Desktop/CG-Homework1/build/release/bin/CGHomework1` 和 `../../Users/grahm/Desktop/CG-Homework1/build/release/bin/CGHomework1`；两次均从 executable 旁加载原资源，默认没有性能汇总。用户分别确认天空／树／生长正常，ESC 退出码均为 0。PATH 裸名称启动仍不支持。

## 数据保护

开始哈希：tree_anchors.txt=faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481；GLB=f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728。15 个 ID 1–15，无 ID18，header签名 fb6b52c057cb5717。结束检查再次匹配上述两个 SHA-256；原 15 个 ID、无 ID18 和签名不变。正式 Release 的 18 个资源结束时仍逐字节匹配，extra files=[]；本次未修改或提升最终配置。

## 后续检查点

Stage5A PASS：独立 Release 构建、资源、签名、15芽、完整人工回归、专项时间、性能、错误路径、异目录启动和哈希保护完成。Stage5B/5C/5D 均未开始，等待用户批准进入5B。没有 Windows 构建、独立包、PDF 或最终提交就绪声明。


## 本次实际日志证据与剩余风险

首次 Release 人工回归 ESC 退出码 0，实际 resize 从 2560×1440 变化到 1642×1142，最后为 2236×1486；日志另记录草地双击循环、数字键、Q/E/F 工作副本编辑、SPACE/R/G/B。用户确认未出现功能异常，正式配置哈希不变。系统打印过 TSM/IMK 输入法消息，不将其解释为本项目异常或宣称终端完全无警告；没有观察到对应功能故障。
此 checkpoint 未更改图形行为、树／芽几何、Shader、导入标志、treeModel、锚点或动画日程。唯一功能代码新增为默认关闭的性能统计及 CLI 接入；CMake 仅加入该源文件。Debug 也重新构建成功，无新增编译警告。
下一阶段需确认官方要求是否必须 Windows 可执行文件及最终报告格式；当前仓库缺少官方原始任务书。Windows 编译／运行、依赖打包、解压运行、独立重建、正式报告、截图和正式流程图验收均 NOT TESTED（未进入对应阶段）。现有流程图的历史顺序细节将在5C按真实 main 校对，不宣称本阶段已完成图表验收。
当前整体提交状态：NOT READY。原因是 Stage5B–5D 尚未执行，不影响 Stage5A 单独通过。
