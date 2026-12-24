# Uniscope Windows Example

使用 Uniscope PAL + ComplexUI 的 Windows 示例：创建平台和窗口，读取 `data/example.txt`，使用共享的 `../shared/HomeMenu.*` 绘制简约主菜单（`../background.jpg` 等比铺满全屏，“开始游戏”按钮固定在底部居中），支持鼠标点击或 `Enter`/`Space` 确认，按 `Esc`、关闭窗口或使用 `--frames N` 后正常退出并释放资源。

点击/确认“开始游戏”会触发 `GameAction::CreateWorld`，使用默认地图预设（1000×1000 的 `TileSand` 砂块平地）创建 ECS 世界，解析资源包中的 `models/character/kanata/model.json` 并在出生点（地图中心 500, 500 m）生成玩家角色 Kanata，随后切换到世界渲染。玩家实体以 ECS 组件形式挂载在世界中（地图实体 + 1,000,000 个地块实体 + 1 个玩家实体 = 1,000,002 个实体）。

## 游戏结构

```
shared/HomeMenu.*                    主菜单（ComplexUI），“开始游戏” -> GameAction::createWorld()
shared/game/Game.*                   宿主控制器：主菜单 / Playing 状态切换，dispatchAction(CreateWorld)，资源包持有
shared/game/Scene.*                  Scene -> World 结构中的 Scene：持有 World、Camera2D、GameAssetPack 绑定与 Player
shared/game/World.*                  ECS World：实体槽位、稀疏集组件池、系统列表、地图数据
shared/game/ecs/                     Entity（带代际的句柄）、ComponentPool<T>（稀疏集）
shared/game/GameMetric.h             地图棋盘单元标准度量：每格 1.0 m × 1.0 m，基准 64 px/m
shared/game/Tile.*                   Tile 系统：TileDefinition / TileRegistry；内置 TileSand -> sand.png
shared/game/MapPreset.*              地图预设；defaultMapPreset() = 1000×1000 砂块平地
shared/game/WorldInitializationSystem.*  世界初始化系统：按预设生成 1 个地图实体 + 1,000,000 个地块实体
shared/game/TileRenderSystem.*       地块渲染系统：按镜头可见范围裁剪并批渲染 sand.png
shared/game/GameAction.h             游戏 Action 定义（CreateWorld）
shared/game/model/Json.*             轻量通用 JSON 解析器
shared/game/model/CharacterModel.*   角色模型 JSON 格式：formatVersion / texelsPerMeter / defaultState / states(fps, loop, scale, pivot, directional, frames) 解析与校验
shared/game/model/GameAssetPack.*    游戏资源包解析类：根 resources/assets/gamescence，通过 PAL IAssetSource 读取与缓存模型 JSON、校验帧资源存在性
shared/game/live/LiveState.*         LiveState：模型状态机（current state / frame / timer / finished / currentFrameResource）与动画帧计时
shared/game/live/LiveEntity.*        LiveEntity：world/entity/position/facing/liveState，同步 TransformComponent
shared/game/live/Character.*         Character：移动、朝向、idle / walk / run 状态切换（walk 3.0 m/s，run 6.0 m/s，对角归一化，位置限制在地图内）
shared/game/live/Player.*            Player：由 PlayerInput 驱动的可操控角色
shared/game/LiveEntitySystem.*       每帧驱动所有 LiveEntityComponent 更新状态与位置
shared/game/CharacterRenderSystem.*  按模型 texelsPerMeter、state scale 与 pivot 计算矩形，脚底对齐实体位置；朝西水平镜像，朝东/南北保持当前朝向
shared/game/WorldComponents.h        ECS 组件：Transform / Tile / Map / Camera / LiveEntityComponent
```

- 世界坐标以米为单位，原点在地图西南角，`(cellX, cellY)` 格中心为 `(cellX+0.5, cellY+0.5)` 米；地图范围 1000 m × 1000 m。
- 每个格子是一个 ECS 实体，带 `TileComponent`（地块类型 + 棋盘坐标）与 `TransformComponent`（世界坐标）。
- 角色资源位于 `shared/assets/resources/assets/gamescence/`：`models/character/kanata/model.json` 管理 `idle`（待机，1 帧）、`walk`（行走逐帧动画，18 帧 @ 12 fps）、`run`（奔跑逐帧动画，9 帧 @ 15 fps）三个 State 的帧资源映射；帧路径相对资源包根。
- 角色贴图只有朝东（右）的 walk / run 帧；朝西时渲染系统水平翻转精灵，向北 / 向南移动保持角色当前朝向（不改变东西朝向），没有单独朝北 / 朝南的贴图。
- 进入世界后：`WASD`/方向键控制 Kanata 移动（水平输入才会改变东西朝向，垂直输入保持朝向），按住 `Shift` 奔跑，鼠标滚轮缩放镜头（0.25×–4×），镜头平滑跟随玩家并限制在地图边界内，`Esc` 退出。

## 构建

要求：CMake 3.15+、支持 C++17 的编译器（MSVC 或 MinGW），以及 `C:\personal\Uniscope` 源码树。

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=C:/env/msys64/mingw64/bin/gcc.exe `
  -DCMAKE_CXX_COMPILER=C:/env/msys64/mingw64/bin/g++.exe
cmake --build build
```

默认从 `..\..\Uniscope` 查找引擎源码；如引擎在其他位置：

```powershell
cmake -S . -B build -DUNISCOPE2D_SOURCE_DIR=<Uniscope 路径>
```

## 运行

```powershell
.\build\uniscope-example-win.exe
# 自动跑 60 帧后退出（用于验证启动/加载/运行/退出）
.\build\uniscope-example-win.exe --frames 60
```

构建后会把以下内容复制到可执行文件所在目录：`assets/`（包含 `data/example.txt`）、`../background.jpg` → `data/background.jpg`、`../shared/assets/`（字体与许可证）以及 Uniscope 的 `shaders/`。
菜单字体：`NotoSans-Regular.ttf` 与裁剪后的 `SourceHanSansHWSC-VF.ttf`，均按 SIL OFL 1.1 分发，许可证位于 `shared/assets/licenses/`。
退出方式：按 `Esc`、点击窗口关闭按钮，或传入 `--frames N` 达到帧数上限。点击/确认“开始游戏”后日志会依次输出 `action: CreateWorld`、`world created: preset=default ... map=1000x1000 tiles ... ground=TileSand entities=1000002 ...`、`player spawned: model=kanata states=[idle(1 frame@1.0fps), walk(18 frames@12.0fps), run(9 frames@15.0fps)] spawn=(500.0, 500.0)m walkSpeed=3.0m/s runSpeed=6.0m/s` 与 `world render: visible tiles=... drawn tiles=... tile textures=1 characters=1 character textures=1`。

角色渲染截图见 `../docs/screenshots/`：`kanata-idle.png`（待机）、`kanata-walk-east.png`（向东行走）、`kanata-walk-west.png`（向西行走，水平翻转）、`kanata-run-east.png`（按住 Shift 向东奔跑）。
