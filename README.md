# hoi4_player_name.dll

《钢铁雄心4》联机玩家名持久化插件。把玩家名从原版 `settings.txt` 的 `lastplayer` 改存到游戏目录下的：

```
plugins\hoi4_player_name\hoi4_player_name.txt
```

文件夹 `plugins\hoi4_player_name\` 保存名字文档和日志；名字文档为 UTF-8 带 BOM（`EF BB BF`），内容就是玩家名本身，没有多余换行。

## 行为

- `plugins\hoi4_player_name\` 文件夹不存在时自动创建。
- 文档不存在或为空：自动生成 UTF-8 BOM + 默认名 `player`。
- 游戏启动：从 `plugins\hoi4_player_name\hoi4_player_name.txt` 读取名字，覆盖 `app+0x1a0`。
- 游戏内改名（联机资料写回 / 保存设置）：把新的 UTF-8 名字写回该文档，使用临时文件 + 原子替换。
- 原版 `settings.txt` 的 `lastplayer`：读取时忽略，保存设置时跳过写入，不再让中文被原版的 CP1252→ASCII 表转换成 `a??e??a??` 之类乱码。
- 可手动编辑 `plugins\hoi4_player_name\hoi4_player_name.txt`（保留 UTF-8 BOM），下次启动生效。

## 安装

把 `hoi4_player_name.dll` 放进：

```
<Hearts of Iron IV 游戏目录>\plugins\hoi4_player_name.dll
```

当前游戏目录已有的 `version.dll` 会自动加载 `plugins\*.dll`，无需改启动项。

## 已适配版本

- `hoi4.exe` SHA256：`d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe`
- ImageBase 随 ASLR 变化，插件通过 `GetModuleHandleW(NULL)` + RVA 定位。
- 安装 Hook 前会校验函数开头字节；游戏更新导致字节不匹配时不会强行打补丁，会记录到 `plugins\hoi4_player_name\hoi4_player_name.log`，并在 `Hoi4Plugin_GetStatus` 中返回警告。

## Hook 点（RVA）

| RVA | 作用 |
| --- | --- |
| `0x211d00` | 设置 token 分派入口：首次调用时读取/创建玩家名文档并赋给 `app+0x1a0`；遇到 `lastplayer` token (`0x280e`) 直接跳过原分支 |
| `0x2132c0` | 玩家名 setter：先保存新的 UTF-8 名字到插件文档，再执行原来的 `std::string::assign` 行为 |
| `0x213630` | 保存设置回调：保存前刷新一次插件文档 |
| `0x254fec0` | 设置字符串 writer：遇到 token `0x280e` 直接跳过，因此不再向 `settings.txt` 写 `lastplayer` |

## 构建

CMake 构建（Windows/MSVC 或 Zig 交叉编译均可）：

```bash
cmake -B build -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=...
cmake --build build
```

本次实际使用的 Zig 0.13.0 交叉编译命令：

```bash
zig cc -target x86_64-windows-gnu -O2 -shared -nostdlib -fno-builtin \
  -fno-stack-protector -Wl,--entry,DllMainCRTStartup \
  -o hoi4_player_name.dll src/hoi4_player_name.c -lkernel32
```

仅导入 `KERNEL32.dll`，无 CRT 依赖。

## 验证记录

- 首次启动：自动创建 `plugins\hoi4_player_name\` 文件夹和 `plugins\hoi4_player_name\hoi4_player_name.txt`，字节为 `EF BB BF 70 6C 61 79 65 72`（`player`）。
- 中文启动测试：文档写入 `海藻怡` 后重启，读取游戏进程 `app+0x1a0` 得到原始 UTF-8 `E6 B5 B7 E8 97 BB E6 80 A1`，未再被转换成 `?`。
- 改名保存测试：通过 setter 入口写入 `海藻怡T`，文档变为 BOM + 对应 UTF-8，进程内 `app+0x1a0` 同步更新；重启后仍为新名字。
- `settings.txt` 中原来的 `lastplayer="a??e??a??"` 已被跳过写入并移除。
- 实机确认（2026-12-23）：DLL 自动创建 `plugins\hoi4_player_name\`，日志写入其中；旧的 `plugins\hoi4_player_name.txt` 迁入后保留了 `海藻怡`（UTF-8 BOM），启动时正确加载，`plugins\` 根目录不再生成新的名字文件或日志。

## 目录结构

```text
hoi4-player-name/
├─ src/hoi4_player_name.c
├─ release/plugins/hoi4_player_name.dll
├─ hoi4_player_name_code.txt
├─ CMakeLists.txt
├─ LICENSE
└─ README.md
```

## 许可证

MIT License（见 [LICENSE](LICENSE)）。
