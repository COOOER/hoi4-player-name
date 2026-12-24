# hoi4-player-name

> 让《钢铁雄心4》多人游戏里的中文、日文及多颜色玩家名，重启游戏后依然正常显示。

中文 | [English](README.en.md) | [日本語](README.ja.md)

一个轻量的《钢铁雄心4》客户端 DLL 插件。它把联机玩家名从原版 `settings.txt` 的 `lastplayer` 字段接管出来，改为保存在游戏目录下的独立 UTF-8 BOM 文本文件中，避免中文、日文及多颜色玩家名在重启游戏后被原版的字符转换流程破坏成 `a??e??` 之类的乱码。

## 功能亮点

- **中文名持久化**：游戏内修改玩家名后立即写入独立文件，重启游戏继续显示中文。
- **多颜色名支持**：支持多颜色玩家名，重启游戏后颜色与名字正常保留，不会乱码。
- **房间内颜色保持**：进入房间后，玩家列表与到达消息中的彩色玩家名不再被网络层去色成白字。
- **生涯档案名字同步**：主菜单“生涯档案”卡片与档案窗口中的名字改为显示多人联机保存的玩家名（含颜色），不再显示 Steam/steam_api64 提供的昵称（如 `Noob`）；可在 `hoi4_player_name.ini` 中切换回原版显示。
- **多语言支持**：以 UTF-8 BOM 原样保存，实测中文、日文玩家名重启后均不会乱码。
- **改名即时生效**：多人联机页面修改玩家名后，直接返回主菜单再进入多人联机页面也会显示新名字，无需创建房间再退出。
- **自动初始化**：首次启动自动创建数据目录和文件，默认玩家名为 `player`。
- **原版设置隔离**：读取时忽略 `settings.txt` 的 `lastplayer`，保存设置时也不再回写该字段。
- **安全写入**：使用“临时文件 + 原子替换”，并保留 UTF-8 BOM，断电或崩溃时尽量不留下半截名字。
- **版本校验**：安装 Hook 前逐字节检查函数入口；游戏更新导致入口不匹配时不会强行打补丁，只记录日志并返回警告。
- **无 CRT 依赖**：仅导入 KERNEL32.dll，不需要额外运行库。
- **状态可查询**：导出 `Hoi4Plugin_GetStatus`，可被 `hoi4-plugin-doctor`（插件状态）读取。

## 已知问题
- 生涯档案只同步主菜单本机档案卡片的名字；查看好友档案时不会覆盖对方名字。
- 如果生涯档案仍显示 Steam 昵称，请确认使用的是 v1.2.0 或更新版本，并检查日志中的 `career_view=1 career=1`。

## 安装

### 前置条件

游戏根目录需要已有可用的 `version.dll` 插件加载器（正在使用同系列插件时通常已经具备）。本仓库和发行包不包含 `version.dll`。

### 安装步骤

