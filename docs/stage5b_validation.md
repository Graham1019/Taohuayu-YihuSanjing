# Stage 5B — 平台、运行依赖与交付验证

当前进度：5B-2 已在真实 Windows CI 通过编译和资源完整性验证。5B-3A 的共享 CPU 几何诊断本机已验证，Windows 新诊断尚待提交运行。下文历史检查按当时范围保留；当前结果见末节。

## Checkpoint 5B-1：平台与依赖评估

日期：2026-10-18，Asia/Shanghai。项目根 CG-Homework1；开始时 main / 2676752（Validate macOS Release and add performance diagnostics），工作区干净，Stage5A 已提交。
本检查点只读取源码、包配置和 Mach-O 依赖，并建立评估记录；没有重新编译或运行图形程序，没有创建 CI、分发目录或 ZIP。Stage5A 的人工 PASS 属于既有证据，不冒充本次重测。检查点5B-2、5B-3须分别获得批准后开展；Stage5C未开始。

## 平台状态矩阵

| 项目 | 状态 | 证据与范围 |
|---|---|---|
| macOS Debug / Release | PASS（Stage5A既有记录） | 已在本机 arm64 构建、人工完整回归；本次未重跑 |
| macOS 链接依赖/架构/最低系统分析 | PASS（本次静态检查） | file、otool -L、otool -l、CMake缓存及导入配置 |
| macOS 无Homebrew的独立分发包 | BLOCKED（当前产物） | executable仍使用绝对Homebrew dylib路径；依赖尚未捆绑 |
| macOS ZIP解压运行/干净Mac运行 | NOT TESTED | 5B-3未开始，不能由本机开发环境运行推断 |
| Windows MSVC x64 编译 | PASS（5B-2） | run 39113639329；本次共享 CPU 拆分后的版本仍待新 CI |
| Windows CI | PASS（5B-2）／新诊断 NOT RUN | 86ed286 的完整 workflow 成功；5B-3A 待用户提交推送 |
| Windows Assimp几何签名 | NOT TESTED | 必须真实导入并匹配fb6b52c057cb5717，不能从编译结果推断 |
| Windows 图形/作者导出/Unicode/解压包 | NOT TESTED | 要求真实Windows运行，不以CI编译替代 |
| 平台与依赖评估 | COMPLETE | 等待用户批准5B-2，不代表整个Stage5B通过 |

## 受保护数据

本次起止SHA-256一致：

- assets/config/tree_anchors.txt：faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481。
- assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb：f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728。
- 原配置15行数据、ID1–15、无ID18；header TREE_ANCHORS_V1 fb6b52c057cb5717。

没有修改模型、锚点、导入标志、treeModel、芽几何、渲染算法或动画日程。签名不匹配须停止接受该平台，不更改期望签名或忽略无效引用。

## CMake与语言兼容性

| 项目 | 当前实现 | 判断/后续验证 |
|---|---|---|
| C++17 | CMAKE_CXX_STANDARD=17 / REQUIRED / EXTENSIONS OFF | VS2022/MSVC具有所需filesystem、optional、clamp等接口；实际编译NOT TESTED |
| OpenGL | find_package(OpenGL REQUIRED)，OpenGL::GL | GLFW建3.3 Core，GLAD1加载函数；Windows需要真实支持3.3 Core的驱动，CI机器不能假定满足 |
| macOS特例 | main.cpp:188 __APPLE__ forward-compatible；CMake:52屏蔽弃用提示 | 条件限制在macOS，无Windows.h或Win32业务代码 |
| GLFW | find_package(glfw3 CONFIG REQUIRED)，glfw target | 本机导入为SHARED；Windows所选port必须验证同名target及实际链接方式 |
| GLM | glm::glm target | GLM数学接口为header-only；当前Homebrew导入target实际附带SHARED二进制是包配置特性。Windows固定vcpkg port强制STATIC，不要求GLM运行时DLL |
| Assimp | assimp::assimp target | 本机SHARED 6.0.5；Windows必须确认配置与补丁、版本和有序几何 |
| GLAD | vendored v0.1.36，C源与3.3 Core header | 头中已有_WIN32调用约定处理；gladLoadGLLoader接GLFW，不混GLAD2 |
| GLSL | 全部330 core | 未使用410专属Shader；GPU/driver运行仍需验证 |
| 警告/编码 | MSVC /W4，其他编译器-Wall -Wextra -Wpedantic | 无/WX；fopen、strerror可能出现C4996。UTF-8中文源码建议在5B-2评估/utf-8，不能将它误当Windows文件路径Unicode修复 |
| 运行资源复制 | 独立copy_assets依赖，VERBATIM，TARGET_FILE_DIR | 可保留多配置逻辑，无硬编码include/lib路径；copy_directory会保留目的端旧文件，打包必须用新staging |

