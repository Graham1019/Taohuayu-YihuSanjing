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
