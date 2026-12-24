# hoi4-player-name

> Keeps Chinese, Japanese, and multi-color player names in *Hearts of Iron IV* multiplayer intact after restarting the game.

[中文](README.md) | English | [日本語](README.ja.md)

A lightweight client-side DLL plugin for *Hearts of Iron IV*. It takes over the multiplayer player name from the vanilla `lastplayer` field in `settings.txt` and stores it in a separate UTF-8 BOM text file under the game directory. This prevents Chinese, Japanese, and multi-color player names from being corrupted into garbled text such as `a??e??` by the vanilla character conversion flow after a restart.

## Highlights

- **Chinese name persistence**: Changes made in-game are written to a standalone file immediately, so Chinese names remain intact after restarting the game.
- **Multi-color name support**: Supports multi-color player names; colors and text are preserved normally after restarting, without garbling.
- **Color preserved in rooms**: Entering a room no longer turns the colored name white in the player list or arrival message.
- **Career profile name sync**: The name on the main-menu Career Profile card and profile window now uses the saved multiplayer name (with colors), instead of the Steam/steam_api64 persona name such as `Noob`; this can be switched back to vanilla in `hoi4_player_name.ini`.
- **Multilingual support**: Stored as-is in UTF-8 BOM. Chinese and Japanese player names have both been tested and remain intact after restart.
- **Instant rename effect**: After changing the player name on the multiplayer page, returning to the main menu and entering multiplayer again shows the new name immediately, without creating and leaving a room.
- **Automatic initialization**: Creates the data directory and file on first launch; the default player name is `player`.
- **Isolation from vanilla settings**: Ignores `lastplayer` in `settings.txt` when reading, and no longer writes that field when saving settings.
- **Safe writes**: Uses a temporary file plus atomic replacement and preserves the UTF-8 BOM, minimizing the chance of a half-written name after a power loss or crash.
- **Version verification**: Checks target function prologues byte by byte before installing hooks. If a game update changes them, the plugin refuses to patch, logs a warning, and returns a warning status.
- **No CRT dependency**: Imports only KERNEL32.dll and requires no additional runtime.
- **Status query**: Exports `Hoi4Plugin_GetStatus`, which can be read by `hoi4-plugin-doctor` (plugin status).

## Known Issues

- Name sync applies to the local Career Profile card in the main menu; viewing a friend's profile never overwrites their name.
- If the Career Profile still shows the Steam persona name, make sure you are using v1.2.0 or newer and check that the log contains `career_view=1 career=1`.

## Installation

### Prerequisites

The game root directory must already have a working `version.dll` plugin loader (usually present if you use other plugins from the same family). This repository and its release packages do not include `version.dll`.

### Steps

