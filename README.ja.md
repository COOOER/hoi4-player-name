# hoi4-player-name

> 『Hearts of Iron IV』マルチプレイの中国語・日本語・多色プレイヤー名を、ゲーム再起動後も正常に表示します。

[中文](README.md) | [English](README.en.md) | 日本語

軽量な『Hearts of Iron IV』クライアント用 DLL プラグインです。マルチプレイのプレイヤー名をバニラの `settings.txt` の `lastplayer` 項目から引き離し、ゲームディレクトリ内の独立した UTF-8 BOM テキストファイルに保存します。これにより、中国語・日本語・多色のプレイヤー名が再起動時にバニラの文字変換処理で `a??e??` のような文字化けに壊されるのを防ぎます。

## 特徴

- **中国語名の永続化**：ゲーム内でプレイヤー名を変更するとすぐに独立ファイルへ書き込まれ、再起動後も中国語のまま表示されます。
- **多色名に対応**：多色のプレイヤー名に対応し、再起動後も色と名前がそのまま保持され、文字化けしません。
- **ルーム内でも色を維持**：ルーム入室後も、プレイヤー一覧や入室メッセージの色付き名が白文字に化けなくなりました。
- **キャリアプロフィール名の同期**：メインメニューの「キャリアプロフィール」カードとウィンドウ内の名前を、Steam/steam_api64 のペルソナ名（`Noob` など）ではなく、保存したマルチプレイプレイヤー名（色付きを含む）で表示します。`hoi4_player_name.ini` でバニラ表示へ切り替えられます。
- **多言語に対応**：UTF-8 BOM のまま保存します。中国語・日本語のプレイヤー名ともに再起動後も文字化けしないことを実機で確認済みです。
- **改名が即時反映**：マルチプレイ画面で名前を変更したあと、メインメニューへ戻って再度マルチプレイに入っても新しい名前が表示されます。ルームを作成して退出する必要はありません。
- **自動初期化**：初回起動時にデータディレクトリとファイルを自動作成します。デフォルト名は `player` です。
- **バニラ設定との分離**：読み込み時は `settings.txt` の `lastplayer` を無視し、設定保存時もこの項目を書き戻しません。
- **安全な書き込み**：「一時ファイル + アトミック置換」を使い、UTF-8 BOM を保持します。停電やクラッシュ時にも中途半端な名前が残りにくくなります。
- **バージョン検証**：フックを設置する前に各関数の先頭バイト列を検証します。ゲーム更新で一致しなくなった場合は無理にパッチせず、ログに警告を残して警告状態を返します。
- **CRT 不要**：KERNEL32.dll のみをインポートし、追加のランタイムは不要です。
- **状態取得**：`Hoi4Plugin_GetStatus` をエクスポートし、`hoi4-plugin-doctor`（プラグイン状態）から読み取れます。

## 既知の問題

- 同期対象はメインメニューの自分用キャリアプロフィールカードのみです。フレンドのプロフィールを閲覧しても、相手の名前は上書きされません。
- キャリアプロフィールに Steam のペルソナ名が表示される場合は、v1.2.0 以降を使用しているか、ログに `career_view=1 career=1` が記録されているか確認してください。

## インストール

### 前提条件

ゲームのルートディレクトリに、動作する `version.dll` プラグインローダーが必要です（同系列のプラグインを使っている場合は通常すでにあります）。このリポジトリおよびリリースパッケージに `version.dll` は含まれていません。

### 手順

