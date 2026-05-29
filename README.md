# extract_sfen

最終更新日 / Last updated: 2026-05-29 金曜日

詰将棋データセットの `mate3.sfen` ～ `mate11.sfen` から SFEN を抽出し、クリップボードへコピーしつつ `.sfen` / `.kif` として保存する Windows 用コマンドラインツールです。

## 概要

`extract_sfen.exe` は次の処理を行います。

- `--mate` または `-r` で対象データセットを決定
- 1件または複数件の局面を抽出
- 後手番 (`w`) の局面は先手番 (`b`) に正規化
- 抽出した SFEN をクリップボードへコピー
- 同じ内容を `.sfen` と `.kif` で保存
- `-o` 指定時は保存した `.kif` を `ShogiHome` で開く

## 詰将棋データセットの棋譜数

| ファイル名 | 棋譜数 |
| --- | ---: |
| `mate3.sfen` | 998,404 |
| `mate5.sfen` | 998,824 |
| `mate7.sfen` | 999,071 |
| `mate9.sfen` | 999,672 |
| `mate11.sfen` | 999,998 |
| **合計** | **4,995,969** |

## 対応オプション

| オプション | 説明 |
| --- | --- |
| `--mate <3|5|7|9|11>` | 手数を固定して抽出します。 |
| `-r` | 手数を `3 / 5 / 7 / 9 / 11` からランダムに選びます。`-rows` とは併用できません。 |
| `-number <2-50>` | 抽出件数を指定します。省略時は1件です。 |
| `-rows <行指定>` | 抽出する行番号を指定します。単一行、カンマ区切り、範囲指定に対応します。最大50行です。 |
| `-o` | 1局面抽出時のみ有効です。保存した `.kif` を `ShogiHome` で開きます。 |
| `--del` | 出力フォルダ `mate3` / `mate5` / `mate7` / `mate9` / `mate11` / `mate_random` を削除します。 |
| `-v` | バージョン表示 |
| `--help` | ヘルプ表示 |

## `-rows` の書式

`-rows` では次の書式が使えます。

- `874321` : 単一行
- `1-10` : 1行目から10行目まで
- `5-` : 5行目から最終行まで
- `-20` : 先頭から20行目まで
- `3,8-12,100` : 複合指定

補足:

- 重複指定は自動で除外されます。
- `-number` と併用した場合は、`-rows` で展開された先頭から件数分を使います。
- `-r` と `-rows` は併用できません。

## 実行例

### 1局面を抽出

```powershell
extract_sfen.exe --mate 5
```

### 5局面をランダム抽出

```powershell
extract_sfen.exe --mate 5 -number 5
```

### 指定行を抽出

```powershell
extract_sfen.exe --mate 7 -rows 1-10
```

### 指定行のうち先頭3件だけ抽出

```powershell
extract_sfen.exe --mate 7 -rows 100-110 -number 3
```

### 手数をランダム選択

```powershell
extract_sfen.exe -r
```

### 1局面を抽出して `ShogiHome` で開く

```powershell
extract_sfen.exe --mate 9 -o
```

### 出力フォルダを削除

```powershell
extract_sfen.exe --del
```

## 出力ファイル

保存は常に有効です。`-f` は廃止されています。

### 通常モード

```text
mate5/
├── mate5_Line12345.sfen
└── mate5_Line12345.kif
```

### ランダムモード

```text
mate_random/
├── mate_random_Line12345.sfen
└── mate_random_Line12345.kif
```

- `.sfen` には抽出後の SFEN 文字列を保存します。
- `.kif` は `ShogiHome` で開きやすい形式です。
- 複数件抽出時は、クリップボードには最後に処理した局面が残ります。

## データファイル配置

現在の実装では、入力ファイルは**実行時のカレントディレクトリ基準**で次の相対パスから読み込まれます。

```text
..\mate3_5_7_9_11\mate3.sfen
..\mate3_5_7_9_11\mate5.sfen
..\mate3_5_7_9_11\mate7.sfen
..\mate3_5_7_9_11\mate9.sfen
..\mate3_5_7_9_11\mate11.sfen
```

そのため、`extract_sfen.exe` を実行する場所に応じて、上記の相対パスが成立するように配置してください。

## `ShogiHome` 連携

`-o` を使うと、保存した `.kif` を次のパスから起動した `ShogiHome` で開こうとします。

```text
%LOCALAPPDATA%\Programs\electron-shogi\ShogiHome.exe
```

補足:

- 起動前に既存の `ShogiHome.exe` を終了します。
- `ShogiHome` が別の場所にある場合は、自動起動に失敗することがあります。
- `-o` は1局面抽出時のみ使用できます。

## 技術的メモ

- 乱数生成は `random.c` の `rand32_safe()` を使用します。
- `CryptGenRandom()` を優先し、利用できない場合は `XORShift32` にフォールバックします。
- 範囲内乱数ではリジェクションサンプリングを使い、モジュロバイアスを避けています。
- 現行実装はリザーバーサンプリングではなく、総行数を数えた後に対象行を決めて抽出します。

詳しくは `RANDOM_TECHNICAL_DETAILS.md` を参照してください。

## 動作環境

- Windows
- Visual Studio によるビルド環境
- `ShogiHome`（`-o` 使用時のみ）

## 関連リンク

- やねうら王 詰将棋データセット: `https://yaneuraou.yaneu.com/2020/12/25/christmas-present/`
- ShogiHome: `https://sunfish-shogi.github.io/shogihome/`
