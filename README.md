# GTA6Trainer

**English** | [简体中文](README.zh-CN.md)

Standalone native x64 trainer DLL for **Grand Theft Auto VI** (offline story mode, Xbox Series build `1.0.2.1` / PE timestamp `1794606036`) running on PC via [XSEmuLauncher](https://github.com/zortos293/XSEmu) translation runners (`vodka-rdna`, `VODKA`, `larp`, `VIctory`, `darner`, `Clancy`, `jaxe`).

## Highlights
- **Direct XSEmuLauncher Mod Import**: Distributed as a single self-contained DLL (`GTA6Trainer.dll`) inside `GTA6Trainer-XSEmu.zip` with zero external runtime dependencies. XSEmuLauncher automatically classifies it as a **plugin** and deploys it to the active runner's `mods` directory.
- **Zero D3D12 Hook**: Renders via an independent Direct2D/DirectWrite layered overlay window (`UpdateLayeredWindow`), avoiding conflicts with AMD RDNA, FSR 3.1 Frame Generation, HDR, and runner menus (`F10`).
- **Menu Input Isolation**: Hooks `GetAsyncKeyState`, `GetKeyState`, `XInputGetState`, and `SDL_GetGamepadButton` to prevent menu navigation keys from leaking into game controls while open (with a 500 ms watchdog so controls never lock up).
- **Dynamic Native & VM Binding**: Scans the mapped game image's PE `.pdata` exception table for native handlers, detours `PLAYER_PED_ID` with script-thread election, and resolves the runner's TLS slot dynamically at runtime.

## Features

- **Cash** — View, add, remove, fill or clear the active character's wallet. Cash caps at \$20,000. Optional auto-refill triggers below \$15,000. Balance checks exclude bank and stash funds.
- **Player** — Health and vitals, optional health regeneration, invincibility, invisibility, wanted levels 0–6, police and civilian reactions, ragdoll protection and movement speed. Regeneration restores 4% of maximum health every 0.5 seconds after 1.5 seconds without damage. Noclip uses WASD, Space, Ctrl and Shift.
- **Progression** — Five character attributes, criminal profile and relationship points. Attribute percentages and gym training levels are separate.
- **Wardrobe** — Character-specific outfits, individual garments, saved looks and batch restoration. Optional wardrobe updates run after the game accepts the outfit.
- **Weapons** — 130 weapon and tool entries in 16 categories, a tactical loadout, ammo refill for the equipped weapon or all carried weapons, infinite clip and explosive shots. Available items depend on the game build and free weapon slots.
- **Vehicles** — 327 model entries in 15 categories, local and patrol police cars, model streaming, optional driver placement and replacement of the previous empty vehicle. Includes protection, repairs, automatic cleaning, a km/h speedometer, power, boost, seatbelt, upright recovery, engine and door controls.
- **Teleport** — Map waypoints with terrain and collision checks, 12 landmarks, 3 saved positions, forward and vertical jumps. Saved positions retain their exact height. Undo Last Teleport restores the previous position and heading for the active character.
- **World** — Clock presets, time scale, gravity, 33 weather presets, dynamic weather, traffic and pedestrian density, area clearing.
- **Favorites** — Vehicle and weapon categories include saved favorites. Use Right to add an item and Left to remove it. Enter or A spawns the selected item.
- **Settings** — English and Simplified Chinese menus. Regeneration, automatic cleaning and the speedometer are off by default. Settings and logs reside in `%LOCALAPPDATA%\GTA6Trainer\`.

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

## References

- [Kerosene 0.15.0-alpha](https://github.com/ACDevkit/Kerosene/tree/b811081d50ae3c2062f5ef79d50c26043cdca6e1) — gameplay behavior, wallet checks and catalog data. [MIT license and copyright notice](https://github.com/ACDevkit/Kerosene/blob/b811081d50ae3c2062f5ef79d50c26043cdca6e1/LICENSE).
- [ScriptHook VI NativeDB](https://github.com/modpapi/scripthook-vi) — native names and signatures adapted to the local wrappers under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- ViceViewerVI / OpenVI-CE — model names. [Source credits](https://github.com/ACDevkit/Kerosene/blob/b811081d50ae3c2062f5ef79d50c26043cdca6e1/release/THIRD-PARTY.txt).

## Disclaimer
Offline story mode only. Not affiliated with Rockstar Games or Take-Two Interactive.
