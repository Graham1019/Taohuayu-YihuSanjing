# HW1 Checkpoint 5B-3A 历史记录

HW2 的 Windows 构建、内部验收包与实测结果见 [HW2 Windows Release](windows/hw2_release.md)。

当前仅进行 Checkpoint 5B-3A：共享 CPU 几何兼容诊断。没有创建发行包或 ZIP。

## 当前可执行验证

构建命令和结果详见 stage5b_validation.md。CGHomework1GeometryCheck 与 GUI 共用导入与签名逻辑，默认读取可执行文件旁 assets。诊断非零退出即阻断该平台几何验收，不修改正式配置。

macOS Debug/Release CPU 检查通过；Windows 的新 CPU 检查等待提交 workflow 后运行，不能用 5B-2 编译成功替代。

## 后续检查点（尚未执行）

- 5B-3B：Windows 实际 PE/DLL 递归依赖、许可证、干净 staging、manifest、候选 ZIP 及解压静态检查。CI 的 vcpkg PATH 仅用于测试，不能当作独立分发方案。
- 5B-3C：仅对 macOS staging 副本收集/重定位 dylib、签名、许可证及 ZIP；原 Homebrew 库不修改。现有工具/应用仍依赖 Homebrew，未验证独立性。
- 5B-3D：新目录解压、manifest 校验、真实图形和资源路径验收。Windows GUI/Unicode/导出、干净 Mac 尚未测试；ad-hoc 签名也不等于 notarization。

每一步须人工批准，不自动继续。最终包不得包含临时候选、旧二进制或构建中间文件。
