# HW2 路线图

本文件仅描述阶段任务，不表示后续功能已实现。M0 不创建空 Terrain/Flower 类。

| 阶段 | 计划任务 |
|---|---|
| M0 工程初始化 | 分支创建、构建身份迁移、资产保护、输入预留、回归验收 |
| M1 程序化丘陵 | 网格细分、fBm 高度场、山脊和平缓种植区、网格法线、CPU 几何测试 |
| M2 地形材质与天空 | 草地纹理、高度/坡度材质混合、光照、天空球复用、相机远近裁剪、地形拾取适配 |
| M3 程序化桃花与树叶 | 五瓣参数化花瓣、花萼与花托、花丝与花药、叶片几何、附着系统、近景视觉验收 |
| M4 开花动画 | B 键启动、花蕾到盛开状态机、每朵花独立时间线、花瓣弯曲与展开、错峰开放、暂停及重播 |
| M5 树林、风场与粒子 | 多树实例、坡地种植、风场、花瓣飘落、性能优化 |
| M6 最终视觉与报告 | 场景打磨、功能验收、算法记录、截图与报告 |
| M7 Release 发布 | macOS Release、Windows x64 Release、动态依赖整理、独立目录启动、Canvas 提交 ZIP |

## M1 接入边界

先以 M0 的 CPU 回归和 GUI 清单冻结参考结果，再单独设计地形 CPU 数据和测试。
现有接入点为 `include/Ground.h` / `src/Ground.cpp` 的平面网格、`src/main.cpp` 的地面创建/绘制/树落地变换，后续地形拾取涉及 `include/Picking.h` / `src/Picking.cpp` 与 `processGroundPick`。
`assets/shaders/ground.*`、草地 Texture2D 和 SphereMesh 可复用；扩展构建源列表在 CMakeLists.txt。
CPU 地形测试可放 tests/ 并独立于 OpenGL；不要改变树木 ModelGeometry 的排序或借用它重排树网格。
保持树的局部锚点权威性；坡地放置只通过一致的 treeModel 应用到树和附件。
这些是接口位置说明，本阶段没有实现地形、花瓣或新动画。