1. [Releases](https://github.com/COOOER/hoi4-player-name/releases) を開き、最新のリリースパッケージをダウンロードします。
2. パッケージ内の `plugins\hoi4_player_name.dll` をゲームの `plugins\` フォルダへ配置します：

```text
<Hearts of Iron IV ゲームディレクトリ>\plugins\hoi4_player_name.dll
```

3. ゲームを起動します。起動オプションの変更は不要です。`version.dll` が自動的にプラグインを読み込みます。
4. 初回起動時に以下が自動生成されます：

```text
<ゲームディレクトリ>\plugins\hoi4_player_name\hoi4_player_name.txt
<ゲームディレクトリ>\plugins\hoi4_player_name\hoi4_player_name.ini
```

プレイヤー名ファイルのデフォルトは `player`、設定ファイルのデフォルトは `career_name=yes` です。

## 使い方

- ゲーム内のマルチプレイ画面でプレイヤー名を変更すると、プラグインが新しい UTF-8 名を直ちに保存します。
- ゲームを終了してから `plugins\hoi4_player_name\hoi4_player_name.txt` を手動編集することもできます。**UTF-8（BOM 付き）** のまま保存すると、次回起動時に反映されます。
- ファイルの本文がそのまま名前になります。余分な改行は入れないでください。読み込み時に前後の空白と BOM は自動的に除去されます。
- 名前は UTF-8 エンコード後で最大 512 バイトまで対応します。超えた部分は完全な UTF-8 文字単位で切り捨てられます。
- デフォルト名に戻すには、`plugins\hoi4_player_name\hoi4_player_name.txt` を削除してゲームを再起動します。`player` で自動再作成されます。

### キャリアプロフィール名の切り替え（hoi4_player_name.ini）

初回起動時に `plugins\hoi4_player_name\hoi4_player_name.ini`（UTF-8 BOM 付き、`;` で始まる行はコメント）が自動生成されます：

```ini
[hoi4_player_name]
career_name=yes
```

- `career_name=yes`（デフォルト）：メインメニューの「キャリアプロフィール」に、保存したマルチプレイプレイヤー名（中国語・日本語・多色名を含む）を同期表示します。
- `career_name=no`：キャリアプロフィールを変更せず、バニラの Steam / `steam_api64` ペルソナ名（例：`Noob`）のままにします。

変更後は**ゲームを再起動**してください。キー名と `yes` / `no` は大文字・小文字を区別しません。`hoi4_player_name.ini` を削除して再起動すると、デフォルトの `yes` で自動再生成されます。

### データファイルの詳細

| 項目 | 場所 / 仕様 |
| --- | --- |
| プレイヤー名ファイル | `plugins\hoi4_player_name\hoi4_player_name.txt` |
| 設定ファイル | `plugins\hoi4_player_name\hoi4_player_name.ini`；`career_name=yes`（デフォルト、マルチ名を同期）または `no`（変更せずバニラの Steam ペルソナ名を維持）、変更後は再起動で反映 |
| ファイルエンコーディング | UTF-8（BOM 付き、`EF BB BF`）。本文はプレイヤー名のみで余分な改行なし |
| デフォルト名 | `player`（ファイルが存在しない・空・空白のみの場合に自動作成） |
| 改名時の保存 | マルチプレイ画面の入力欄が変化した時点で `model+0x1b0`、`app+0x1a0`、名前ファイルへ即時書き込み。マルチプレイプロフィールの書き戻しや設定保存時にも書き込み、`.tmp` + アトミック置換を使用 |
| バニラ `settings.txt` | 中の `lastplayer` を無視し、設定保存時も書き戻しをスキップ |
| 診断ログ | `plugins\hoi4_player_name\hoi4_player_name.log` |
| 状態エクスポート | `Hoi4Plugin_GetStatus`：`0` 正常、`1` 警告、`2` 失敗 |

> 以前に旧パス `plugins\hoi4_player_name.txt` を試した場合は、手動で `plugins\hoi4_player_name\hoi4_player_name.txt` へ移動してください。プラグインはフォルダ内の新しいパスのみを読み書きします。

## 仕組み

バニラの HOI4 はマルチプレイのプレイヤー名を `settings.txt` の `lastplayer` 項目に保存します。この項目は読み書き時に旧来の文字変換処理を通るため、UTF-8 の中国語が疑問符・英字・数字の組み合わせ（例：`a??e??`）に壊れます。

本プラグインは 6 つのフックポイントでこの処理を引き受けます：

1. **起動時の読み込み**：設定トークンのディスパッチ入口が初めて実行されたときにプラグインファイルを読み込み、UTF-8 名をプロセス内のプレイヤー名フィールド `app+0x1a0` へ代入します。`lastplayer` トークンに遭遇した場合はバニラの分岐をスキップします。
2. **ゲーム内での改名**：プレイヤー名 setter で新しい名前をまずプラグインファイルへ書き込み、そのあと元の `std::string::assign` を実行してメモリ内の名前も同期します。
3. **設定保存の前**：プラグインファイルを一度更新し、保存しようとする名前が最新であることを保証します。
4. **設定保存時**：設定文字列 writer で `lastplayer` トークンをスキップし、`settings.txt` へ書き戻さないようにして再び文字化けするのを防ぎます。
5. **画面表示の前**：マルチプレイ画面の OnShow の前に、プラグインに保存された名前をマルチプレイプロフィール `model+0x1b0` へ書き込み、画面を開き直したときに最新の名前が入力欄へ表示されるようにします。
6. **画面更新時**：マルチプレイ画面の毎フレーム更新で `playername` 入力欄のテキストを読み取り、変化したら直ちに `model+0x1b0`、`app+0x1a0`、プラグインファイルへ同期します。

### 対応バージョン

| 項目 | 値 |
| --- | --- |
| ゲームバージョン | 『Hearts of Iron IV』1.20.2.1/develop（Steam） |
| `hoi4.exe` SHA256 | `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe` |
| アーキテクチャ | Windows x64 |
| 依存関係 | ゲームルートの `version.dll` プラグインローダー。DLL のインポートは `KERNEL32.dll` のみ |

> このプラグインは特定バージョンの `hoi4.exe` に依存します。ゲーム更新で関数の先頭バイト列が変わった場合、プラグインはパッチを拒否してログに警告を書き込みます。引き続き使うにはプラグインの更新が必要です。

## よくある質問

### インストール後も名前が文字化けする

1. ゲームディレクトリの `plugins\hoi4_player_name.dll` が存在し、ゲームルートに動作する `version.dll` があることを確認します。
2. `plugins\hoi4_player_name\hoi4_player_name.log` を確認し、次が記録されているか見ます：

```text
hooks dispatch=1 setter=1 save=1 writer=1 show=1 update=1 helper=1 badge=1 arrived=1 career_view=1 career=1 career_name=yes
```

元の 7 項目と新しい `badge` / `arrived` / `career_view` / `career` のすべてが `1` ならフックがすべて正常に設置されています。`error_stage` がある場合は、現在の `hoi4.exe` のバージョンまたは先頭バイト列が一致していません。`career_name` は現在の設定値（`yes` または `no`）です。ログの `view_hits show=... update=... commits=...` で、マルチプレイ画面の表示/更新フックが実際にヒットしているか確認できます。`career_inits` / `career_hits` / `career_patches` は、メインメニューのキャリアプロフィール名フックが動作し保存名を書き戻したか確認できます（`career_name=no` では `career_patches` は `0` のままです）。

3. `hoi4.exe` の全画面最適化が有効になっていないか確認してください。有効だとゲームがゲームルートの `version.dll` を読み込まないことがあります。`hoi4.exe` を右クリック → プロパティ → 互換性 → 「全画面最適化を無効にする」にチェック → OK。
4. `hoi4-plugin-doctor` を使っている場合は、「プラグイン状態」パネルの状態テキストでも確認できます。

### 他のプレイヤーに影響しますか？

このプラグインはローカルのプレイヤー名の永続化のみを担当し、マルチプレイのプロトコルや他のクライアントを変更しません。他のプレイヤーに表示される名前は、マルチプレイロビーと現在のゲームバージョンに依存します。

### プラグインが正常に動作しているか確認するには？

`hoi4_plugin_doctor.dll` がエクスポートされた `Hoi4Plugin_GetStatus` を呼び出します。正常時は次の文字列を返します：

```text
玩家名持久化已启用：改名即时生效并保存在 plugins\hoi4_player_name\hoi4_player_name.txt（UTF-8 BOM），默认名 player
```

### アンインストールするとどうなりますか？

`plugins\hoi4_player_name.dll` を削除すればアンインストールできます。`plugins\hoi4_player_name\` 内の名前ファイルは自動削除されませんので、必要に応じて保持または削除してください。

## ビルド

### CMake を使う場合

CMake ≥ 3.20 が必要で、対象は Windows x64 です。Zig でクロスコンパイルする場合は、先に `zig cc` のラッパースクリプト `zig-cc` を用意します：

```bash
cmake -S . -B build \
  -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER=zig-cc \
  -DCMAKE_C_COMPILER_TARGET=x86_64-windows-gnu \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

成果物は `build/plugins/hoi4_player_name.dll` です。Windows で MSVC を使う場合も CMake を直接実行できます。スクリプトは CRT を無効化し `/utf-8` を有効にしています。

### Zig で直接ビルド（検証済み）

Zig 0.13.0：

```bash
zig cc -target x86_64-windows-gnu -O2 -shared -nostdlib -fno-builtin \
  -fno-stack-protector -Wl,--entry,DllMainCRTStartup \
  -o hoi4_player_name.dll src/hoi4_player_name.c -lkernel32
```

> `src/hoi4_player_name.c` と `hoi4_player_name_code.txt` の内容は同一です。後者はコピーして閲覧しやすいよう、中国語コメント付きのプレーンテキスト版です。

## 検証記録

- **初回起動**：`plugins\hoi4_player_name\` と `hoi4_player_name.txt` を自動作成し、バイト列は `EF BB BF 70 6C 61 79 65 72`（BOM + `player`）。
- **中国語での起動**：ファイルに `海藻怡` を書き込んで再起動すると、プロセス内の `app+0x1a0` に元の UTF-8 バイト列 `E6 B5 B7 E8 97 BB E6 80 A1` が入り、`?` に変換されなくなった。
- **改名の保存**：setter 入口から `海藻怡T` を書き込むと、ファイルが BOM + 対応する UTF-8 バイト列に更新され、プロセス内フィールドも同期。再起動後も新しい名前のまま。
- **バニラ設定のスキップ**：`settings.txt` にあった元の文字化けした `lastplayer` 値が書き戻されなくなった。
- **実機確認（2026-12-23）**：DLL が `plugins\hoi4_player_name\` を自動作成し、ログもそこへ出力。起動時に既存の中国語名を正しく読み込み、`plugins\` 直下に新しい名前ファイルやログを生成しなくなった。
- **即時改名の実機検証（2026-12-23、DLL SHA256 `82f2729f239e60e1029e84d036ff3fed0302e25f54ac9b1f6655a34c1570b603`）**：ログに `dispatch=1 setter=1 save=1 writer=1 show=1 update=1 helper=1` および `view_hits show=1 update=105 commits=3` を確認。マルチプレイ画面で改名後、そのまま「戻る」でメインメニューへ行き、再度マルチプレイに入ると入力欄に新しい名前が表示され、中国語名も再起動後に正常のまま。
- **多色名・日本語の検証**：多色プレイヤー名と日本語プレイヤー名を保存してゲームを再起動したところ、色と日本語の文字がともに正常に保持され、文字化けしなかった。
- **設定切り替えの実機検証（2026-12-24、v1.4.1 DLL SHA256 `b98f695f1d088cda2407056c0b01fc400397e6200ef408fe1080b600d188bbeb`）**：旧設定を削除して起動すると UTF-8 BOM 付きの `hoi4_player_name.ini`（`[hoi4_player_name]` + `career_name=yes`）が自動生成され、ログは `career_name=yes`・`career_patches=1`。`career_name=no` の分岐は v1.4.0 の実機で検証済み（`career_name=no`・`career_patches=0`、バニラの Steam ペルソナ名 `Noob`）。v1.4.1 は設定ファイル名のみの変更です。

## 技術詳細（開発者向け）

<details>
<summary>フックポイントとビルドの補足を表示</summary>

以下の RVA は `hoi4.exe` SHA256 `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe` 専用です：

| RVA | 役割 |
| --- | --- |
| `0x211d00` | 設定トークンのディスパッチ入口：初回呼び出し時にプレイヤー名ファイルを読み込み/作成して `app+0x1a0` へ代入。`lastplayer` トークン（`0x280e`）では元の分岐をスキップ |
| `0x2132c0` | プレイヤー名 setter：新しい UTF-8 名をプラグインファイルへ保存してから `std::string::assign` を実行 |
| `0x213630` | 設定保存コールバック：保存前にプラグインファイルを一度更新 |
| `0x254fec0` | 設定文字列 writer：トークン `0x280e` をスキップし、`settings.txt` へ書き込まない |
| `0x1d7d2f0` | マルチプレイ画面 OnShow：表示前にプラグイン保存名を `model+0x1b0` へ書き込み、入力欄に最新名を表示 |
| `0x1d7d5b0` | マルチプレイ画面の更新：`playername` 入力欄のテキストを読み、変化時に `model+0x1b0`、`app+0x1a0`、プラグインファイルへ即時反映 |
| `0x1908320` | プレイヤー入室処理：ネットワーク層で `0x11` 色コードが剥がされた場合に完全な色付き名を復元 |
| `0x1c4e740` | ルーム内プレイヤー欄バッジ更新：名前の色を復元し、白文字表示を防ぐフォールバック |
| `0x1f783d0` | キャリアプロフィール画面の構築：メインメニューの呼び出し元（戻りアドレス `0x1d63ca2`）のインスタンスのみ記録し、フレンド画面は変更しない |
| `0x1f79c70` | キャリアプロフィールヘッダー更新：`view+0x7a40` を保存済みマルチプレイ名（色付き）へ置換。steam_api64 に依存しない |

- ImageBase は ASLR で変動するため、プラグインは `GetModuleHandleW(NULL)` + RVA で関数を特定します。
- `playername` 入力欄のテキスト読み取りには `0x1d7c560` を使用し（入口バイト列も検証）、一時文字列はゲーム自身の解放関数で回収します。
- 各フック設置前にターゲット関数の入口バイト列を検証し、失敗時はジャンプを書き込みません。
- フックは 14 バイトの間接ジャンプ（`FF 25 00000000` + 64 ビットアドレス）を使い、残りは `NOP` で埋めます。
- ログは UTF-8 BOM で保存し、起動ごとに最新結果で上書きします。

</details>

## ディレクトリ構成

```text
hoi4-player-name/
├─ src/hoi4_player_name.c        # プラグインソース（CRT なし、KERNEL32 のみ）
├─ release/plugins/hoi4_player_name.dll  # ビルド成果物
├─ hoi4_player_name_code.txt     # コメント付きソースのプレーンテキスト版
├─ CMakeLists.txt                # CMake ビルド設定
├─ LICENSE                       # MIT ライセンス
├─ README.en.md                  # 英語ドキュメント
├─ README.ja.md                  # 日本語ドキュメント
└─ README.md                     # 中国語ドキュメント
```

## 更新履歴

### v1.4.1

- 設定ファイル名を `config.ini` から DLL と同じ名前の `plugins\hoi4_player_name\hoi4_player_name.ini` に変更しました。旧 `config.ini` は読み込まれないため、アップグレード後は削除できます。
- 設定形式は変更ありません：`[hoi4_player_name]` セクション、`career_name=yes|no`（デフォルト `yes`）。
- 実機確認済み：旧設定を削除して初回起動すると UTF-8 BOM 付きの `hoi4_player_name.ini` が自動生成され、ログは `career_name=yes`・`career_patches=1` でした。

### v1.4.0

- 設定ファイルを `config.txt` から標準 INI 形式の `plugins\hoi4_player_name\config.ini`（`[hoi4_player_name]` セクション）へ変更しました。旧 `config.txt` は読み込まれないため、アップグレード後は削除できます。
- キャリアプロフィール名の切り替えを `career_name=yes|no` に変更しました。デフォルトの `yes` は保存済みマルチプレイ名を同期し、`no` は変更せずバニラの Steam ペルソナ名を維持します。
- ログ項目を `career_mode=multiplayer|vanilla` から `career_name=yes|no` に変更しました。
- 実機で `config.ini` の自動生成、デフォルト `yes` の同期、`no` で `Noob` 表示に戻ることを確認しました。

### v1.3.0

- 設定ファイル `plugins\hoi4_player_name\config.txt` を追加し、`career_name=multiplayer`（デフォルト、キャリアプロフィールが保存済みマルチプレイ名に追従）と `career_name=vanilla`（バニラの Steam ペルソナ名を維持）を切り替えられるようにしました。
- 設定ファイルが無い場合は初回起動時に中国語説明付きの UTF-8 BOM デフォルト設定を自動生成します。変更後はゲームの再起動で反映されます。
- ログに `career_mode=multiplayer|vanilla` を追加しました。`vanilla` モードではメインメニューのキャリアプロフィール名を変更しません（`career_patches=0`）。
- 実機でデフォルト生成、multiplayer モードの同期、vanilla モードで `Noob` 表示に戻ることを確認しました。

### v1.2.0

- メインメニューの「キャリアプロフィール」名同期を追加：Hook `0x1f783d0` でメインメニューのキャリアプロフィール画面インスタンスを記録し、Hook `0x1f79c70` でヘッダー更新前に `view+0x7a40` の Steam ペルソナ名を保存済みマルチプレイ名へ置き換えます（中国語・日本語・多色名に対応）。
- 変更対象はメインメニューの自分用キャリアプロフィールのみで、フレンドのプロフィールは上書きしません。
- ログに `career_view` / `career` フック状態と `career_inits` / `career_main` / `career_hits` / `career_patches` カウンターを追加しました。
- 実機確認済み：『Hearts of Iron IV』1.20.2.1 のメインメニューでキャリアプロフィールを開くと、名前が Steam ペルソナ名 `Noob` から保存済みの色付き名に変わりました。

### v1.1.1

- マルチプレイメニューで色付きだった名前が、ルーム入室後にプレイヤー一覧で白文字になる問題を修正しました。
- Hook `0x1908320`（プレイヤー入室処理）と `0x1c4e740`（プレイヤー欄バッジ更新）を追加し、ロビー/ネットワーク層で `0x11` 色コードが剥がされた場合に完全な色付き名を復元します。
- ログに `badge` / `arrived` Hook 状態と `badge_hits` / `arrived_hits` カウンターを追加しました。

### v1.1.0

- マルチプレイ画面での改名即時反映を追加：フック `0x1d7d2f0`（OnShow）と `0x1d7d5b0`（更新）で `playername` 入力欄の変化を読み取り、`model+0x1b0`、`app+0x1a0`、プラグインファイルへ即時書き込み。
- 改名後にメインメニューへ戻って再度マルチプレイに入っても新しい名前が表示され、ルーム作成・退出が不要に。
- ログに `show` / `update` / `helper` フック状態と `view_hits` のヒット・コミット回数を追加。
- v1.0.0 のすべての挙動を維持：UTF-8 BOM 名前ファイル、デフォルト名 `player`、`settings.txt` の `lastplayer` 読み書きスキップ、フック入口検証、状態エクスポート。

### v1.0.0

- 初回公開版：中国語プレイヤー名の永続化、デフォルト名 `player` の自動作成、改名時の即時保存、`settings.txt` の `lastplayer` 読み書きスキップ、フック入口検証、状態エクスポート。

## ライセンス

[MIT License](LICENSE) © 2026 COOOER（海藻怡）

> 本プロジェクトはサードパーティのコミュニティプラグインであり、Paradox Interactive とは関係ありません。使用前にセーブデータと設定ファイルのバックアップを推奨します。ゲーム更新や他のプラグインとの競合で問題が起きた場合は、まず `plugins\hoi4_player_name\hoi4_player_name.log` でフック状態を確認してください。