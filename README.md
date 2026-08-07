# KOZOS H8/3069F Flash Writer

Copyright(C) 2011-2012 Shinichiro Nakamura  

このプロジェクトは、[KOZOS H8/3069F Flash Writer](https://cubeatsystems.com/kz_h8write/)を修正および拡張したものです。  
kz_h8writeにも不具合があるため、それらを修正・拡張しています。  

KOZOS H8/3069F Flash WriterはKOZOS本を楽しむためにH8/3069Fを手にしたけど、  
有名なh8writeでは書き込みに失敗するという方のために作られたフラッシュライタです。  

## ファイル構成

| ファイル | 説明 |
|---|---|
| Makefile | メイクファイル |
| README.md | このファイル |
| kz_h8write.c | 本体用ソースコード |
| kz_h8write.h | 本体用ヘッダファイル |
| mot.c | motファイル読み込みモジュールの実装 |
| mot.h | motファイル読み込みモジュールのインターフェース |
| motdump.c | motファイルダンププログラムの実装 |
| serial_linux.c | シリアルポートライブラリの実装(Linux) |
| serial_windows.c | シリアルポートライブラリの実装(Windows) |
| serial.h | シリアルポートライブラリのインターフェース |

## 使い方

```
kz_h8write [オプション...] <MOTファイル> <シリアルポート>
```

### オプション一覧

| オプション | 引数 | デフォルト | 説明 |
|---|---|---|---|
| `-3` | CPUモデル（例: `3069`） | `3069` | ターゲットCPUモデルを指定 |
| `-f`, `-F` | 周波数 [MHz] | `20` | ターゲットCPUクロック周波数（20 または 25） |
| `-b`, `-B` | ボーレート [bps] | `19200` | シリアル通信速度（9600 / 19200 / 38400） |
| `-y`, `-Y` | なし | 無効 | 書き込み後にベリファイ（データ整合性検証）を実行 |
| `-d`, `-D` | なし | 無効 | デバッグ出力を有効化 |
| `-v`, `-V` | なし | — | バージョン情報を表示 |
| `-h`, `-H` | なし | — | ヘルプメッセージを表示 |

### 位置引数

| 引数 | 説明 |
|---|---|
| `<MOTファイル>` | 書き込み対象のMotorola S-recordファイル |
| `<シリアルポート>` | 接続先シリアルデバイス名（Linux: `/dev/ttyUSB0` 等、Windows: `COM5` 等） |

### コマンド例

```bash
# 基本的な書き込み (Linux)
kz_h8write -3069 -f20 kzload.mot /dev/ttyUSB0

# 基本的な書き込み (Windows)
kz_h8write -3069 -f20 kzload.mot COM5

# ベリファイ付き書き込み
kz_h8write -3069 -f20 -y kzload.mot /dev/ttyUSB0

# 高速ボーレート(38400bps)で書き込み
kz_h8write -3069 -f20 -b38400 kzload.mot /dev/ttyUSB0

# 25MHzボード + ベリファイ + デバッグ出力
kz_h8write -3069 -f25 -y -d kzload.mot /dev/ttyUSB0
```

書き込みに成功した場合、実行表示の最後に`Complete.`と表示されます。

## バージョン

### 2011/05/26 Version 0.0.1
- 初版

### 2011/05/28 Version 0.0.2
- メモリ消去コマンドに対する応答処理の不具合を修正。
- 異常終了時にシェルに返すコードが正常時と区別できない不具合を修正。
- 24ビットアドレスモード、32ビットアドレスモードの処理不具合を修正。
- シリアルポートをクローズして終了するように修正。
- メモリ消去時、書き込み時に進捗を示す表示を追加。

### 2011/05/31 Version 0.0.3
- Windowsに対応。
- バージョン番号を表示を追加。
- シリアルボーレート合わせ込みシーケンスに再試行処理を追加。
- 付属プログラムmotdumpの表示処理のマイナーバグを修正。

### 2012/04/30 Version 0.1.0
- 引数の指定方法を書籍で使っている範囲でh8writeと互換性をとるようにした。
- 書籍では、-3069、-f20、MOTファイル名、シリアルデバイスが指定されている。

### 2012/12/18 Version 0.2.0
- 書き込み対象motファイルサイズに依存して起きるバグを修正した。

### 2012/12/19 Version 0.2.1
- バージョン番号の更新漏れを修正した。
- 書き込み最終アドレス計算のバグを修正した。

### 2026/03/12 Version 0.2.2
- MOTファイルパーサー(mot.c)およびメイン処理(kz_h8write.c)、シリアルポート制御(serial_linux.c)に存在する不具合を修正。
  - mot.c: `get_hex_num()`呼び出し時の括弧位置の誤りを修正 (113行目, 130行目)
    - 修正前: `get_hex_num(txt[n] * 0x01)` — 文字のASCII値に対して乗算してからget_hex_numに渡していた
    - 修正後: `get_hex_num(txt[n]) * 0x01` — get_hex_numで16進変換した結果に対して乗算する
  - mot.c: 標準入力(stdin)からの読み込み時に`fclose(stdin)`を呼び出していた問題を修正
    - 標準入力の場合はクローズしないように条件分岐を追加
  - kz_h8write.c: `strcpy`/`strcat`によるバッファオーバーフローの潜在的リスクを
    `snprintf`に置き換えて安全性を向上 (optparse_callback, main関数)
  - serial_linux.c: devfileのNULLチェックを追加し、`strcpy`を`snprintf`に置き換え

### 2026/03/14 Version 0.3.0
- 複数の不具合修正およびセキュリティ強化を実施。
  - mot.c: `get_hex_num()`の戻り値を`unsigned int`から`int`に変更し、呼び出し側でエラーチェックを追加。不正な16進文字を含むMOTファイルを検出可能に
  - mot.c: `parse_record()`内で`datlen`の上限チェックを追加し、`buf[]`のバッファオーバーフローを防止
  - kz_h8write.c: `mot_callback()`にアドレス境界チェックを追加。不正なMOTファイルによる`memory_image[]`のバッファオーバーフローを防止
  - motdump.c: `cb_data()`に同様のアドレス境界チェックを追加
  - kz_h8write.c: `select_device()`内で`write_request()`の戻り値チェックを追加
  - serial_linux.c: `serial_close()`にNULLチェックを追加
  - serial_linux.c: `serial_open()`内で`tcgetattr()`失敗時にfdをクローズするよう修正（リソースリーク対策）
  - serial_linux.c: `serial_read_with_timeout()`で`poll()`/`read()`のEINTRリトライ処理を追加
  - serial_windows.c: `serial_close()`にNULLチェックを追加
  - serial_windows.c: `strcpy`/`strcat`を`snprintf`に置き換えてバッファオーバーフローを防止
  - serial_windows.c: `GetCommState`/`SetCommState`失敗時に`CloseHandle`を追加（リソースリーク対策）
  - optparse.c: `"-"`のみの引数に対する文字列長チェックを追加
  - 機能拡張を実施。
  - 書き込みベリファイ機能を追加（`-y`オプション）。書き込み後にデバイス側でフラッシュ内容との比較を行い、データ整合性を検証
  - ボーレート指定オプションを追加（`-b`オプション、9600/19200/38400対応、デフォルト19200）。高速書き込みが可能に
  - プログレス表示を改善。パーセンテージおよびブロック数（例: `Programming: 75% (6/8 blocks)`）をリアルタイム表示
  - エラーメッセージを詳細化。全エラー出力に原因説明を付加（例: `Select device failed: Device code mismatch (code=0x08)`）
  - MOTファイル読み込み時のバイト数表示、シリアルポートオープン時のポート名表示を追加

### 2026/08/07 Version 0.3.1
- H8/3069Fハードウェアマニュアル（Rev.2.0）に準拠した仕様違反の修正を実施。
  - kz_h8write.c: ベリファイ機能を0x51（存在しないコマンド）から0x52（メモリリード）方式に再実装。デバイスから読み出したデータとローカルイメージを比較する正しいベリファイに変更
  - kz_h8write.c: オートボーレート検出を常に9600bpsで実行するよう変更（表18.8準拠）。`-b38400`指定時も9600で接続後に0x3Fコマンドで切替
  - kz_h8write.c: `select_bitrate()`成功後にホスト側シリアルポートをターゲットボーレートに再設定する処理を追加（`serial_set_baud()`）
  - kz_h8write.c: `read_response()`にバッファサイズ上限チェックを追加
  - kz_h8write.c: `mot_callback()`の境界チェックを64ビット演算に変更し、整数オーバーフローによる境界チェックバイパスを防止
  - kz_h8write.c: `select_clockmode()`/`select_bitrate()`の`write_request()`戻り値チェックを追加
  - kz_h8write.c: 各エラー発生時にデバイス側エラーコードをログ出力するよう改善
  - kz_h8write.c: `com_getc()`の戻り値を`int`型で受けるよう修正し、タイムアウト(EOF)と0xFF応答の区別を可能に
  - kz_h8write.c: 空のMOTファイル（データなし）を入力チェックでエラーにするよう修正
  - serial.h: `serial_set_baud()`プロトタイプ宣言を追加
  - serial_linux.c: `serial_set_baud()`を実装。ボーレート設定をヘルパー関数に集約し、`cfsetispeed`/`cfsetospeed`に正しいB定数を渡すよう修正
  - serial_linux.c: `O_NDELAY`でオープン後、ブロッキングモードに復帰する処理を追加
  - serial_linux.c: `serial_read()`/`serial_read_with_timeout()`で`read()==0`（デバイス切断）をエラーとして検出するよう修正
  - serial_windows.c: `serial_set_baud()`を実装
  - motdump.c: `cb_data()`の境界チェックを同様に64ビット演算に変更

## 謝辞

- **やまちゅうさん** — Version 0.0.1でおきる問題について詳細なレポートを頂きました。
- **蔵花たけしさん** — Version 0.1.0でおきる問題について詳細なレポートを頂きました。
