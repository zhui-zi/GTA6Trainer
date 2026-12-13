# GTA6Trainer

**English** | [简体中文](README.zh-CN.md)

Standalone native x64 trainer DLL for **Grand Theft Auto VI** (offline story mode, Xbox Series build `1.0.2.1` / PE timestamp `1794606036`) running on PC via [XSEmuLauncher](https://github.com/zortos293/XSEmu) translation runners (`vodka-rdna`, `VODKA`, `larp`, `VIctory`, `darner`, `Clancy`, `jaxe`).

## Highlights
- **Direct XSEmuLauncher Mod Import**: Distributed as a single self-contained DLL (`GTA6Trainer.dll`) inside `GTA6Trainer-XSEmu.zip` with zero external runtime dependencies. XSEmuLauncher automatically classifies it as a **plugin** and deploys it to the active runner's `mods` directory.
- **Zero D3D12 Hook**: Renders via an independent Direct2D/DirectWrite layered overlay window (`UpdateLayeredWindow`), avoiding conflicts with AMD RDNA, FSR 3.1 Frame Generation, HDR, and runner menus (`F10`).
- **Menu Input Isolation**: Hooks `GetAsyncKeyState`, `GetKeyState`, `XInputGetState`, and `SDL_GetGamepadButton` to prevent menu navigation keys from leaking into game controls while open (with a 500 ms watchdog so controls never lock up).
- **Dynamic Native & VM Binding**: Scans the mapped game image's PE `.pdata` exception table for native handlers, detours `PLAYER_PED_ID` with script-thread election, and resolves the runner's TLS slot dynamically at runtime.

## Features
- **Cash**: Live carried cash balance readout, one-click story cash refill (`+$250,000` up to carried cap via VM `playercash`), and optional auto-refill when below `$15,000`.
- **Player**: God Mode, Heal & Refill All Vitals, Never Wanted, Clear/Set Wanted Level (0–5), Police Ignore, Everyone Ignore, Invisible, No Ragdoll, Move Speed Multiplier (`1.0x–3.0x`), Noclip (`WASD` + `Space`/`Ctrl` + `Shift`), Gravity Levels (Normal / Low / Moon / Zero).
- **Weapons & Combat**: Infinite Ammo Clip, Explosive Aim Shots, Nearby Peds Flee, Clear Ped Tasks.
- **Vehicle & Spawner**: Non-blocking async vehicle spawner (`VI_CREATE_VEHICLE_ASYNC`) with **9 categories and 143 verified GTA VI models** (Hyper/Super, Sports, Muscle, Off-Road/SUV, Motorbikes, Aircraft, Police/Military, Boats, Classic/Luxury), Auto Warp Into Spawned Vehicle, Vehicle God Mode (no tire burst / no engine fire / no damage), Repair & Clean, Instant Nitro Boost, Engine Power Multiplier (`1x–16x`), Seatbelt, Flip Upright, Force Engine On, Unlock Doors.
- **Teleport**: Safe Waypoint Teleport (collision streaming + ground Z probe), 12 verified Leonida / Vice City landmarks, Forward 15 m, Up 40 m, and 3 persistent custom position slots.
- **World & Time**: Adjust Clock (`±1h` / Morning / Noon / Sunset / Midnight), Pause Clock, 11 verified GTA VI weather presets + Restore Dynamic Weather, Time Scale (`0.25x–2.0x`), No Traffic, No Pedestrians, Clear Nearby Area (100 m).
- **Settings**: Bilingual UI (`简体中文` / `English`), persistent config and logs stored cleanly in `%LOCALAPPDATA%\GTA6Trainer\`.

## Installation (XSEmuLauncher)
1. Download `GTA6Trainer-XSEmu.zip` from [Releases](../../releases/latest) (or build from source).
2. Open **XSEmuLauncher** -> **Mods** and select **Grand Theft Auto VI**.
3. Click **Add ZIP…** and select `GTA6Trainer-XSEmu.zip`.
4. Enable the mod and launch the game with a plugin-capable runner (e.g., `vodka-rdna` or `larp-community-amd`).

## Controls
| Action | Keyboard | Controller |
|---|---|---|
| Toggle Menu | `F5` | `RB + D-Pad Left` |
| Navigate | `↑ / ↓` or `Num 8 / 2` | `D-Pad Up / Down` |
| Adjust Value | `← / →` or `Num 4 / 6` | `D-Pad Left / Right` |
| Confirm / Toggle | `Enter` or `Num 5` | `A` |
| Back / Close | `Backspace` / `Esc` / `Num 0` | `B` |

## Build From Source
Requires MinGW-w64 GCC (`w64devkit` x64) placed under `.toolchain\w64devkit\bin`:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

Outputs:
- `dist/GTA6Trainer.dll`
- `dist/GTA6Trainer-XSEmu.zip` (plugin-ready archive for XSEmuLauncher)

## Disclaimer
Offline story mode only. Not affiliated with Rockstar Games or Take-Two Interactive.
