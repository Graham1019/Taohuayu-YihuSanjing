# M2 地形材质、光照与天空设计

基于 M1 bbf251a1501de384d268292582b56be02c383c43。HeightField、TerrainMesh、Terrain、Texture2D、Shader 类及天空 shader 无需修改；仅扩展地面 shader 与 main 场景绑定。GLSL 330 Core。

## 材质来源与交互

复用已有 Poly Haven CC0 1K diffuse JPG；授权与下载哈希见 ../../assets/ATTRIBUTION.md：Leafy Grass（Charlotte Baglioni）、Sparse Grass（Amal Kumar）、Withered Grass（Charlotte Baglioni）。没有新资产、重新编码或贴图修改。天空仍是 CC0 Kloppenheim 05 Pure Sky。

基础层使用用户选中的 grass_01/02/03。数字键和双击仍按原输入及地形拾取路径切换；变化完整保留在种植区，在远处高山随基础层权重减小。丘陵层固定 Leafy Grass × (0.78,0.86,0.72)，高／陡坡层固定 Sparse Grass × (1.08,1.02,0.88)，表现稀疏植被和浅土，不声称真实岩石。默认选中 Leafy Grass 保持绿色；主动选择 Withered Grass 则保留原有枯草外观。

## 高度和坡度权重

令 S(a,b,x)=smoothstep(a,b,x)，h 为世界 Y，n 为归一化世界法线：

```
s = 1 - clamp(n.y, 0, 1)
u = 1 - (1-S(3,15,h)) * (1-S(0.025,0.18,s))
v = 1 - (1-S(18,29,h)) * (1-S(0.16,0.36,s))
w = ((1-u)*(1-v), u*(1-v), v)
w = w / (w.x+w.y+w.z)
albedo = base*w.x + hill*w.y + sparse*w.z
```

权重非负、理论和恒为 1（仍显式归一化），分母不会趋零。阈值端点一阶连续；实际默认种植区半径 16 内基础权重 >0.999。高度与坡度用平滑并集，避免仅高度造成明显水平色带。正常网格法线非零、有限；模型矩阵必须可逆。

## 数据输入与光照

attribute 0 position、1 normal、2 UV；model/view/projection 不变。顶点输出世界高度、UV 及 inverse-transpose(mat3(model)) 变换后的法线；片元插值后重新归一化。M1 平滑顶点法线保持不变。

main 的 SCENE_LIGHT_DIRECTION=(-0.5,-1,-0.3) 表示光传播方向，同时设置地面和树木 uniform。朝光方向是 normalize(-lightDirection)。

```
d = max(dot(normalize(worldNormal), normalize(-lightDirection)),0)
color = albedo * (0.38 + 0.62*d)
```

地面环境项比树木原有 0.30 略亮，背光不发黑；树木仍为 0.30+0.70*d。无阴影、PBR、色彩空间改造或动态天空。照片里的光源不由该方向光驱动，只有树与地面统一。

## 纹理和渲染状态

| 单元 | 地面 sampler | 内容 |
|---|---|---|
| 0 | groundTexture | 选中草地 |
| 1 | hillTexture | grass_01 |
| 2 | sparseTexture | grass_02 |

所有 sampler 初始化一次。每次地面 draw 保存并恢复三个单元的绑定和活动单元；天空单独使用并恢复单元 0。树木、芽苞使用既有颜色材质。Texture2D::bind(unit) 已充分支持此调用，无新增管理框架。图片只在初始化加载和上传，三张草地保留双轴 GL_REPEAT、GL_LINEAR_MIPMAP_LINEAR；UV 每 2 世界单位一周期。析构发生于 GLFW 上下文销毁之前。

顺序：清屏 → 天空 → 地形 → 树 → 可见芽苞 → 可选锚点调试。天空 view 去平移、保留相机旋转；半径 50，内部朝向 CCW，绘制时启用背面剔除、禁止深度写入，之后恢复状态。深度测试保留；先画天空且不写深度，所以更远的地形也可覆盖天空。near=0.1，far=450；默认地形宽 256，在主要观察区可覆盖完整范围，不保证相机无限远游走。未发现需要增加雾的已报告问题，因此没有引入雾。

## 测试、性能与局限

CMake 从 ground.frag 提取无嵌套块的 terrainWeights 函数，原文生成构建目录头文件，用 GLM 编译并测试；Shader 修改自动触发重新配置。该机制只支持当前简单函数形态，未来增加嵌套块需同步调整提取方式。不是重复维护 CPU 权重实现，也不代替 GPU shader 编译和视觉验收。

每片元三次纹理采样，仍为单次地形 draw；网格和纹理只初始化一次。有限矩形边缘、远处重复纹理、极陡坡 XZ 投影拉伸、无真实投影阴影、非线性色彩直接光照均为现有限制。没有 GPU profiler 或泄漏工具验证，不承诺最大 FPS。实际帧间隔见验证文档。

## M3 接口准备（本阶段不实现）

桃花可复用权威锚点的局部姿态及 treeModel 变换，与现有芽苞渲染接口衔接；不得改变树导入顺序或几何签名。新花朵 shader 应约定世界法线、光传播方向的负号及共享场景光源。每个 draw 明确声明 sampler 单元并恢复状态。B 仍为未来开花占位，不在 M2 引入花叶几何或动画。
