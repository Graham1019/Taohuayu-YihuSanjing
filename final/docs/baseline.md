# 一屿四时 · 2026-12-15 基线

本轮重新核对 origin 和提交祖先。codex/final-peach-grove 为 6c54d88dfba4687208363f3a2b41b371be571a30，对应上一轮 Draft PR #11，祖先含下列 75ec212 和 HW2。以独立克隆 CG-Dreamscape 在此基础上新建 codex/taohuayuan-dreamscape。Draft PR #12 的目标是上一轮分支。旧工作区、旧提交材料和早期测试均单独保留。以下为历史记录，旧性能与测试不外推到本轮。

## 2026-12-14 实地核对

外层「计算机图形学」为尚无提交的容器。CG-Homework1 与相连的 M5、M6 工作树分别为 47d25ce、46cb4fa、e145d0e，核实时均干净。更新远端跟踪引用后，origin/main 为 9df95ee153e00e93e3a2782836ef9a90ddd06a1a，origin/feat/homework2 为 27aeabdf627900bef249009b37a33b36c0602cf3，origin/feat/hw2-windows-release 为 75ec212043be36912392c747a756e4d10db683fa。后者包含前者，另有 ba14fdb 和 75ec212 两个提交。PR 10 为 Open Draft，指向 feat/homework2。CG-Final 使用单独的 Git 克隆与 codex/final-peach-grove 分支，从 75ec212 开始。无合并。

本机 Release 历史工程 7 项 CTest 通过，窗口实测 Apple M5 Pro、OpenGL 4.1 Metal - 90.5、GLSL 4.10，逻辑 1280×720、帧缓冲 2560×1440。旧版每花 9 次绘制、每树 75 朵、六树，原始留图来自 forest-hero。历史验证仅用于比较。最终工程继续用 HW2 HeightField、TerrainMesh、Windows 宽字符路径、GLAD、stb、天空与草地素材及 Shader 封装。树体改为程序生成，最终运行无需 Assimp 和旧树模型。历史工程可从完整仓库用 CG_BUILD_HW2 单独配置。