1. 打开 [Releases](https://github.com/COOOER/hoi4-player-name/releases) 下载最新发行包。
2. 将压缩包内的 `plugins\hoi4_player_name.dll` 放到游戏目录的 `plugins\` 下：

```text
<Hearts of Iron IV 游戏目录>\plugins\hoi4_player_name.dll
```

3. 启动游戏即可，无需修改启动项。`version.dll` 会自动加载该插件。
4. 首次启动后会自动生成：

```text
<游戏目录>\plugins\hoi4_player_name\hoi4_player_name.txt
<游戏目录>\plugins\hoi4_player_name\hoi4_player_name.ini
```

玩家名文件默认内容为 `player`；配置文件默认 `career_name=yes`。

## 使用说明

- 在游戏的多人游戏界面修改玩家名，插件会立即保存新的 UTF-8 名字。
- 也可以关闭游戏后手动编辑 `plugins\hoi4_player_name\hoi4_player_name.txt`，保留 **UTF-8 带 BOM** 编码，下次启动生效。
- 玩家名文件正文就是名字本身，不要添加多余换行；插件读取时会自动清理首尾空白和 BOM。
- 名字最长支持 512 字节（UTF-8 编码后），超出部分会按完整 UTF-8 字符截断。
- 想恢复默认名字：删除 `plugins\hoi4_player_name\hoi4_player_name.txt`，重启游戏，会自动重新生成 `player`。

### 生涯档案名字开关（hoi4_player_name.ini）

首次启动会自动生成 `plugins\hoi4_player_name\hoi4_player_name.ini`（UTF-8 带 BOM，`;` 开头为注释）：

```ini
[hoi4_player_name]
career_name=yes
```

- `career_name=yes`（默认）：主菜单“生涯档案”同步显示多人联机保存的玩家名，支持中文、日文与多颜色。
- `career_name=no`：不修改生涯档案，保持原版显示 Steam / `steam_api64` 昵称（例如 `Noob`）。

修改后需要**重启游戏**生效；键名和 `yes` / `no` 不区分大小写。删除 `hoi4_player_name.ini` 后重启会自动重新生成并恢复默认的 `yes`。

### 数据文件说明

| 项目 | 位置 / 规则 |
| --- | --- |
| 玩家名文件 | `plugins\hoi4_player_name\hoi4_player_name.txt` |
| 配置文件 | `plugins\hoi4_player_name\hoi4_player_name.ini`；`career_name=yes`（默认，同步多人联机名）或 `no`（不修改，保持原版 Steam 昵称），修改后重启生效 |
| 文件编码 | UTF-8 带 BOM（`EF BB BF`），正文为玩家名，无多余换行 |
| 默认名字 | `player`（文件不存在、为空或只有空白时自动创建） |
| 改名保存 | 多人联机页面输入框变化时立即写入 `model+0x1b0`、`app+0x1a0` 和名字文件；联机资料写回 / 保存设置时也会写入，使用 `.tmp` + 原子替换 |
| 原版 `settings.txt` | 忽略其中的 `lastplayer`；保存设置时跳过写回 |
| 自检日志 | `plugins\hoi4_player_name\hoi4_player_name.log` |
| 状态接口 | `Hoi4Plugin_GetStatus`：`0` 正常、`1` 警告、`2` 失败 |

> 如果你之前测试过旧版路径 `plugins\hoi4_player_name.txt`，请手动把文件移动到 `plugins\hoi4_player_name\hoi4_player_name.txt`。插件只读写文件夹内的新路径。

## 工作原理

HOI4 原版会把联机玩家名保存在 `settings.txt` 的 `lastplayer` 项。该字段在读写时会经过旧的字符转换逻辑，UTF-8 中文会被破坏成问号、字母和数字拼接的乱码（例如 `a??e??`）。

本插件通过 6 个 Hook 点接管这一流程：

1. **启动读取**：在设置 token 分派入口首次执行时，读取插件文件并把 UTF-8 名字赋给进程内玩家名字段 `app+0x1a0`；遇到 `lastplayer` token 时跳过原版分支。
2. **游戏内改名**：在玩家名 setter 中先把新名字写入插件文件，再执行原来的 `std::string::assign`，保证内存中的名字同步更新。
3. **保存设置前**：刷新一次插件文件，确保待保存的名字是最新的。
4. **保存设置时**：在设置字符串 writer 中跳过 `lastplayer` token，不再向 `settings.txt` 写入该字段，避免再次产生乱码。
5. **页面显示前**：在多人联机页面 OnShow 前把插件保存的名字写入多人资料 `model+0x1b0`，保证重新进入页面时输入框回显最新名字。
6. **页面更新时**：在多人联机页面每帧更新时读取 `playername` 输入框文本，变化后立即同步 `model+0x1b0`、`app+0x1a0` 和插件文件。

### 适用版本

| 项目 | 值 |
| --- | --- |
| 游戏版本 | 《钢铁雄心4》1.20.2.1/develop（Steam） |
| `hoi4.exe` SHA256 | `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe` |
| 架构 | Windows x64 |
| 依赖 | 游戏根目录 `version.dll` 插件加载器；DLL 仅导入 `KERNEL32.dll` |

> 该插件依赖 `hoi4.exe` 的具体版本。游戏更新后若函数入口字节不匹配，插件会拒绝打补丁并写入警告日志，需要更新插件版本后才能继续使用。

## 常见问题

### 安装后名字还是乱码？

1. 确认游戏目录 `plugins\hoi4_player_name.dll` 存在，且游戏根目录有可用的 `version.dll`。
2. 查看 `plugins\hoi4_player_name\hoi4_player_name.log`，确认：

```text
hooks dispatch=1 setter=1 save=1 writer=1 show=1 update=1 helper=1 badge=1 arrived=1 career_view=1 career=1 career_name=yes
```

原有七项以及新增的 `badge`、`arrived`、`career_view`、`career` 都是 `1` 才表示 Hook 全部安装成功；如果有 `error_stage`，说明当前 `hoi4.exe` 版本不匹配或入口字节不一致。`career_name` 显示当前配置值（`yes` 或 `no`）。日志中的 `view_hits show=... update=... commits=...` 可用来确认多人联机页面显示/更新 Hook 已经实际命中；`career_inits` / `career_hits` / `career_patches` 用于确认主菜单生涯档案名字 Hook 已经命中并写回保存名（`career_name=no` 时 `career_patches` 保持 `0`）。

3. 检查 `hoi4.exe` 是否启用了全屏优化；启用后游戏可能不读取游戏根目录的 `version.dll`。请右键 `hoi4.exe` → 属性 → 兼容性 → 勾选“禁用全屏优化” → 确定。
4. 如果正在使用 `hoi4-plugin-doctor`，也可以直接查看“插件状态”面板中的状态文字。

### 会影响其他玩家吗？

插件只负责本机玩家名的持久化，不会修改联机协议或他人客户端。你显示给其他玩家的名字仍由游戏联机大厅和当前游戏版本决定。

### 怎么查看插件是否正常运行？

`hoi4_plugin_doctor.dll` 会调用本插件导出的 `Hoi4Plugin_GetStatus`，正常时返回：

```text
玩家名持久化已启用：改名即时生效并保存在 plugins\hoi4_player_name\hoi4_player_name.txt（UTF-8 BOM），默认名 player
```

### 卸载会怎样？

删除 `plugins\hoi4_player_name.dll` 即可卸载。`plugins\hoi4_player_name\` 里的名字文件不会自动删除，可自行保留或删除。

## 构建

### 使用 CMake

要求 CMake ≥ 3.20，目标为 Windows x64。使用 Zig 交叉编译时，先准备 `zig cc` 包装脚本 `zig-cc`：

```bash
cmake -S . -B build \
  -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER=zig-cc \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

产物位于 `build/plugins/hoi4_player_name.dll`。Windows 上使用 MSVC 时也可直接运行 CMake，脚本已关闭 CRT 并启用 `/utf-8`。

### 使用 Zig 直接编译（已验证）

Zig 0.13.0：

```bash
zig cc -target x86_64-windows-gnu -O2 -shared -nostdlib -fno-builtin \
  -fno-stack-protector -Wl,--entry,DllMainCRTStartup \
  -o hoi4_player_name.dll src/hoi4_player_name.c -lkernel32
```

> `src/hoi4_player_name.c` 与 `hoi4_player_name_code.txt` 内容相同；后者是方便直接复制查看的纯文本版本，带中文注释。

## 验证记录

- **首次启动**：自动创建 `plugins\hoi4_player_name\` 和 `hoi4_player_name.txt`，字节为 `EF BB BF 70 6C 61 79 65 72`（BOM + `player`）。
- **中文启动**：文档写入 `海藻怡` 后重启，进程内 `app+0x1a0` 得到原始 UTF-8 `E6 B5 B7 E8 97 BB E6 80 A1`，未再被转换成 `?`。
- **改名保存**：通过 setter 入口写入 `海藻怡T`，文档变为 BOM + 对应 UTF-8，进程内字段同步更新；重启后仍为新名字。
- **原版设置跳过**：`settings.txt` 中原来的 `lastplayer` 乱码值不再回写。
- **实机确认（2026-12-23）**：DLL 自动创建 `plugins\hoi4_player_name\`，日志写入其中；启动时正确加载已有中文名，`plugins\` 根目录不再生成新的名字文件或日志。
- **即时改名实机验证（2026-12-23，DLL SHA256 `82f2729f239e60e1029e84d036ff3fed0302e25f54ac9b1f6655a34c1570b603`）**：日志显示 `dispatch=1 setter=1 save=1 writer=1 show=1 update=1 helper=1` 且 `view_hits show=1 update=105 commits=3`；在多人联机页面改名后直接点“返回”回主菜单，再进入多人联机页面，输入框显示新名字，中文名字重启后仍正常。
- **多颜色名与日文验证**：实测多颜色玩家名与日文玩家名保存后重启游戏，颜色、日文文字均正常保留，不会变成乱码。
- **配置开关实机验证（2026-12-24，v1.4.1 DLL SHA256 `b98f695f1d088cda2407056c0b01fc400397e6200ef408fe1080b600d188bbeb`）**：删除旧配置后启动会自动生成 UTF-8 BOM 的 `hoi4_player_name.ini`，内容为 `[hoi4_player_name]` + `career_name=yes`，日志显示 `career_name=yes` 且 `career_patches=1`。`career_name=no` 分支已在 v1.4.0 实机验证（`career_name=no`、`career_patches=0`，原版 Steam 昵称 `Noob`），v1.4.1 仅更改配置文件名。

## 技术细节（开发者）

<details>
<summary>展开查看 Hook 点与构建说明</summary>

以下 RVA 仅适用于 `hoi4.exe` SHA256 `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe`：

| RVA | 作用 |
| --- | --- |
| `0x211d00` | 设置 token 分派入口：首次调用读取/创建玩家名文件并赋给 `app+0x1a0`；遇到 `lastplayer` token（`0x280e`）直接跳过原分支 |
| `0x2132c0` | 玩家名 setter：保存新的 UTF-8 名字到插件文件，再执行 `std::string::assign` |
| `0x213630` | 保存设置回调：保存前刷新一次插件文件 |
| `0x254fec0` | 设置字符串 writer：遇到 token `0x280e` 直接跳过，不再写入 `settings.txt` |
| `0x1d7d2f0` | 多人联机页面 OnShow：显示前把插件保存的名字写入 `model+0x1b0`，保证输入框回显最新名字 |
| `0x1d7d5b0` | 多人联机页面更新：读取 `playername` 输入框文本，变化时立即提交到 `model+0x1b0`、`app+0x1a0` 和插件文件 |
| `0x1908320` | 房间玩家到达处理：若网络传入的名字与保存名一致但颜色码被剥离，则恢复完整彩色名字 |
| `0x1c4e740` | 房间玩家条目徽章更新：兜底恢复玩家名颜色，避免条目文本以默认白字渲染 |
| `0x1f783d0` | 生涯档案视图构造：仅记录主菜单调用方（返回地址 `0x1d63ca2`）创建的视图，区分好友档案 |
| `0x1f79c70` | 生涯档案头部更新：把主菜单档案的名字字段 `view+0x7a40` 替换为插件保存的多人联机名（含颜色），不依赖 steam_api64 |

- ImageBase 随 ASLR 变化，插件通过 `GetModuleHandleW(NULL)` + RVA 定位。
- 读取 `playername` 输入框文本使用 `0x1d7c560`（入口字节同样校验），临时字符串按游戏自身释放函数回收。
- 每个 Hook 安装前都用入口字节序列校验目标函数，校验失败时不会写入跳转。
- 入口跳转使用 14 字节间接跳转（`FF 25 00000000` + 64 位地址），其余字节填 `NOP`。
- 写日志采用 UTF-8 带 BOM；每次启动覆盖保存最近一次结果。

</details>

## 目录结构

```text
hoi4-player-name/
├─ src/hoi4_player_name.c        # 插件源码（无 CRT，仅依赖 KERNEL32）
├─ release/plugins/hoi4_player_name.dll  # 编译产物
├─ hoi4_player_name_code.txt     # 带注释源码的纯文本副本
├─ CMakeLists.txt                # CMake 构建配置
├─ LICENSE                       # MIT 许可证
├─ README.en.md                 # 英文说明
├─ README.ja.md                 # 日文说明
└─ README.md
```

## 更新日志

### v1.4.1

- 配置文件名由 `config.ini` 改为与 DLL 同名的 `plugins\hoi4_player_name\hoi4_player_name.ini`；旧的 `config.ini` 不再读取，升级后可删除。
- 配置格式保持不变：`[hoi4_player_name]` 段，`career_name=yes|no`（默认 `yes`）。
- 已实机验证：删除旧配置后首次启动自动生成 UTF-8 BOM 的 `hoi4_player_name.ini`，日志显示 `career_name=yes` 且 `career_patches=1`。

### v1.4.0

- 配置文件由 `config.txt` 改为标准 INI 文件 `plugins\hoi4_player_name\config.ini`，使用 `[hoi4_player_name]` 段；旧 `config.txt` 不再读取，升级后可删除。
- 生涯档案名字开关改为 `career_name=yes|no`：默认 `yes` 同步多人联机保存的玩家名，`no` 不修改、保持原版 Steam 昵称。
- 日志字段由 `career_mode=multiplayer|vanilla` 改为 `career_name=yes|no`。
- 已实机验证 `config.ini` 自动生成、默认 `yes` 同步以及 `no` 恢复显示 `Noob`。

### v1.3.0

- 新增配置文件 `plugins\hoi4_player_name\config.txt`，可在 `career_name=multiplayer`（默认，生涯档案跟随多人联机保存名）与 `career_name=vanilla`（生涯档案保持原版 Steam 昵称）之间切换。
- 缺少配置文件时首次启动自动生成带中文说明的 UTF-8 BOM 默认配置；修改配置后重启游戏生效。
- 日志增加 `career_mode=multiplayer|vanilla`，`vanilla` 模式下不修改主菜单生涯档案名字（`career_patches=0`）。
- 已实机验证默认生成、multiplayer 模式同步与 vanilla 模式恢复 `Noob` 显示。

### v1.2.0

- 新增主菜单“生涯档案”名字同步：Hook `0x1f783d0` 记录主菜单生涯档案视图实例，Hook `0x1f79c70` 在每次更新头部文本前把 `view+0x7a40` 的 Steam 昵称替换为插件保存的多人联机玩家名，支持中文、日文与多颜色名。
- 仅修改主菜单本机生涯档案实例；查看好友档案时不会覆盖好友名字。
- 日志补充 `career_view` / `career` Hook 状态，以及 `career_inits`、`career_main`、`career_hits`、`career_patches` 计数。
- 已实机验证：在《钢铁雄心4》1.20.2.1 主菜单打开“生涯档案”，名字由 Steam 昵称 `Noob` 变为保存的彩色名字。

### v1.1.1

- 修复多人联机菜单中名字为彩色、进入房间后玩家列表名字变白字的问题。
- 新增 Hook `0x1908320`（玩家到达处理）与 `0x1c4e740`（房间玩家条目徽章更新），在网络层剥离 `0x11` 颜色码后恢复完整彩色名字。
- 日志补充 `badge` / `arrived` Hook 状态，以及 `badge_hits` / `arrived_hits` 命中与恢复计数。

### v1.1.0

- 新增多人联机页面改名即时生效：Hook `0x1d7d2f0`（OnShow）与 `0x1d7d5b0`（更新），读取 `playername` 输入框变化并立即写入 `model+0x1b0`、`app+0x1a0` 与插件文件。
- 改名后直接返回主菜单再进入多人联机页面也会显示新名字，无需创建房间再退出。
- 日志补充 `show` / `update` / `helper` Hook 状态及 `view_hits` 命中、提交计数。
- 保留 v1.0.0 全部行为：UTF-8 BOM 名字文件、默认名 `player`、跳过 `settings.txt` 的 `lastplayer` 读写、Hook 入口校验与状态导出。

### v1.0.0

- 首个公开版本：支持中文玩家名持久化、自动创建默认名字 `player`、改名即时保存、跳过 `settings.txt` 的 `lastplayer` 读写、Hook 入口校验与状态导出。

## 许可证

[MIT License](LICENSE) © 2026 COOOER（海藻怡）

> 本项目为第三方社区插件，与 Paradox Interactive 无关。使用前建议备份存档与设置文件；因游戏版本更新或第三方插件冲突导致的问题，请先在 `plugins\hoi4_player_name\hoi4_player_name.log` 中查看具体 Hook 状态。
