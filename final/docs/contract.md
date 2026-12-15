# 一屿四时 · 当前约定

布局固定，单位米、秒，右手系，Y 轴向上，静水面 y = 0。场景查询提供地形、岸石、台阶、亭地板、屋顶、行走范围和水面。零树数请求代表岛屿布局，实际有八株桃树。正数请求进入独立压力林场，原岛的布局、时钟、季节与风花状态由会话持有。

同一逻辑帧先收输入和更新物理，再确定相机与镜头，计算一次季节权重、日光与实例。光深度、倒影和主视图读取相同花序及缺瓣位。平面反射翻转绕序，水面与陆地分别写深度和材质遮罩，界面在成像及留影后绘制。运行时以线性光合成，最终输出只编码一次。画质改变重建受影响的渲染目标和水网格，地表遮挡、风场与植物不重置。静态草石列表按视图缓存，精确匹配投影、眼点、画质并在地形切换失效。动态花瓣、飞鸟、飘雪状态独立。

视图控制由交互层仲裁。风的滤波速度与输入历史分开，暂停时保留前者并清空后者。按键唤花和导览不绕过花期时钟。站立与步行服从支持面，摄影飞行可穿越上层结构。声音不主导时钟，缺设备时仍能进入场景。

## 上一轮的接口记录

Final C++17 target, independent of HW2 binaries. Source paths relative to final/. All modules in namespace grove. Metres, seconds, right-handed +Y up, observer normally +Z looking towards -Z. HW2 HeightField terrain shared with collision. Tree ID = planting index. Flower ID = flattened list order (tree, local index); persistent bit mask 1 << petal index stored in Inst.bloom.w. Per-tree motion phase in radians. No scale anisotropy. Opaque, two-sided shading, sRGB vertex colors, linear lighting, final display gamma in shader. GL context and renders owned by main. CPU mesh and motion modules have no GL dependency.
