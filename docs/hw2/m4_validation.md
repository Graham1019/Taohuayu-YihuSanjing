# M4 验证记录

2026-11-10，macOS Apple Silicon。M3 PR #6 仍 OPEN；GitHub API 确认 head=0899abfb2eceb5408d5363f7fc344d4f6e10d461。初始工作区干净，在该提交新建 M4 分支。沙箱 git fetch DNS 失败；提升权限后的 git fetch 成功，M3引用未变；API head 作为独立核对依据。

## 自动检查

- macOS Debug / Release 配置及构建成功。
- 两配置 CTest：BloomCheck、FlowerCheck、TerrainCheck、MaterialCheck 全部 PASS（4/4）。
- 两配置 HW1 GeometryCheck PASS；15 anchors / IDs 1–15、签名 fb6b52c057cb5717。
- 两配置 geometry_check_failures.py 各18/18通过。原测试未删除、未放宽。
- BloomCheck 使用异常断言，Release 仍生效：Idle、不自动运行、start一次、重复/暂停B、15合法调度、固定顺序、混合阶段、独立瓣偏移、进度范围/单调/确定性、有效矩阵/枢轴、完成稳定/末态成熟精确一致、暂停恢复、reset/replay、非法dt/大步长、inactive时间门、60/144 FPS、P冻结模拟、互斥mask、真实shader曲率和法线。
- 首轮测试发现角度末端因浮点误差低于成熟角，已改为从成熟角正向加剩余角并 clamp easing，重新通过。

近景首轮发现收拢瓣宽度导致星形交叉，增加连续横向卷窄（40%→100%），保持拓扑与最终几何不变，同时更新逆转置法线和CPU验证。

CPU inactive 测试验证控制器时间门，不冒充操作系统失焦/最小化或按键事件的实际 GUI 验收。

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel 8
ctest --test-dir build/debug --output-on-failure
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 8
ctest --test-dir build/release --output-on-failure
build/debug/bin/CGHomework1GeometryCheck
build/release/bin/CGHomework1GeometryCheck
```

## 实际渲染与待办

Release 实际 macOS OpenGL 窗口启动、GLSL 编译、阶段 glReadPixels 导出及自动退出成功；2560×1440。PPM 使用 sips 转 PNG，无内容重绘。证据在 Git 忽略目录 M4-evidence/，不提交图片和日志。

- scene/stage-0..5：开花前、t≈0.15、2、4、6、duration 秒。全树中段存在芽苞/半开/成熟共存；丘陵、天空和原树保持显示。
- front/stage-0..5：原 ID1 机位的全局阶段。
- first-flower/stage-0..5：ID5 近景，t≈0.15、0.55、1.1、1.65、duration，供检查真实收拢/半开/成熟。
- 截图是达到目标时间后的第一个渲染帧，不强制篡改控制器时间。

自动截图不证明交互 GUI PASS。CUA 无法连接裸 GLFW 可执行文件（Invalid app），未使用其他方式伪造 UI 输入。

**人工待验收**：普通启动无自动开花；B即时响应/重复/Finished重播；SPACE暂停恢复无跳变；R回到Idle且芽苞重播；P进入退出保留进度；G/H；数字键、草地双击；相机、resize、最小化/失焦恢复、ESC。Debug GUI未验收。用户已表示“稍后检查并反馈”，并实际操作普通窗口；日志记录B/R/G、数字键选择、resize和正常退出。SPACE/P/H、拾取、相机及视觉正确性不能仅凭日志推断；用户尚未确认的项目均不标PASS。

观察局限：花瓣近景仍有多边形轮廓，暗面偏灰；花瓣/花萼及部分叶根遮挡沿用M3。芽苞与收拢花是逐朵切换，非连续拓扑变形，近景可能看到轮廓变化。无碰撞求解，未证明全树所有姿态无穿模；静态帧也不能证明没有时间闪烁。

复现截图：
```sh
build/release/bin/CGHomework2 --m3-view scene --m4-autostart --m4-captures M4-evidence/scene --m3-seconds 45 --performance
build/release/bin/CGHomework2 --m3-view front --m4-autostart --m4-captures M4-evidence/first-flower --m3-seconds 14
```
测试模式预留2活动秒芽苞展示再启动。无该参数时必须按B。--m3-view单独使用仍为M3静态预览。

## 性能

Release / VSYNC=1 / 固定 scene 机位 / 活动窗口 / 含实际截图读回。最终日志 M4-evidence/performance-final.log；没有按键输入干扰。中间一次采样收到B/R/G输入，已排除并重测。

| 阶段 | 活动秒 | 帧数 | 平均ms | P95 ms | FPS |
|---|---:|---:|---:|---:|---:|
| 整体 |30.007|3497|8.581|14.240|116.541|
| 开花前 |2.007|223|8.999|16.700|111.122|
| 开花中 |8.092|921|8.786|16.646|113.822|
| 开花后 |30.000|3542|8.470|13.789|118.066|

整体及完成后样本满30活动秒；单轮开花前/中是短窗口，明确不当作各自30秒统计。后续日志给每段直接加标签，防止30秒自动报告与退出报告混淆。包含swap/event/VSYNC，并非GPU计时；不能据此声称比M3更快。M3为8.537ms/P95 14.164ms/117.133FPS；M4中段短样本波动没有证明持续性能瓶颈。

花叶上限135 Draw Calls，另加原场景；无debug时约138。没有每帧CPU网格重建、GPU Buffer上传或VAO创建；15个固定FlowerInstance初始化缓存，运行中只做矩阵/uniform更新。未运行GPU分析器。

## 资产与范围

- GLB SHA-256：f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728
- Anchors SHA-256：faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481
- 几何签名：fb6b52c057cb5717

未修改GLB、权威anchors、Assimp导入/签名、M1 HeightField/TerrainMesh、M2 shader、M3花瓣基础拓扑、Windows workflow、vcpkg及打包。无新增第三方依赖。只提交M4必要源码、CPU测试、文档，不提交日志、构建和证据图；不自动合并PR，不启动M5。
