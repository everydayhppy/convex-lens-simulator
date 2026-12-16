# 凸透镜成像模拟器

> 初中物理「凸透镜成像规律」交互式探究程序 · Windows 64 位 · Win32/GDI 单文件 C 实现
>
> 在线介绍 / 下载页：https://files.yefield.cc/tools/convex-lens-simulator/

一个可以自由拖动光源、凸透镜和光屏的凸透镜成像模拟器。所有数据按薄透镜公式实时计算，支持三条特殊光线、折射法线、物距/像距尺寸标注，以及光屏离焦模糊效果。

![默认界面](screenshots/preview.png)

## 功能

- **焦距可调**：4–30 cm（底部滑块、输入框、鼠标滚轮指向透镜、+ / - 键）
- **数值输入**：底部输入框直接输入焦距 f、物距 u、像距 v、透镜口径 D，回车生效
- **自由拖动**：光源、透镜、光屏；拖光源顶端可改变物高；拖透镜上下边缘可改变透镜口径 D（1.8–7.5 cm 半径）
- **实时计算**：焦距 f、透镜口径 D、物距 u、像距 v、放大率、物高/像高、像的性质
- **成像规律**：倒立/正立、放大/缩小/等大、实像/虚像，u = f 时不成像
- **光路图**：三条特殊光线可分别开关，带传播方向箭头；虚像用虚线延长线
- **折射法线**：在光线与透镜交点处显示法线、直角标记
- **辅助线**：F/2F 焦点标记、标尺、u/v 尺寸标注
- **光屏预览悬浮窗**：实时显示光屏上的像（清晰 / 模糊 / 像超出光屏 / 虚像不能承接），使用平滑离焦模糊，可拖标题栏移动
- **光屏开关**：底部“光屏：开/关”按钮（安卓版同步）可隐藏/显示光屏；光屏板上不再画投影，成像只在预览窗中显示
- **F 光源 / 箭头可换**：默认 F 形光源，底部按钮或 S 键切换；物、实像、虚像与预览窗同步变化
- **真实离焦**：离焦光斑按透镜口径与离焦量计算，越远越晕、越淡，并向光屏外溢出柔光；拖到像面变清晰
- **窗口缩放 / 全屏**：F11 全屏，Esc 退出
- **复制图像**：按钮或 Ctrl+C，直接粘贴到 Word / 画图 / PPT
- **2× 超采样渲染**：线条和图形边缘更平滑

### 显示法线

![显示法线](screenshots/normal-preview.png)

### 光屏离焦

![离焦效果](screenshots/blur-preview.png)

## 物理模型

薄透镜近轴近似：

    1/f = 1/u + 1/v
    m = |v/u| = |h'/h|

| 物距 u | 像的性质 |
| --- | --- |
| u > 2f | 倒立、缩小、实像 |
| u = 2f | 倒立、等大、实像 |
| f < u < 2f | 倒立、放大、实像 |
| u = f | 不成像（折射光平行射出） |
| u < f | 正立、放大、虚像（光屏不能承接） |

像距 v 为负表示虚像，像与物在透镜同侧。光线在光屏处截止；虚像用虚线延长线表示。

> 说明：法线按薄透镜模型画为垂直于透镜平面的方向（沿主光轴方向）。程序采用近轴近似，适合初中物理学习与探究，不用于专业光学设计。

## 操作

1. 拖动红色光源（F / 箭头）：左右移动改变物距；拖顶端改变物高；S 键或按钮切换形状。
2. 拖动蓝色凸透镜：改变透镜位置，焦距不变；拖透镜上下边缘：改变口径 D。
3. 拖动白色光屏：承接实像，观察清晰、模糊与溢光。
4. 底部滑块 / 滚轮指向透镜：调节焦距；底部输入框可直接输入 f / u / v / 口径 D。
5. 右上角“显示选项”：分别开关三条光线、法线、辅助线，以及“光屏预览浮窗”。
6. 拖动“光屏预览”标题栏可移动悬浮窗；P 键开关预览。
7. 空格：光路图总开关；1/2/3：分别开关三条光线；N：法线；G：辅助线；S：换光源；P：预览。
8. F11：全屏；Esc：退出全屏；R：重置；Ctrl+C：复制图像。

## Android 版

安卓版源码位于 [`android/`](android/)：界面与 Windows 版 v1.4.1 一致（WebView + Canvas 2D），横屏、离线运行。构建与调试见 [android/README.md](android/README.md)。

## 下载

预编译的 Windows 64 位版本见 [Releases](https://github.com/everydayhppy/convex-lens-simulator/releases/latest)。

- 系统要求：Windows 7 / 10 / 11（64 位）
- Windows 7 兼容版：Release 里的 `ConvexLens-v1.4.1-win7.exe`（按 Win7 API 构建，仅依赖系统自带 DLL）
- 无需安装，解压后双击 ConvexLens.exe
- EXE 未签名，若 SmartScreen 提示“已保护你的电脑”，点“更多信息”→“仍要运行”

## 构建

需要 MinGW-w64（Linux 上 sudo apt install mingw-w64，MSYS2 上 pacman -S mingw-w64-x86_64-gcc）。

    ./build.sh

Windows 7 兼容构建：

    ./build-win7.sh

生成 build/ConvexLens.exe。也可以手动执行：

    mkdir -p build
    cd src && x86_64-w64-mingw32-windres app.rc -O coff -o ../build/app_res.o && cd ..
    x86_64-w64-mingw32-gcc -O2 -Wall -Wextra -mwindows -static \
      -finput-charset=UTF-8 -fwide-exec-charset=UTF-16LE \
      -o build/ConvexLens.exe src/main.c build/app_res.o -lgdi32 -luser32 -lm

## 目录结构

    .
    ├── src/
    │   ├── main.c          # 全部逻辑：Win32/GDI 界面、物理计算、交互
    │   ├── app.rc          # 图标资源
    │   └── lens.ico
    ├── screenshots/
    ├── build.sh
    ├── LICENSE
    └── README.md

## 许可证

[MIT](LICENSE) © 2026 yefield
