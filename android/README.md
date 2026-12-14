# 凸透镜成像模拟器 · Android

v1.3.1 的安卓版：界面和交互与 Windows 版一致，横屏、离线运行。

- app/src/main/assets/index.html + app.js：Canvas 2D 界面（与 Win32 版同一套布局、配色、物理计算）。
- app/src/main/java/cc/yefield/convexlens/MainActivity.java：WebView 壳、沉浸式横屏、保存图像。
- 最低 Android 5.0（API 21），targetSdk 34；不申请联网权限。

## 构建

    ./build.sh

需要项目内 toolchain/（Android build-tools r34、platform android-35、ecj 编译器）和 Java 运行时；这些工具链文件不随仓库提交。
输出：build/ConvexLens-v1.3.1-android.apk（首次构建时自动生成 keystore/convexlens.jks 签名，keystore 不随仓库提交）。

## 调试

浏览器打开 app/src/main/assets/index.html 即可预览。URL 支持 ?u=20、?f=20、?src=arrow、?preview=0、?normal=1 等状态参数，方便截图。