CMake最低3.20保持不动。本次没有识别出必须立即改动图形/CMake才能完成评估的原因。
当前 RUNTIME_OUTPUT_DIRECTORY 设为 build目录/bin，没有设置各配置覆写。按CMake多配置规则，使用 build/windows-x64 + Release 的**预期**产物为 build/windows-x64/bin/Release/CGHomework1.exe，相邻assets也应在那里；这是配置规则推导，尚未由Windows构建确认。[CMake输出目录规则](https://cmake.org/cmake/help/latest/prop_tgt/RUNTIME_OUTPUT_DIRECTORY.html)

## macOS实际运行依赖

本机工具：CMake4.4.3；Apple clang21.0.0，target arm64-apple-darwin25.5.0；系统macOS26.5.1。本次未安装/升级任何依赖。

| Mach-O | 架构 | LC_BUILD_VERSION minos / sdk | 主要依赖 |
|---|---|---|---|
| build/release/bin/CGHomework1 | arm64 | 26.0 / 26.5 | 下列3个Homebrew dylib、系统OpenGL、libz、libc++、libSystem |
| /opt/homebrew/opt/glfw/lib/libglfw.3.dylib | arm64 | 26.0 / 26.5 | Cocoa/IOKit/QuartzCore/CoreFoundation/AppKit/CoreGraphics/CoreServices/Foundation、libobjc、libSystem |
| /opt/homebrew/opt/glm/lib/libglm.dylib | arm64 | 26.0 / 26.2 | 系统libc++、libSystem |
| /opt/homebrew/opt/assimp/lib/libassimp.6.dylib | arm64 | 26.0 / 26.4 | 系统libz、libc++、libSystem |

版本以brew及package config为准：GLFW3.5.1、GLM1.0.3、Assimp6.0.5。dylib的current version不总等于包版本（GLFW显示3.5.0，GLM显示0.0.0），不能据此改写依赖版本。
executable还有 LC_RPATH=/opt/homebrew/lib；Assimp还有@loader_path/../lib。当前闭包未发现其他非系统dylib，但每次重建/更换依赖仍须重新递归检查。系统OpenGL/frameworks、libc++、libSystem、libz不随意复制进包。
CMake缓存 CMAKE_OSX_DEPLOYMENT_TARGET 和 CMAKE_OSX_ARCHITECTURES 均为空；实际Mach-O仍是arm64/minos26.0。当前产物不能宣称支持所有Apple Silicon macOS，也不能只改主程序deployment target就声称可运行于更早系统。

### 建议的最小macOS捆绑方案（仅计划，未执行）

5B-3在全新staging复制Release executable、从source assets复制所需资源、加入lib与LICENSES及运行说明。解析依赖并复制真实解析到的第三方dylib，重写**副本**的install name/依赖为@executable_path/lib或@loader_path相对形式，去除副本中的Homebrew rpath，再重新检查依赖闭包。不能修改Homebrew安装或原始build产物。
修改Mach-O后签名会失效；本机具备install_name_tool和codesign，可对包内库及程序重新ad-hoc签名。签名校验不等同Developer ID公证、Gatekeeper或干净Mac验证，不假装已完成这些测试。
建议保持平铺CGHomework1 + assets/ + lib/ + LICENSES/ + README，保留现有executable-relative资源逻辑，无需修改图形代码或改成.app。
用新ZIP解压目录、不同cwd启动；用加载路径日志检查真正加载包内dylib而不是本机Homebrew回退，并请用户视觉验证和ESC。干净Mac/较早系统若不可用则NOT TESTED。现成依赖的minos26.0只能承诺为候选最低要求，实际跨机器兼容仍待验收；若必须支持旧系统，需要连同依赖重新构建并复核签名。

## Windows依赖复现策略（5B-2计划）

5B-1检查时仓库没有vcpkg.json、vcpkg-configuration.json、CMakePresets或Windows CI workflow；5B-2现已添加manifest和workflow，见后文。建议只声明glfw3、glm、assimp三个直接依赖，GLAD与stb_image继续vendored，不再额外引入其他loader。
优先VS2022 / MSVC x64 / x64-windows动态triplet；固定vcpkg checkout与builtin-baseline，并核实versions数据库后用overrides固定需要的版本和port-version。仅列最低版本不等于完全锁定。当前官方port metadata可查到assimp6.0.5、glfw3 3.5.1、glm1.0.3；这说明版本有候选，不代表已经选定或验证registry快照。[vcpkg版本机制](https://learn.microsoft.com/en-us/vcpkg/users/versioning)
不要写入编造的baseline SHA；下检查点应记录真实registry commit及全部解析版本。Homebrew recipe和vcpkg port的补丁/依赖组织可能不同，即使相同Assimp版本也不保证相同几何。

以下PowerShell命令是待验证模板，只有在5B-2选定并建立固定manifest/toolchain后才能按实际环境使用；本次未执行：

```powershell
cmake -S . -B build/windows-x64 -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build/windows-x64 --config Release --parallel
# 当前CMake规则预期：build/windows-x64/bin/Release/CGHomework1.exe
```

### DLL与CI（未执行）

5B-2需在真实Windows构建后用dumpbin /DEPENDENTS等检查exe和非系统DLL的递归闭包；不能凭当前macOS结果猜DLL文件名或数量。包括实际MSVC CRT需求，区分系统/API-set、第三方及VC Redistributable，不复制系统OpenGL DLL或无关安装的文件。
CMake file(GET_RUNTIME_DEPENDENCIES)在3.16已有，可在兼容3.20的独立安装/打包脚本中评估；TARGET_RUNTIME_DLLS从3.21才有，不能在声明最低3.20时无保护使用。前者也需要合适的平台工具和过滤，后者依赖正确的IMPORTED_LOCATION/SHARED元数据，不能替代实际PE闭包检查。[CMake3.20 file参考](https://cmake.org/cmake/help/v3.20/command/file.html#get-runtime-dependencies)、[TARGET_RUNTIME_DLLS参考](https://cmake.org/cmake/help/latest/manual/cmake-generator-expressions.7.html#genex:TARGET_RUNTIME_DLLS)
候选workflow应在Windows runner固定工具链/registry、装依赖、配置、MSVC Release编译、断言真实exe及资源存在、收集正确Release DLL/许可并上传artifact。文件仅准备时记NOT RUN，须用户审阅提交后查看真实Actions结果；不自动提交/推送。不将CI编译和artifact上传当作GPU运行验证。

## 路径与事务导出评估

| 位置 | 当前行为 | 风险/验收要求 |
|---|---|---|
| main.cpp:249 | canonical(argv[0]).parent_path()/assets | 带路径启动不依赖cwd，5A已实测macOS相对/绝对；PATH裸名称不支持。Windows main的窄argv编码及Unicode需单独验证 |
| Shader.cpp:11 / BudAnchors.cpp:120 | ifstream直接接filesystem::path | C++17路径接口比主动转窄好，但错误消息仍可能path.string转换失败；不能据此保证整条Unicode加载链 |
| Model.cpp:23,33 | path.string后Assimp::ReadFile | 窄编码风险；需要检查实际Assimp Windows IO行为，中文用户名/目录不能宣称支持 |
| Texture2D.cpp:31,38 | path.string后stbi_load | 当前stb TU没有STBI_WINDOWS_UTF8，Windows窄fopen受代码页影响，Unicode路径未验证 |
| CandidateExport.cpp:23,25 | 窄filename构造临时名、窄fopen("wbx") | ASCII名字不代表父目录ASCII；Unicode临时文件创建也可能失败 |
| CandidateExport.cpp:31–37 | 全写入/flush/close检查后filesystem::rename | 保护旧目的文件的设计应保留，Windows须测试已存在文件替换、只读/占用/权限错误与失败重试 |

Microsoft CRT支持x独占创建修饰，窄filename默认按ANSI代码页解释；“/utf-8编译选项”或ccs内容编码不等于修复所有Windows Unicode路径。[fopen/_wfopen参考](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fopen-wfopen?view=msvc-170)
Microsoft STL当前源码的rename使用支持替换目的文件的MoveFileExW；不能笼统声称Windows一定不能替换已有文件。也不能由上游源码推断所选VS2022版本、共享锁、杀毒软件及文件系统上的运行结果。[MS STL实现](https://github.com/microsoft/STL/blob/main/stl/src/filesystem.cpp)
可能的最小修复方向留给5B-2：保留native path直到I/O边界；stb/GLB可评估通过filesystem::path打开字节后送内存接口，或使用经核实的UTF-8桥接；任何更换模型读取入口仍须保持import flags并复核实际签名。独占临时文件可评估Windows宽CRT接口，不能改成会截断旧数据的非独占打开。无需为此加入Windows.h、Win32图形代码或大型路径框架。
导出若失败仍须在authoring边界捕获，保留窗口、候选、选中项和模式。坚持same-directory temp、完整write/flush/close、rename、失败清理本次临时文件；绝不增加remove(destination)后rename的回退。

## Assimp签名是运行验收硬门槛

Model.cpp当前flags：Triangulate、GenSmoothNormals、JoinIdenticalVertices、ImproveCacheLocality、SortByPType、PreTransformVertices，不改动。签名由保留CPU网格数量、有序positions/normals的float位模式、indices构成，不包含UV；版本相同仍可能因构建参数、补丁或浮点结果不同而不匹配。
macOS历史实测：1 mesh、28835 vertices、120000 indices、40000 triangles；目标高度6；签名fb6b52c057cb5717。本检查点只复核资源hash与源码，不冒充重新导入。
Windows必须实际记录mesh统计、bounds、treeModel、计算的真实签名。当前加载器在签名错误时只报期望配置不匹配；若失败需用一次性诊断取得实际计算值用于比较，而不是改期望签名。失败即Windows运行验收BLOCKED；不得跳过锚点、生成新树或自动重做15点。

## 授权与分发清单

项目已保留GLAD与stb许可证、素材CC0来源。第三方动态库也须附准确版本的许可：GLFW为Zlib，GLM采用MIT，Assimp主体BSD-3-Clause及其发行文件内第三方通知。Homebrew Assimp recipe还列出多个内嵌组件许可；vcpkg拆分的实际依赖不同，不能只附Assimp主体后声称许可闭包完整。下一检查点记录实际安装后的copyright/license文件；不引入或捆绑未用的库。[Assimp6.0.5许可证](https://github.com/assimp/assimp/blob/v6.0.5/LICENSE)
当前Homebrew主LICENSE位置为assimp/LICENSE、glfw/LICENSE.md；GLM许可可从固定1.0.3源码获取，尚未复制到项目包。未创建dist/macOS-arm64或dist/Windows-x64，不创建空的假Windows发行目录，不修改已有发行包。

## 本次命令与下一步

实际执行仅为检查：pwd、git status/log/branch/diff、shasum、源码/包配置读取、file、otool -L/-l、brew list --versions、cmake/clang版本、uname、工具路径查询；另查阅官方CMake、Microsoft/vcpkg/STL和Assimp文档。没有build、安装依赖、启动窗口或发起CI。
5B-1结束时：评估完成，5B-2尚未开始（当前5B-2进度见后文）。后续阻塞点为Windows工具链/CI实际结果、Unicode/导出实测、几何签名，以及5B-3的相对依赖重定位、许可证闭包与ZIP解压运行。本轮按用户已指定的Windows x64目标评估；官方是否强制Windows发行仍不明确，不据此虚构评分要求，也不将其作为准备CI的额外审批条件。整体提交NOT READY。


## Checkpoint 5B-2：Windows x64 CI 准备（2026-10-18）

### 工作范围与基线

基线仍为 main/2676752。开始时README.md修改及未跟踪stage5b_validation.md是经用户确认应保留的5B-1改动，未重置、恢复或丢弃。当前只准备工作流，未提交、推送、创建PR或触发远端CI。没有修改CMakeLists.txt、C++、Shader、导入标志、模型、15点或动画。
新增vcpkg.json与.github/workflows/windows-release.yml。README链接更新。没有进入5B-3、创建发行包或最终报告。

### 固定版本的真实证据

通过官方git ls-remote取得vcpkg master当时的真实commit，再下载同一commit的baseline、versions数据库和port文件逐一检查，不依赖浮动master页面的旧缓存。

- 固定checkout与builtin-baseline：bf19794383e8fb95eba5aa553235bc8ec2271688。
- 该commit的tool metadata固定VCPKG_TOOL_RELEASE_TAG=2026-09-26；Windows实际bootstrap版本须CI输出确认。
- 根manifest只有glfw3、glm、assimp三个直接依赖；GLAD1和stb_image仍由工程vendored源码提供。Assimp port的必要传递依赖不等于新增应用图形功能。

| 直接依赖 | baseline / override版本 | port-version | 官方versions数据库git-tree |
|---|---|---:|---|
| glfw3 | 3.5.1 | 0 | 983a9c6ea042da294d61cb405600725dd7c22bbd |
| glm | 1.0.3 | 0 | fbe815929bda5a29c7d1890ddae28f31e8fe4f5d |
| assimp | 6.0.5 | 0 | 6ae8381bbc3636f3010498fb16ecfcebaded3f26 |

manifest的overrides固定直接版本，baseline固定默认传递依赖版本集合；checkout相同提交防止工具链漂移。CI也检查checkout与manifest baseline一致。Windows runner镜像及VS2022补丁会更新，故仍需记录实际MSVC/CMake/已解析包版本，不声称整个编译环境位级固定。
官方证据：[固定baseline](https://github.com/microsoft/vcpkg/blob/bf19794383e8fb95eba5aa553235bc8ec2271688/versions/baseline.json)、[Assimp版本](https://github.com/microsoft/vcpkg/blob/bf19794383e8fb95eba5aa553235bc8ec2271688/versions/a-/assimp.json)、[GLFW版本](https://github.com/microsoft/vcpkg/blob/bf19794383e8fb95eba5aa553235bc8ec2271688/versions/g-/glfw3.json)、[GLM版本](https://github.com/microsoft/vcpkg/blob/bf19794383e8fb95eba5aa553235bc8ec2271688/versions/g-/glm.json)。

**GLM说明：** GLM数学实现按头文件使用，不能笼统描述为需要运行时动态库。本次固定vcpkg port使用ONLY_STATIC_LIBRARY，即使打开GLM_BUILD_LIBRARY，也不会产生应用需要的GLM DLL。现有macOS的glm::glm确实链接Homebrew附带的dylib（5B-1 otool实测），这是该安装包target的配置，不是GLM本身必须有动态库的结论。本次保留当前macOS链接方式，不改成另一个target。

### 工作流步骤与安全范围

1. windows-2022，VS2022 generator，-A x64，PowerShell；顶层权限仅contents:read。
2. 用固定SHA的actions/checkout取工程，persist-credentials:false。
3. 同样用checkout将固定vcpkg提交放入CI临时工作树的.ci/vcpkg；不是在本地工程新增vendored vcpkg。固定VCPKG_ROOT，避开runner预装版本。
4. 验证baseline一致，bootstrap -disableMetrics，打印vcpkg/CMake版本及VS2022实际MSVC工具版本。
5. vcpkg manifest install，target/host均x64-windows，安装目录build/windows-x64/vcpkg_installed。禁用浮动binary cache；编译并发2，90分钟job上限。记录实际Package/Version/Port-Version/Architecture。
6. CMake configure使用显式toolchain/installed目录，VCPKG_MANIFEST_INSTALL=OFF，因为前一步已显式安装，避免重复安装；仍使用原find_package与copy_assets。
7. MSVC Release build（不是CMAKE_BUILD_TYPE）；记录完整依赖/configure/build日志，native命令退出码非0时明确失败。
8. 验证bin/Release/CGHomework1.exe存在并读取PE machine字段确认x64；不执行exe。
9. 检查10个Shader、天空、三草地、GLB和锚点，运行副本与source SHA-256一致；再核对两项权威hash、15个ID及header。
10. 只有成功后上传Release输出目录为CGHomework1-Windows-x64-Release-build，附BUILD_ARTIFACT_README.txt明确不是已验证发行包。无论成败尝试上传已有*.log，便于根据真实错误修复。

checkout固定11d5960a326750d5838078e36cf38b85af677262，upload-artifact固定ea165f8d65b6e75b540449e92b4886f43607fa02，均由官方仓库v4 ref实际核实。工作流不创建提交、不推送、不改仓库设置、不发布GitHub Release，不需要写仓库权限。触发为main push、pull_request及workflow_dispatch，不使用pull_request_target。
标准vcpkg工具链可能执行自身的app-local复制；本检查点没有新增DLL打包规则，也不据现有产物宣称DLL/许可证闭包完整。最终依赖收集与解压验收留给5B-3。

### Windows CMake命令（5B-2 准备时记录，后续已执行）

以下环境变量在workflow中定义；本机没有执行Windows命令：

```powershell
cmake -S . -B build/windows-x64 -G 'Visual Studio 17 2022' -A x64 `
  "-DCMAKE_TOOLCHAIN_FILE=$env:CG_VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  "-DVCPKG_INSTALLED_DIR=$env:CG_VCPKG_INSTALLED" `
  -DVCPKG_TARGET_TRIPLET=x64-windows -DVCPKG_HOST_TRIPLET=x64-windows `
  -DVCPKG_MANIFEST_INSTALL=OFF '-DCMAKE_CXX_FLAGS_INIT=/utf-8'
cmake --build build/windows-x64 --config Release --parallel 2
```

首次配置通过FLAGS_INIT明确UTF-8源码字符集，让CMake追加平台默认选项，避免直接覆盖CMAKE_CXX_FLAGS而丢失/EHsc等默认选项。它不等于解决Unicode文件路径。CI会输出CMake缓存中编译器、flags、generator/platform和包配置位置。期望产物build/windows-x64/bin/Release/CGHomework1.exe，只有Actions真实检查成功才标PASS。

### 几何与Unicode状态

Windows geometry signature: **NOT TESTED**。工作流仅核对最终配置文件header及hash，明确不将它称为从Assimp导入网格计算的签名。Model的导入和GPU上传目前耦合，直接把主程序放到无可靠OpenGL的runner上不合适。当前先取得真实编译结果，不在本检查点复制另一套模型处理算法或大规模重构。若下一步需要CPU诊断，必须对应相同flags、顺序、float数据和正式签名，并先在macOS和真实Windows比对；不能绕过校验。
Windows GUI、Unicode路径、事务导出替换/失败恢复均NOT TESTED。预计编译风险包括MSVC安全CRT警告、Assimp API/port补丁、target导出差异；未发生真实Windows编译错误前，不预防性改动稳定图形代码。保持CMake最低3.20，未使用TARGET_RUNTIME_DLLS，DLL发行留到5B-3。

### 本地真实验证

- JSON解析、直接依赖集合、baseline及versions历史条目一致性：PASS，三个版本均真实存在。
- Ruby Psych YAML解析、触发器、permissions、runner、action全SHA检查：PASS。首轮因本机旧Psych没有safe_load_file接口而失败，改用safe_load读取后通过；不是Windows编译错误。
- 官方actionlint 1.7.12（临时目录，下载校验SHA-256 aba9ced2dee8d27fecca3dc7feb1a7f9a52caefa1eb46f3271ea66b6e0e6953f）检查workflow，无错误。没有把该工具加入工程依赖。
- macOS `cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug`、`cmake --build build/debug --parallel`：PASS。
- macOS `cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release`、`cmake --build build/release --parallel`：PASS。新增manifest未改变原Homebrew流程，无新增编译警告；C++/CMake未改，没有重新GUI验收。
- git diff --check：PASS。起止权威hash、15个ID、无ID18及签名不变。
- 未执行完整Windows vcpkg依赖解析/安装、MSVC编译或PowerShell步骤；本地lint通过不替代这些测试。

### 5B-2 准备结束时的历史状态（非当前状态）

CI准备已完成，真实运行NOT RUN；Windows Release compilation: NOT TESTED。5B-2不能在Actions运行前宣称Windows编译通过。等待用户审阅、提交、推送新增manifest/workflow及文档；随后才读取真实Actions日志并做有证据的最小修复。不自动提交/推送、不进入5B-3或5C。


### 首次 Windows CI 与换行修复（2026-10-18）

真实 run：https://github.com/Graham1019/CG-Homework1/actions/runs/39109743836 。依赖安装、CMake configure、MSVC x64 Release 编译及 EXE 生成通过；资源检查在 `Authoritative asset hash mismatch: config/tree_anchors.txt` 失败。源文件/运行副本一致性检查已先通过，故不是 copy_assets 改写文件；CandidateExport 的 C4996 警告不是失败原因。

原仓库没有 .gitattributes。Git blob 与 macOS 锚点均为 1248 字节、16 个 LF、0 个 CRLF，SHA-256 为 faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481。在临时目录用 Git core.autocrlf=true 实际检出同一索引文件，得到 1264 字节、16 个 CRLF，SHA-256 dbdaf86e63212457100272331b8ac338f32f27f88d781abdf21945d07a1176a0，复现了 Windows 自动换行转换导致权威哈希变化的机制。原 run 未输出 Windows 原始字节/哈希，不能将此本地复现冒称为直接读取了原 runner 文件。

新增精确路径属性 text eol=lf，固定锚点 LF，保留文本 diff；GLB 明确 -text。不改锚点、GLB、期望哈希、模型导入或图形代码。CI 在严格校验之前打印 git ls-files --eol、属性及 core.autocrlf，并直接以二进制比较依据输出 Git blob、源文件和运行副本的 SHA-256、大小、CRLF/LF 数量。Git blob 通过 subprocess 二进制捕获，避免 PowerShell 文本重编码。原有所有严格校验保持不变。

换行修复提交前尚待 Windows CI；后续 run 39113639329 已通过 Release 编译和修复后的资源校验。该历史结果不包含后来新增的 CPU 几何诊断；Windows Assimp 实际几何签名、GUI、Unicode 路径及独立发行包仍 NOT TESTED。


## Checkpoint 5B-3A：共享 CPU 几何诊断

开始基线 main / 86ed286b1e3b5443805aa8deb4cb48efc6e29505，工作区干净。
已只读查询 [run 39113639329](https://github.com/Graham1019/CG-Homework1/actions/runs/39113639329) 的实际 jobs：conclusion=success，headSha 与本次基线一致；安装、配置、MSVC Release、资源检查和产物上传均 success。这是 5B-2 结果，不是本次新增诊断结果。

### 设计与行为保持

- ModelGeometry.h 独立定义原 ModelVertex、CpuMesh 及 bounds，不包含 glad/GLFW/OpenGL。索引仍为原 GLuint 实际对应的 unsigned int；Mesh.cpp 静态断言同型、32 位以及 GLsizei/int、GLsizeiptr/ptrdiff_t 对应关系。没有更改浮点精度或索引宽度。
- 从 Model.cpp 提取完整 CPU 导入到 ModelGeometry.cpp：保持原六项 flags、mesh/vertex/face 遍历顺序、UV/法线验证、AABB 运算、过滤策略和材质诊断。Mesh 的尺寸/索引合法性检查提取为共享函数。没有变换、重排或重新归一化导入数据。
- Model 取回 CPU 数据后创建原 Mesh GPU 对象，保留单份 CPU 数组。GPU 所有权和上下文内释放规则未改；每帧绘制、芽几何、日程和树变换未改。不是重新加载或复制多套模型。
- cg_geometry 静态库由共享 importer、原 BudAnchors.cpp、原 CandidateExport.cpp 构成。后两者源码逐字节未变。诊断直接调用正式 geometrySignature/load/evaluate，不另造 FNV 算法，不仅检查 header。
- FNV 输入仍为有序 mesh/vertex/index 数量、交错 position/normal float bit pattern 和索引，沿用原 32 位 word 的低字节优先处理；UV 不参与。期望签名不变。
- 诊断以键值式文本输出版本、路径、统计、bounds、实际/期望签名、锚点 IDs 和状态；异常输出理由及 exit_status=1。正常退出 0。默认运行时资产位于相邻 assets，沿用 canonical(argv[0])，仍要求带路径启动；两个显式测试路径模式完全不解析 argv[0]，支持从异目录经 PATH 调用并传入绝对资源路径。不初始化 GLFW、不创建任何窗口或 GPU 对象。
- CMake 仍为最低 3.20，保留原 copy_assets。两个可执行文件同目录；Windows 多配置目录为 bin/Release。没有引入额外依赖。

### 实际本机构建与结果

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel
./build/debug/bin/CGHomework1GeometryCheck
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
./build/release/bin/CGHomework1GeometryCheck
```

首次 Debug 编译发现提取脚本误将 GLsizeiptr 拼为 intptr（两处）；修正为 std::ptrdiff_t 后构建通过。Debug/Release GUI 与诊断目标均成功，无新增编译警告。
两种配置诊断均 exit=0、Assimp=6.0.5、mesh=1、vertices=28835、indices=120000、triangles=40000。
min=(-0.455033,-3.62802e-09,-0.277227)，max=(0.4618,1.05237,0.260295)，size=(0.916833,1.05237,0.537522)。实际与期望签名均 fb6b52c057cb5717；15 anchors，IDs 1–15。
otool -L 确认诊断的直接依赖为实际 Homebrew GLM、Assimp、系统 z/libc++/libSystem，没有 OpenGL、GLFW 或 GLAD。这只是 CPU 工具无图形上下文的证据，不代表独立发行或无 Homebrew 依赖。

```sh
python3 tests/geometry_check_failures.py build/debug/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
python3 tests/geometry_check_failures.py build/release/bin/CGHomework1GeometryCheck assets/models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb assets/config/tree_anchors.txt
./build/release/bin/CGHomework1
```

Debug/Release 各 14 个 CPU 用例通过：合法输入、缺模型、非法模型、缺配置、非法 schema、非法条目、header 签名不符、mesh 越界、triangle 越界、非法重心权重、数量不符、ID 集合不符、重复 ID、实际导入几何签名不符。失败均有描述性错误且退出 1；合法输入退出 0。最后一项仅修改临时 GLB 中一个位置浮点，真实走同一 Assimp/FNV 路径，不是伪造签名检查。所有畸形输入在 TemporaryDirectory 中，结束清理；原资源保持逐字节一致。
Release GUI 实际启动，日志模型/anchors/15 buds 正常；用户确认天空、草地、树、生长、B 标记和 G/SPACE/R、双击、相机控制无异常；ESC 退出，进程 exit=0。日志另有 macOS IMK/TSM 系统消息，未导致退出错误。没有本次性能基准，不宣称 FPS 改善；每帧算法和上传行为均未改。

### Windows CI 改动与状态

原 MSVC Release build 默认构建新增诊断；在资源验证后、成功产物上传前运行 CGHomework1GeometryCheck.exe，将输出保存 geometry-check.log 并检查原生退出码。PATH 临时加入同一固定 vcpkg 安装的 x64-windows/bin，以提供实际 Assimp 及传递 DLL；打印目录和 DLL 名。加载器的缺 DLL/错误架构/缺入口/初始化失败状态与签名失败分开报告。此搜索设置只为 CPU 测试，不宣称完成 DLL 闭包或打包。保持 actions 原固定 SHA、contents:read 和安装版本，未做 CI 现代化。

当前 actionlint/YAML 语法检查通过；PowerShell 和新增 MSVC 目标未在本机执行。Windows 新 CPU 检查 **NOT TESTED**，检查点整体尚未 PASS。待用户审阅、提交、推送后取得新 run；若实际签名不符，记录版本/统计/签名并 BLOCKED，不更改期望值、不跳过 anchors。

### 数据保护与停止点

起止权威 SHA-256 保持：
- tree_anchors.txt：faabfecc3c1f396b3da19c0835a29ad837703a9c66a183adf1e821d4f3232481。
- GLB：f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728。
15 个 IDs 1–15、无 ID18、header/计算签名 fb6b52c057cb5717。没有改资源、flags、BudAnchors.cpp、main.cpp、动画或 shader。
未开始 5B-3B/3C/3D；未创建发行目录或 ZIP，未提交推送。Windows GUI、Unicode、候选导出、独立 DLL 闭包、macOS 独立发行及干净机器验收仍 NOT TESTED。


### 5B-3A 局部审查修复与复测

仅修改 GeometryCheck.cpp、geometry_check_failures.py、README.md 与本记录。显式两路径模式直接使用资源参数，不再 canonical(argv[0])；默认模式保留原定位方式，不承诺 PATH 裸名称启动。所有 Python 验收判断改为显式 require/异常，包括 GLB 测试前提和源文件保护，python -O 不会删去检查。README 的 5B-2 编译 PASS 与 5B-3A 新 Windows CPU 检查 NOT TESTED 已分开说明；历史 CI 状态明确标注时间范围。

本次真实执行 Debug/Release 的 configure、build、默认 CPU 诊断，全部通过且无新增编译警告。两配置分别执行普通 Python 与 python -O：四组各 18 个用例通过。保留原 14 项，新增默认模式、异目录 PATH 加两个绝对资源路径、两种非法参数数量。所有成功模式逐项核对 Assimp 6.0.5、1 mesh、28835 vertices、120000 indices、40000 triangles、计算签名 fb6b52c057cb5717、15 anchors 和完整 IDs 1–15。

修复前真实复现 PATH 显式参数模式因 canonical 裸 argv[0] 失败；修复后四组中的同一场景均退出 0。缺失模型、缺失配置及非法参数数量均清楚报错、退出 1。另以 /usr/bin/false 作为测试脚本的故意失败输入，普通和 -O 模式均触发 AssertionError 并非零退出，证明验收守卫有效；不涉及伪造模型或修改资源。

完整构建/复测日志保存在本机临时目录 /private/tmp/cg-3a-cleanup-mcotz6se。权威资源保持预期 SHA-256，原导入组件、主程序、签名/求值、shader 和动画本次未修改。新增 Windows CI 尚未提交执行，Windows 几何/GUI/独立发行包仍 NOT TESTED；本次不运行 GUI、不进入 5B-3B。
