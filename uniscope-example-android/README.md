# Uniscope Android Example

使用 Uniscope PAL + ComplexUI 的最小 Android NativeActivity 示例：创建平台和窗口（EGL/GLES 3.0），从 APK assets 读取 `data/example.txt`，使用共享的 `../shared/HomeMenu.*` 绘制简约主菜单（`background.jpg` 等比铺满全屏，“开始游戏”按钮固定在底部居中），支持触摸点击，按系统返回键（映射为 `Esc`）或 Activity 销毁时正常退出并释放资源。

## 构建

要求：

- Android SDK（含 platform 34、build-tools 34.0.0、NDK 26.1.10909125、emulator/device）
- JDK 21（例如 `C:\Program Files\Android\openjdk\jdk-21.0.8`）
- CMake 与 Ninja 在 `PATH` 中
- `C:\personal\Uniscope` 源码树

`local.properties` 默认指向 `C:\env\android\sdk`，在其他机器上请修改为实际 SDK 路径。

```powershell
$env:JAVA_HOME = "C:\Program Files\Android\openjdk\jdk-21.0.8"
.\gradlew.bat :app:assembleDebug
```

产物：`app\build\outputs\apk\debug\app-debug.apk`。

Gradle 的 `syncUniscopeExampleAssets` 任务会把 `../background.jpg`、Uniscope 的 `shaders/` 以及 `../shared/assets/`（OFL 字体与许可证）同步到生成的 assets 目录并打入 APK；`assets/data/example.txt` 仍来自 `app/src/main/assets`。

默认从 `..\..\Uniscope` 查找引擎源码；如需覆盖，可在 `app/build.gradle` 的 CMake arguments 中加入 `-DUNISCOPE2D_SOURCE_DIR=<Uniscope 路径>`。

## 运行

```powershell
adb install -r app\build\outputs\apk\debug\app-debug.apk
adb shell am start -n com.uniscope.example/android.app.NativeActivity
# 查看日志（tag: UniscopeExample）
adb logcat -s UniscopeExample
# 正常退出：按返回键（KEYCODE_BACK）
adb shell input keyevent KEYCODE_BACK
```

在模拟器/设备上点击底部“开始游戏”按钮，会触发 `GameAction::CreateWorld`，使用默认地图预设（1000×1000 的 `TileSand` 砂块平地）创建 ECS 世界，解析资源包中的 `models/character/kanata/model.json` 并在出生点（地图中心 500, 500 m）生成玩家角色 Kanata（`LiveEntity -> Character -> Player`，带 `LiveState` 动画状态机），随后渲染并日志依次输出 `action: CreateWorld`、`world created: preset=default ... map=1000x1000 tiles ... ground=TileSand entities=1000002 ...`、`player spawned: model=kanata states=[idle(1 frame@1.0fps), walk(18 frames@12.0fps), run(9 frames@15.0fps)] spawn=(500.0, 500.0)m walkSpeed=3.0m/s runSpeed=6.0m/s` 与 `world render: visible tiles=... drawn tiles=... tile textures=1 characters=1 character textures=1`。

共享的角色代码位于 `../shared/game/live/`、`../shared/game/model/`、`../shared/game/LiveEntitySystem.*` 与 `../shared/game/CharacterRenderSystem.*`，并已加入 `CMakeLists.txt`；Gradle 的 `syncUniscopeExampleAssets` 会把 `../shared/assets/`（含 `resources/assets/gamescence/` 下的 `model.json` 与 Kanata 帧贴图）一并打入 APK。资源通过 PAL `IAssetSource`（APK assets）读取，贴图由 `AssetPaths::resolve` 定位；角色模型 JSON 与桌面版完全一致。角色贴图只有朝东的 walk / run 帧，朝西水平镜像，朝北 / 朝南保持当前朝向；walk 3.0 m/s、run 6.0 m/s。

Activity 声明 `enableOnBackInvokedCallback="false"`，返回键仍走 NativeActivity 的旧输入路径；Uniscope Android PAL 将 `AKEYCODE_BACK` 映射为 `Esc` 并消费，示例检测到 `Esc` 后调用 `IWindow::requestClose()` 结束 Activity。
