# Phong 材质展示台

基于 OpenGL 3.3 的 Phong 光照材质实时展示 Demo，用 ImGui 面板调节材质与光源参数。

技术栈：C++ / OpenGL 3.3 Core / GLFW / GLAD / GLM / stb_image / Dear ImGui

## 功能

- 多光源 Phong 光照：1 个方向光 + 2 个点光源（带距离衰减）
- 6 种预设材质：翡翠、珍珠、铜、黄金、红色塑料、黑色橡胶
- ImGui 控制面板实时调节材质环境光/漫反射/高光、光泽度、光源位置与颜色、自转速度
- sRGB ↔ 线性色彩空间转换，光照在线性空间计算
- 地面木纹贴图、自由相机、立方体自动旋转

## 操作

| 按键 | 功能 |
| --- | --- |
| W / A / S / D | 相机移动 |
| 鼠标移动 | 转动视角（漫游模式） |
| 1 ~ 6 | 切换材质预设 |
| R | 开关自动旋转 |
| Tab | 切换「相机漫游」/「UI 操作」模式 |

启动默认是 UI 模式，鼠标可用，可以直接拖动面板滑块；按 Tab 锁定鼠标进入漫游。

## 构建

需要 CMake 3.10+ 和 Visual Studio 2022（或支持 C++17 的 MSVC）。

```bash
cmake -S . -B build
cmake --build build --config Debug
```

生成的可执行文件在 `bin/Debug/PhongMaterialShowcase.exe`，着色器和资源会在编译时自动复制到同目录，直接运行即可。

也可以直接用 Visual Studio 打开 `build/PhongMaterialShowcase.sln`。

## 目录结构

```
src/main.cpp        主程序：窗口、场景、渲染循环、ImGui 面板
src/shaders/        着色器（materials / light_cube / floor）
src/glad.c          GL 函数加载
src/stb_image.cpp   纹理加载
includes/           glad、GLFW、GLM、stb 及 learnopengl 辅助类
lib/glfw3.lib       GLFW 静态库
imgui/              Dear ImGui 源码
resources/          贴图
cmake/ configuration/   CMake 查找模块与配置模板
```

## 说明

本项目基于 [LearnOpenGL](https://learnopengl.com) 教程代码改写，原代码遵循 CC BY-NC 4.0 协议，仅供学习交流，请勿用于商业用途。
