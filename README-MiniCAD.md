# MiniCAD 工具栏接入版

本包是在你上传的 MiniCAD-toolbar.zip 基础上修改的完整源码，压缩包根目录直接包含 CMakeLists.txt 和 src。

## 在你的电脑上使用

1. 关闭正在运行的 MiniCAD，停止 VS 调试。
2. 保留此前的 MiniCAD-toolbar.zip 作为原始文件备份。
3. 将本包内容解压到 D:\CAD\MiniCAD，覆盖同名文件。避免额外套一层 MiniCAD-toolbar-ready 文件夹。
4. 在 VS 打开 D:\CAD\MiniCAD，等待 CMake 重新配置，选择原来的 Qt-Debug 配置。
5. 选择 MiniCAD.exe 启动项，按 F5。

如果你把下载的压缩包保存为 D:\CAD\MiniCAD-toolbar-ready.zip，可在 PowerShell 执行：

```powershell
Expand-Archive -LiteralPath "D:\CAD\MiniCAD-toolbar-ready.zip" -DestinationPath "D:\CAD\MiniCAD" -Force
```

## 当前实现

- 复用 FabriCAD 的 MainToolbar、ToolbarModel、主题、字体和 SVG 图标。
- 分组工具按钮、分组下拉菜单、图案/平面等变体菜单及窄窗口自动折叠。
- 点击 Sketch 切到草图工具栏；点击 Finish Sketch 或按 Esc 返回。
- 草图工具栏中的 L/R/C/T/D 快捷键。
- View 菜单切换深色/浅色主题；Toolbar mode 菜单切换 Part/Assembly 排列。
- 点击工具后，在中央区域和状态栏显示工具名称与命令 ID。

当前是工具栏界面接入：没有接入 OCCT 视口，也没有拉伸、倒角、绘图或文件导入导出等实际建模功能。Sketch/Finish Sketch 切换的是工具栏页面。

## 文件职责

- src/app/MiniCadWindow.h/.cpp：MiniCAD 主窗口、示例命令注册和点击响应。以后接建模功能从这里开始。
- src/app/ToolbarCommands.h：MiniCAD 自己的轻量命令接口；无需 FabriCAD core 目录。
- src/app/MainToolbar.h/.cpp：复用的 FabriCAD 工具栏布局，已改用 MiniCAD 命令接口。
- src/app/ToolbarModel.h/.cpp：工具分组、排序和自动折叠。
- src/app/Icons.h/.cpp：图标加载；已移除对 FabriCAD Feature 类型的依赖。
- src/app/ThemeManager.*、src/theme/、resources/：原有主题、字体和资源。
- CMakeLists.txt：C++20、Qt Widgets/Svg、MOC/RCC、Windows Qt 运行库部署。
- CMakePresets.json：保留上传包中的 Qt 预设文件。

顶层 CMake 显式编译需要的主题源码，不调用 src/theme/CMakeLists.txt 中属于 FabriCAD 的构建函数。

## 构建要求

你的 Qt 路径：D:/programfiles/Qt/6.8.3/msvc2022_64。
要求 Qt >= 6.5，包含 Widgets 和 Svg。若 CMake 报 Qt6Svg 未找到，在 Qt Maintenance Tool 中为 Qt 6.8.3 安装对应的 Qt SVG 组件后重新配置。

Qt VS Tools 已经能生成你的 Qt-Debug 配置，可继续使用。Windows 构建后会在找到 windeployqt 时自动部署 Qt DLL 和插件。

也可以在 VS 的 x64 Native Tools Command Prompt 中手动构建（采用不同的 build 目录）：

```bat
cmake -S D:/CAD/MiniCAD -B D:/CAD/MiniCAD/out/manual-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=D:/programfiles/Qt/6.8.3/msvc2022_64
cmake --build D:/CAD/MiniCAD/out/manual-debug
```

## 验证

2026-12-11 在 Linux、GCC 14.2、Qt 6.8.2 上完成 Debug 编译和 QtTest 无显示器集成测试。测试覆盖资源加载、两种主题、按钮信号到命令执行、草图工具栏切换及快捷键、变体菜单、窄窗口下拉菜单以及 Part/Assembly 排列。

尚未在 Windows/MSVC/Qt 6.8.3 上执行；请在你的 VS 中编译运行确认。

测试默认关闭。需要自行运行时，在具备 Qt Test 的环境中配置 MINICAD_BUILD_TESTS=ON，然后运行 ctest --test-dir <构建目录> --output-on-failure。

## 上游来源与许可证

上游来源为你提供的 FabriCAD 源码，原文件中的 LGPL-2.1-or-later 声明保留。完整许可证位于 licenses/FabriCAD-LICENSE.txt；字体许可证位于 resources/fonts/OFL.txt。

本次适配日期：2026-12-11。MainToolbar、ToolbarModel 和 Icons 的改动是命令接口/依赖适配与显式标准头文件；ThemeManager 和 theme 文件保持上传时的内容。新建 MiniCadWindow、ToolbarCommands 和集成测试。
