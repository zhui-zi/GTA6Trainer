# GTA6Trainer

[English](README.md) | **简体中文**

专为 **Grand Theft Auto VI**（离线故事模式，Xbox Series `1.0.2.1` 版本 / PE 时间戳 `1794606036`）PC 兼容层打造的独立原生 x64 修改器插件，支持通过 [XSEmuLauncher](https://github.com/zortos293/XSEmu) 一键直接导入，兼容 `vodka-rdna`、`VODKA`、`larp`、`VIctory`、`darner`、`Clancy`、`jaxe` 等支持插件加载的运行层。

## 核心特性
- **支持 XSEmuLauncher 直接导入**：编译为单个零外部依赖的 `GTA6Trainer.dll`，打包为 `GTA6Trainer-XSEmu.zip`（压缩包内仅包含 DLL 文件），XSEmuLauncher 会自动识别为 **Plugin** 并在启动游戏时部署到当前运行层的 `mods` 目录。
- **独立透明叠层（不 Hook D3D12）**：使用 Direct2D / DirectWrite 透明置顶窗口（`UpdateLayeredWindow`）绘制菜单，完美兼容 AMD RDNA 显卡、FSR 3.1 帧生成、HDR 以及 `vodka-rdna` 自带的 `F10` 菜单。
- **菜单按键隔离**：拦截 `GetAsyncKeyState`、`GetKeyState`、`XInputGetState` 及 `SDL_GetGamepadButton`，打开菜单时屏蔽键盘与手柄导航键透传至游戏（附带 500ms 保险超时，绝不卡键）。
- **免外部 Hook 框架**：内置 PE `.pdata` 原生函数扫描器、MinHook 钩子、脚本线程选举与运行层 TLS 槽位动态探测，无需额外安装 ViceHook。

## 功能列表
- **现金修改**：实时读取随身现金余额、一键补满随身现金（调用游戏故事模式 `playercash` 秘籍，+\$250,000 至随身现金上限）、自动保持满现金（低于 \$15,000 自动补充）。
- **玩家选项**：无敌模式、满血满状态、永不通缉、清除 / 自定义 0–5 星通缉、警察无视、全员无视、隐身模式、防摔倒（防布娃娃）、移动速度倍率（`1.0x–3.0x`）、自由穿墙飞行（`WASD` + `Space`/`Ctrl` + `Shift`）、4 档重力等级（正常 / 低重力 / 月球 / 零重力）。
- **武器与战斗**：无限弹夹（免换弹）、爆炸瞄准射击、周围行人恐慌逃跑、重置玩家动作卡死。
- **载具选项与刷出**：基于 `VI_CREATE_VEHICLE_ASYNC` 的非阻塞异步刷车系统，内置 **9 大分类、143 款已验证 GTA VI 载具**（超级跑车、跑车、肌肉车、越野与 SUV、摩托车、飞行器、警用与军用、快艇与水上、经典与豪华），支持刷出后自动上车、载具无敌（防爆胎/不损/不起火）、一键修复并清洗、瞬时氮气推进、引擎动力倍率（`1x–16x`）、安全带防甩出、翻转回正、强制启动引擎、解锁车门。
- **传送功能**：地图标记点安全传送（自动加载碰撞并探测地面高度）、12 个莱奥尼达 / 罪恶都市预设地标、向前穿墙 15m、向高空传送 40m、3 个可持久化的自定义坐标槽位。
- **世界与时间**：时间调节（±1 小时 / 清晨 / 正午 / 黄昏 / 午夜）、暂停时间流动、11 种天气切换与恢复动态天气、游戏速度倍率（`0.25x–2.0x`）、无车流、无行人、清除附近 100m 区域。
- **系统与设置**：支持中/英文实时切换，配置与日志统一保存在 `%LOCALAPPDATA%\GTA6Trainer\`，不污染游戏目录。

## 安装方式（XSEmuLauncher）
1. 在 [Releases](../../releases/latest) 下载 `GTA6Trainer-XSEmu.zip`（或自行编译）。
2. 打开 **XSEmuLauncher**，进入 **Mods** 页面，顶部选择 **Grand Theft Auto VI**。
3. 点击 **Add ZIP…**，选择 `GTA6Trainer-XSEmu.zip` 并启用。
4. 使用支持插件的运行层（如 `vodka-rdna`、`larp-community-amd`）点击 **Play** 启动游戏即可。

## 操作按键
| 操作 | 键盘 | 手柄 |
|---|---|---|
| 打开 / 隐藏菜单 | `F5` | `RB + 十字键左` |
| 上下选择 | `↑ / ↓` 或小键盘 `8 / 2` | `十字键上 / 下` |
| 调节选项 | `← / →` 或小键盘 `4 / 6` | `十字键左 / 右` |
| 确认 / 开关 | `Enter` 或小键盘 `5` | `A` |
| 返回 / 关闭 | `Backspace` / `Esc` / 小键盘 `0` | `B` |

## 从源码构建
将 MinGW-w64 x64 工具链（`w64devkit`）解压至 `.toolchain\w64devkit\bin` 后运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

构建产物：
- `dist/GTA6Trainer.dll`
- `dist/GTA6Trainer-XSEmu.zip`（可直接导入 XSEmuLauncher 的插件包）

## 免责声明
本项目仅限离线故事模式单机研究与学习使用，与 Rockstar Games 或 Take-Two Interactive 无任何关联。