1. Open [Releases](https://github.com/COOOER/hoi4-player-name/releases) and download the latest package.
2. Place `plugins\hoi4_player_name.dll` from the package under the game's `plugins\` directory:

```text
<Hearts of Iron IV game directory>\plugins\hoi4_player_name.dll
```

3. Launch the game. No launch options are required; `version.dll` loads the plugin automatically.
4. On first launch, the following file is created automatically:

```text
<game directory>\plugins\hoi4_player_name\hoi4_player_name.txt
<game directory>\plugins\hoi4_player_name\hoi4_player_name.ini
```

The player name file defaults to `player`; the config file defaults to `career_name=yes`.

## Usage

- Change your player name on the multiplayer screen in-game, and the plugin immediately saves the new UTF-8 name.
- You can also close the game and manually edit `plugins\hoi4_player_name\hoi4_player_name.txt`. Keep **UTF-8 with BOM** encoding; the change takes effect on next launch.
- The file body is the name itself. Do not add extra line breaks; the plugin trims leading/trailing whitespace and BOM when reading.
- Names can be up to 512 bytes after UTF-8 encoding; anything longer is truncated at a complete UTF-8 character boundary.
- To restore the default name, delete `plugins\hoi4_player_name\hoi4_player_name.txt` and restart the game. It will be recreated with `player`.

### Career Profile Name Switch (hoi4_player_name.ini)

On first launch the plugin creates `plugins\hoi4_player_name\hoi4_player_name.ini` (UTF-8 with BOM; lines starting with `;` are comments):

```ini
[hoi4_player_name]
career_name=yes
```

- `career_name=yes` (default): the main-menu Career Profile syncs with the saved multiplayer player name, including Chinese, Japanese, and multi-color names.
- `career_name=no`: leaves the Career Profile untouched and keeps the vanilla Steam / `steam_api64` persona name (for example `Noob`).

**Restart the game** after editing. Keys and `yes` / `no` values are case-insensitive. Deleting `hoi4_player_name.ini` and restarting recreates it with the default `yes`.

### Data File Details

| Item | Location / Rule |
| --- | --- |
| Player name file | `plugins\hoi4_player_name\hoi4_player_name.txt` |
| Config file | `plugins\hoi4_player_name\hoi4_player_name.ini`; `career_name=yes` (default, sync multiplayer name) or `no` (leave vanilla Steam persona name); restart to apply |
| File encoding | UTF-8 with BOM (`EF BB BF`); body is the player name with no extra line break |
| Default name | `player` (created automatically if the file is missing, empty, or whitespace-only) |
| Rename save | When the multiplayer name field changes, immediately writes `model+0x1b0`, `app+0x1a0`, and the name file; also saved when the multiplayer profile is written back or settings are saved, using `.tmp` + atomic replacement |
| Vanilla `settings.txt` | Ignores its `lastplayer` field and skips writing it when saving settings |
| Diagnostic log | `plugins\hoi4_player_name\hoi4_player_name.log` |
| Status export | `Hoi4Plugin_GetStatus`: `0` normal, `1` warning, `2` failure |

> If you previously tested the old path `plugins\hoi4_player_name.txt`, move the file manually to `plugins\hoi4_player_name\hoi4_player_name.txt`. The plugin only reads and writes the new path inside the folder.

## How It Works

Vanilla HOI4 stores the multiplayer player name in the `lastplayer` entry of `settings.txt`. When that field is read and written, it passes through the legacy character conversion logic, which corrupts UTF-8 Chinese into question marks, letters, and numbers (for example `a??e??`).

This plugin takes over the flow through 6 hook points:

1. **Startup read**: On the first execution of the settings token dispatch entry, reads the plugin file and assigns the UTF-8 name to the in-process player name field `app+0x1a0`; skips the vanilla branch when the `lastplayer` token is encountered.
2. **In-game rename**: In the player name setter, writes the new name to the plugin file first, then executes the original `std::string::assign` so the in-memory name stays in sync.
3. **Before saving settings**: Refreshes the plugin file once so the name about to be saved is up to date.
4. **When saving settings**: Skips the `lastplayer` token in the settings string writer, so the field is no longer written to `settings.txt` and cannot become garbled again.
5. **Before showing the page**: Before the multiplayer page's OnShow, writes the plugin-saved name to the multiplayer profile `model+0x1b0`, so the input box shows the latest name when the page is reopened.
6. **During page update**: Every frame on the multiplayer page, reads the `playername` input text and, when it changes, immediately syncs `model+0x1b0`, `app+0x1a0`, and the plugin file.

### Supported Version

| Item | Value |
| --- | --- |
| Game version | *Hearts of Iron IV* 1.20.2.1/develop (Steam) |
| `hoi4.exe` SHA256 | `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe` |
| Architecture | Windows x64 |
| Dependencies | Game-root `version.dll` plugin loader; the DLL imports only `KERNEL32.dll` |

> This plugin depends on a specific `hoi4.exe` version. If a game update changes function prologues, the plugin refuses to patch and writes a warning to the log; update the plugin to continue using it.

## FAQ

### The name is still garbled after installation?

1. Confirm that `<game directory>\plugins\hoi4_player_name.dll` exists and that a working `version.dll` is present in the game root.
2. Check `plugins\hoi4_player_name\hoi4_player_name.log` and confirm:

```text
hooks dispatch=1 setter=1 save=1 writer=1 show=1 update=1 helper=1 badge=1 arrived=1 career_view=1 career=1 career_name=yes
```

The original seven values plus the new `badge`, `arrived`, `career_view`, and `career` values must all be `1` for every hook to be installed. If there is an `error_stage`, the current `hoi4.exe` version or function prologue does not match. `career_name` reports the current config value (`yes` or `no`). The log's `view_hits show=... update=... commits=...` counters confirm that the multiplayer page show/update hooks are hit; `career_inits`, `career_hits`, and `career_patches` confirm that the Career Profile name hook has run and written the saved name (`career_patches` stays `0` when `career_name=no`).

3. Check whether fullscreen optimizations are enabled for `hoi4.exe`; if so, the game may not load `version.dll` from the game root. Right-click `hoi4.exe` → Properties → Compatibility → check "Disable fullscreen optimizations" → OK.
4. If you use `hoi4-plugin-doctor`, you can also check the status text in its "Plugin Status" panel.

### Does it affect other players?

The plugin only handles local player-name persistence. It does not modify the multiplayer protocol or other clients. How your name appears to other players still depends on the multiplayer lobby and the current game version.

### How do I check whether the plugin is working?

`hoi4_plugin_doctor.dll` calls the exported `Hoi4Plugin_GetStatus`. When working normally, it returns:

```text
玩家名持久化已启用：改名即时生效并保存在 plugins\hoi4_player_name\hoi4_player_name.txt（UTF-8 BOM），默认名 player
```

### What happens if I uninstall it?

Delete `plugins\hoi4_player_name.dll` to uninstall. The name file in `plugins\hoi4_player_name\` is not removed automatically; keep or delete it as you like.

## Building

### With CMake

Requires CMake ≥ 3.20 and targets Windows x64. When cross-compiling with Zig, first prepare a `zig-cc` wrapper script:

```bash
cmake -S . -B build \
  -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER=zig-cc \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The output is `build/plugins/hoi4_player_name.dll`. On Windows with MSVC, you can also run CMake directly; the script disables the CRT and enables `/utf-8`.

### Direct build with Zig (verified)

Zig 0.13.0:

```bash
zig cc -target x86_64-windows-gnu -O2 -shared -nostdlib -fno-builtin \
  -fno-stack-protector -Wl,--entry,DllMainCRTStartup \
  -o hoi4_player_name.dll src/hoi4_player_name.c -lkernel32
```

> `src/hoi4_player_name.c` and `hoi4_player_name_code.txt` have identical content. The latter is a plain-text copy with Chinese comments for easy copying and viewing.

## Verification Record

- **First launch**: Automatically creates `plugins\hoi4_player_name\` and `hoi4_player_name.txt` with bytes `EF BB BF 70 6C 61 79 65 72` (BOM + `player`).
- **Chinese startup**: After writing `海藻怡` to the file and restarting, the in-process `app+0x1a0` contains the original UTF-8 bytes `E6 B5 B7 E8 97 BB E6 80 A1`, no longer converted to `?`.
- **Rename save**: Writing `海藻怡T` through the setter entry updates the file to BOM + the corresponding UTF-8 bytes and updates the in-process field; it remains the new name after restart.
- **Vanilla settings skipped**: The original garbled `lastplayer` value in `settings.txt` is no longer written back.
- **Real-game confirmation (2026-12-23)**: The DLL automatically creates `plugins\hoi4_player_name\`, writes logs there, loads the existing Chinese name correctly at startup, and no longer creates a new name file or log directly under `plugins\`.
- **Instant rename real-game test (2026-12-23, DLL SHA256 `82f2729f239e60e1029e84d036ff3fed0302e25f54ac9b1f6655a34c1570b603`)**: Log shows `dispatch=1 setter=1 save=1 writer=1 show=1 update=1 helper=1` and `view_hits show=1 update=105 commits=3`; after renaming on the multiplayer page and clicking Back to the main menu, then reopening multiplayer, the input box shows the new name, and the Chinese name remains intact after restart.
- **Multi-color and Japanese verification**: Multi-color and Japanese player names were tested in-game; after saving and restarting, both the colors and Japanese text remain intact without garbling.
- **Config switch real-game test (2026-12-24, v1.4.1 DLL SHA256 `b98f695f1d088cda2407056c0b01fc400397e6200ef408fe1080b600d188bbeb`)**: With the old config removed, launch generated an UTF-8 BOM `hoi4_player_name.ini` containing `[hoi4_player_name]` and `career_name=yes`; the log showed `career_name=yes` and `career_patches=1`. The `career_name=no` branch was verified in-game on v1.4.0 (`career_name=no`, `career_patches=0`, vanilla Steam persona `Noob`); v1.4.1 only renames the config file.

## Technical Details (Developers)

<details>
<summary>Expand for hook points and build notes</summary>

The following RVAs apply only to `hoi4.exe` SHA256 `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe`:

| RVA | Purpose |
| --- | --- |
| `0x211d00` | Settings token dispatch entry: on first call, reads/creates the player name file and assigns it to `app+0x1a0`; skips the original branch for the `lastplayer` token (`0x280e`) |
| `0x2132c0` | Player name setter: saves the new UTF-8 name to the plugin file, then executes `std::string::assign` |
| `0x213630` | Save-settings callback: refreshes the plugin file once before saving |
| `0x254fec0` | Settings string writer: skips token `0x280e`, so it is no longer written to `settings.txt` |
| `0x1d7d2f0` | Multiplayer page OnShow: writes the plugin-saved name to `model+0x1b0` before showing, ensuring the input box shows the latest name |
| `0x1d7d5b0` | Multiplayer page update: reads the `playername` input text and immediately commits changes to `model+0x1b0`, `app+0x1a0`, and the plugin file |
| `0x1908320` | Player-arrived handler: restores the full colored name if the network layer stripped `0x11` color codes |
| `0x1c4e740` | In-room player entry badge update: restores the name color as a fallback so text is not rendered white |
| `0x1f783d0` | Career profile view constructor: records only the main-menu instance (caller return address `0x1d63ca2`), leaving friend profiles untouched |
| `0x1f79c70` | Career profile header update: replaces `view+0x7a40` with the saved multiplayer name (with colors), independent of steam_api64 |

- ImageBase changes with ASLR; the plugin locates functions via `GetModuleHandleW(NULL)` + RVA.
- Reads the `playername` input text via `0x1d7c560` (prologue bytes also verified) and frees temporary strings with the game's own deallocation function.
- Before installing each hook, verifies the target function's prologue bytes; if verification fails, no jump is written.
- Hooks use a 14-byte indirect jump (`FF 25 00000000` + 64-bit address), with remaining bytes filled with `NOP`.
- Logs are UTF-8 with BOM and overwritten on each launch with the latest result.

</details>

## Repository Structure

```text
hoi4-player-name/
├─ src/hoi4_player_name.c        # Plugin source (no CRT, only KERNEL32)
├─ release/plugins/hoi4_player_name.dll  # Build artifact
├─ hoi4_player_name_code.txt     # Plain-text copy of the commented source
├─ CMakeLists.txt                # CMake build configuration
├─ LICENSE                       # MIT License
├─ README.en.md                  # English documentation
├─ README.ja.md                  # Japanese documentation
└─ README.md                     # Chinese documentation
```

## Changelog

### v1.4.1

- Renamed the config file from `config.ini` to `plugins\hoi4_player_name\hoi4_player_name.ini`, matching the DLL name; the old `config.ini` is no longer read and can be deleted after upgrading.
- The format is unchanged: `[hoi4_player_name]` section with `career_name=yes|no` (default `yes`).
- Verified in-game: after removing the old config, first launch generated a UTF-8 BOM `hoi4_player_name.ini`, and the log showed `career_name=yes` and `career_patches=1`.

### v1.4.0

- Changed the config file from `config.txt` to the standard INI file `plugins\hoi4_player_name\config.ini` with a `[hoi4_player_name]` section; the old `config.txt` is no longer read and can be deleted after upgrading.
- Changed the Career Profile switch to `career_name=yes|no`: default `yes` syncs the saved multiplayer player name; `no` leaves it untouched and keeps the vanilla Steam persona name.
- Changed the log field from `career_mode=multiplayer|vanilla` to `career_name=yes|no`.
- Verified in-game: automatic `config.ini` generation, default `yes` sync, and `no` restoring `Noob`.

### v1.3.0

- Added `plugins\hoi4_player_name\config.txt` with `career_name=multiplayer` (default, Career Profile follows the saved multiplayer name) or `career_name=vanilla` (keep the vanilla Steam persona name).
- When the config file is missing, a documented default UTF-8 BOM config is generated on first launch; restart the game after editing.
- Added `career_mode=multiplayer|vanilla` to the log; `vanilla` mode leaves the main-menu Career Profile name untouched (`career_patches=0`).
- Verified in-game: default generation, multiplayer-mode sync, and vanilla mode restoring `Noob`.

### v1.2.0

- Added main-menu Career Profile name sync: hook `0x1f783d0` records the main-menu Career Profile view instance, and hook `0x1f79c70` replaces the Steam persona name at `view+0x7a40` with the saved multiplayer name before the header text is refreshed, supporting Chinese, Japanese, and multi-color names.
- Only the local main-menu Career Profile instance is modified; friend profiles are left untouched.
- Added `career_view` / `career` hook status plus `career_inits`, `career_main`, `career_hits`, and `career_patches` counters to the log.
- Verified in-game on Hearts of Iron IV 1.20.2.1: opening Career Profile in the main menu changed the name from the Steam persona `Noob` to the saved colored name.

### v1.1.1

- Fixed colored names becoming white in the in-room player list after entering a room from the multiplayer menu.
- Added hooks `0x1908320` (player-arrived handler) and `0x1c4e740` (profile badge update) to restore the full colored name after the lobby/network layer strips `0x11` color codes.
- Added `badge` / `arrived` hook status and `badge_hits` / `arrived_hits` counters to the log.

### v1.1.0

- Added instant rename on the multiplayer page: hooks `0x1d7d2f0` (OnShow) and `0x1d7d5b0` (update) read changes in the `playername` input box and immediately write `model+0x1b0`, `app+0x1a0`, and the plugin file.
- Returning to the main menu and re-entering multiplayer after renaming now shows the new name, without creating and leaving a room.
- Added `show` / `update` / `helper` hook status and `view_hits` hit/commit counters to the log.
- Retains all v1.0.0 behavior: UTF-8 BOM name file, default name `player`, skipping `lastplayer` reads/writes in `settings.txt`, hook prologue verification, and status export.

### v1.0.0

- First public release: Chinese player-name persistence, automatic creation of default name `player`, immediate save on rename, skipping `lastplayer` reads/writes in `settings.txt`, hook prologue verification, and status export.

## License

[MIT License](LICENSE) © 2026 COOOER (海藻怡)

> This is a third-party community plugin and is not affiliated with Paradox Interactive. Back up your saves and settings before use. If issues occur after a game update or due to a conflict with another plugin, first check the hook status in `plugins\hoi4_player_name\hoi4_player_name.log`.