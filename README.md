# extract_sfen

詰将棋ファイルからランダムにSFEN（将棋盤面表記）を抽出し、クリップボードにコピーするWindows用コマンドラインツールです。

A Windows command-line tool that randomly extracts SFEN (shogi position notation) from tsume-shogi files and copies it to the clipboard.

## 👤 作成者情報 / Author Information

- 所属 / Affiliation: 國學院大學 将棋部 (Kokugakuin University Shogi Club)
- 氏名 / Author: 飯塚 祐太 (Yuta Iitsuka)
- 作成日 / Created on: 本日 (2026-03-03)

**やねうら王**氏が公開している詰将棋データセットを活用し、**ShogiHome**などのGUIで手軽に詰将棋トレーニングを行うために設計されています。

Designed for easy tsume-shogi training with GUI tools such as **ShogiHome**, using the dataset published by **YaneuraOu**.

## 🎯 主な機能

### 1. ランダム抽出
- 数百万局面が含まれる巨大なSFENファイルから、メモリを圧迫せずにランダムに1問を選出します（**Reservoir Samplingアルゴリズム**使用）
- ファイル全体をメモリに読み込まないため、数百万行のデータセットでも軽快に動作します
- 暗号学的に安全な乱数生成（Windows CryptoAPI の `CryptGenRandom`）とモジュロバイアス回避により、統計的に偏りのないランダム抽出を実現

### 2. 盤面正規化（先手番固定）
- 抽出された局面が後手番（`w`）の場合、**自動的に盤面を180度反転させ、先手番（`b`）として正規化**します
- 駒の色も同時に反転（大文字 ↔ 小文字）し、持ち駒も変換されます
- これにより、常に「攻め方（先手）」の視点で統一された詰将棋トレーニングが可能です

### 3. クリップボード連携
- 処理結果のSFEN文字列を自動的にクリップボードへコピーします
- 実行後、すぐに将棋GUIで「貼り付け」操作が可能です
- 複数の局面を連続して学習する場合に便利です

### 4. ファイル保存とShogiHome連携
- 抽出した局面をSFENファイルとKIFファイル（UTF-8 BOM付き）形式で保存できます
- 保存したKIFファイルから、直接**ShogiHome**でその局面を開くことができます
- KIF形式では、盤面が日本語で読みやすく表示されます

## 📚 利用データについて（前提）

本ツールは、やねうら王氏が2020年のクリスマスプレゼントとして公開した詰将棋データセット（`mate3.sfen` ～ `mate11.sfen`）の利用を想定しています。

- **データソース**: [やねうら王 2020/12/25 記事「クリスマスプレゼントに詰将棋500万問を謹呈」](https://yaneuraou.yaneu.com/2020/12/25/christmas-present/)
- **ファイル形式**: SFEN形式（1行につき1局面）
- **含まれるデータ**: 3手詰、5手詰、7手詰、9手詰、11手詰のデータセット（合計約500万問）

### 各ファイルの棋譜数

| ファイル名 | 棋譜数 |
|-----------|--------|
| `mate3.sfen` | 998,404 |
| `mate5.sfen` | 998,824 |
| `mate7.sfen` | 999,071 |
| `mate9.sfen` | 999,672 |
| `mate11.sfen` | 999,998 |
| **合計** | **4,995,969** |

## 🌐 ShogiHomeについて

[**ShogiHome**](https://sunfish-shogi.github.io/shogihome/) は、オープンソースの将棋GUI（グラフィカルユーザーインターフェース）です。

### ShogiHomeの特徴

- **マルチプラットフォーム**: Windows、macOS、Linux で動作
- **オープンソース**: MITライセンスで自由に使用・改変可能
- **USIプロトコル対応**: トップレベルの将棋AI（YaneuraOu、Tanukiなど）を登録して対局可能
- **棋譜編集機能**: SFEN形式の局面を読み込み、検討・編集が可能
- **タッチ操作対応**: 2 in 1 タブレットなどでも快適に操作できるUI設計
- **ブラウザ版**: PCアプリ版の他、ブラウザでも簡易版が利用可能

### 詰将棋トレーニングでの使用例

1. 本ツール（extract_sfen）で局面をSFENとして生成
2. `-o` オプションでShogiHomeが自動起動
3. ShogiHome上で詰将棋を解く
4. 次の問題に進む（`-o` オプションで新しい問題を生成）

### ShogiHomeのダウンロード

- **最新版**: [GitHub Releases](https://github.com/sunfish-shogi/shogihome/releases)
- **ブラウザ版**: [https://sunfish-shogi.github.io/shogihome/webapp](https://sunfish-shogi.github.io/shogihome/webapp/)
- **推奨インストール先**（本ツール `-o` オプション利用時）:
  - `%LOCALAPPDATA%\Programs\electron-shogi\` （自動検出パス）
  - または、環境に合わせてパスを適切に設定してください

## 📋 SFEN形式とKIF形式について

### SFEN（Shogi Forsyth Edwards Notation）形式

SFEN形式は、将棋の局面をテキストで表現する標準形式です。

**例:**
```
l6k/4p1g2/2np1s3/p1p5p/2N1P4/2P6/PP2S1P2/1KGB1P3/L6NL b - 1
```

**構成要素:**
- **盤面部分** (`l6k/4p1g2/...`): 盤の9段を `/` で区切り表記
  - 大文字（PLNSGBR**K**）= 先手の駒
  - 小文字（plnsgbr**k**）= 後手の駒
  - 数字（1-9）= その段の空白マスの数
  - `+` = 成り駒（直後の駒が成り駒）
  - 駒の種類：P（歩）、L（香）、N（桂）、S（銀）、G（金）、B（角）、R（飛）、K（玉）

- **手番部分** (`b` または `w`): 次に指す側
  - `b` = 先手の番（Black/Beginning）
  - `w` = 後手の番（White）

- **持ち駒部分** (`-` またはリスト): どの駒を何枚保持しているか
  - 例：`rb` = 先手飛車1枚、後手角1枚
  - `-` = 持ち駒なし

- **手数** (数字): ゲーム開始からの手数

**本ツールの重要な処理**: 盤面反転時に、手番を `w` → `b` に正規化し、駒の色を入れ替えます。

### KIF形式（棋譜形式）

KIF形式は、将棋の局面と棋譜をテキストで表現する形式です。本ツールが生成するKIFファイルは以下の特徴があります：

- **UTF-8 BOM付き**で保存（多くの将棋ソフトとの互換性確保）
- **ヘッダー情報**を含む（手合割、その他メタデータ）
- **日本語表示**: 駒が漢字で、盤面が読みやすく表示される
  - 例：歩、香、桂、銀、金、角、飛、玉
  - 成り駒：と、杏（成香）、圭（成桂）、全（成銀）、馬（角成）、龍（飛成）
- **ShogiHomeで直接表示**可能で、ビジュアルに局面を確認できます

## 💻 動作環境

- **OS**: Windows 10/11（64ビット版）
- **アーキテクチャ**: x64
- **コンパイラ**: Visual Studio 2019以降、またはMinGW（GCC）
- **推奨GUI**: [ShogiHome](https://sunfish-shogi.github.io/shogihome/)

### インストール（`-o` オプション利用時の前提）

ShogiHomeがデフォルトパス（`%LOCALAPPDATA%\Programs\electron-shogi\ShogiHome.exe`）にインストールされていることが前提です。

異なる場所にインストール済みの場合、`-o` を使用しない代わりに `-f` でファイル保存し、手動でShogiHomeで開いてください。

## 📁 ディレクトリ構成

本ツールは、実行ファイル（`bin\extract_sfen.exe`）から見て `..\mate3_5_7_9_11\` ディレクトリにデータファイルが存在することを前提としています。

```
詰将棋/
├── mate3_5_7_9_11/          ← 詰将棋データフォルダ
│   ├── mate3.sfen
│   ├── mate5.sfen
│   ├── mate7.sfen
│   ├── mate9.sfen
│   └── mate11.sfen
└── extract_sfen/            ← 本ツールフォルダ
    ├── bin/
    │   └── extract_sfen.exe          (ビルド後の実行ファイル)
    ├── src/
    │   └── extract_sfen.c
    ├── mate3/                        (出力フォルダ：-f オプション使用時に自動作成)
    ├── mate5/
    ├── mate7/
    ├── mate9/
    ├── mate11/
    └── README.md
```

## 🔨 ビルド方法

### Reservoir Samplingについて

本ツールは**Reservoir Sampling**という手法を用いています。これは、サイズが未知の大規模ファイルから一様ランダムに1行を選出するアルゴリズムです。

- **利点**: ファイル全体をメモリに読み込まずに処理可能
- **計算コスト**: O(n) のシングルパス（n = ファイルの行数）
- **詰将棋トレーニング**: 500万問以上のデータセットでも高速に動作

詳細なアルゴリズムについては、ソースコード内の `rand32()` と Reservoir Sampling ロジックを参照してください。

### ビルドの手順

#### GCC (MinGW) を使用する場合

プロジェクトのルート（`extract_sfen`）で以下のコマンドを実行します：

**Windows（コマンドプロンプト）:**
```cmd
mkdir bin
gcc src/extract_sfen.c -o bin/extract_sfen.exe
```

**Windows（PowerShell）:**
```powershell
New-Item -ItemType Directory -Path bin -Force | Out-Null
gcc src/extract_sfen.c -o bin/extract_sfen.exe
```

#### Visual Studioを使用する場合

Visual Studioでソリューション（`.sln`）ファイルを開き、ビルドしてください。

### ビルド時の注意

- **文字コード**: ソースコードに日本語コメントが含まれているため、UTF-8対応のコンパイラが必要です
- **Windows依存部分**: ソースコードはWindows API（`windows.h`）を使用しているため、Windows上でのみビルド可能です
  - 具体的には、`OpenClipboard()`、`GlobalAlloc()`、`CryptGenRandom()` などがWindows専用です

## 📖 使い方

コマンドプロンプトまたはPowerShellで `bin` ディレクトリから、またはパスを通して実行します。

### 基本的な使い方

```bash
# 5手詰から問題を1つ選び、SFENをクリップボードにコピー
.\bin\extract_sfen.exe --mate 5
```

### オプション一覧

#### 必須オプション

| オプション | 引数 | 説明 |
|----------|------|------|
| `--mate` | `<number>` | 詰将棋の手数を指定します（**必須**）。指定可能な値: `3`, `5`, `7`, `9`, `11`。対応するSFENファイル（例：`mate3.sfen`）が読み込まれます。 |

#### オプション機能

| オプション | 説明 |
|----------|------|
| `-f` | **ファイル保存モード**：抽出した局面をファイルに保存します。カレントディレクトリに `mate<手数>` ディレクトリが作成され、その中に2つのファイル（SFENとKIF）が生成されます。 |
| `-o` | **ShogiHome直接起動モード**：抽出した局面をKIFファイルとして保存し、ShogiHomeで自動的に開きます。このオプションは内部で `-f` を自動的に有効にします。**詰将棋トレーニングに最も推奨される使用方法**です。ShogiHomeが `%LOCALAPPDATA%\Programs\electron-shogi\ShogiHome.exe` にインストールされている必要があります。既に起動中のShogiHomeプロセスは自動で終了します。 |
| `-v` | バージョン情報を表示 |
| `--help` | ヘルプメッセージを表示して終了します。 |

### ファイル保存時の出力物

`-f` または `-o` オプション使用時、以下のファイルが生成されます：

```
extract_sfen/
└── mate3/              (またはmate5, mate7, mate9, mate11)
    ├── mate3_Line123456.sfen   (SFEN形式：テキストエディタで確認可能)
    └── mate3_Line123456.kif    (KIF形式：ShogiHomeで表示可能)
```

- **ファイル名の `Line123456` 部分**: これはSFENファイル内での行番号です。同じディレクトリに複数の問題を保存すると、別々のファイルとして保存されます。
- **SFENファイル** (`.sfen`): 生の局面データ。テキストエディタで確認でき、他のツールでも読み込み可能です。
- **KIFファイル** (`.kif`): 日本語で局面を表示。ShogiHomeのUI上で読みやすく表示されます。

### 使用例

| コマンド | 説明 |
|---------|------|
| `.\bin\extract_sfen.exe --mate 5` | 5手詰の問題をランダムに選出し、SFENをクリップボードにコピー |
| `.\bin\extract_sfen.exe --mate 7 -f` | 7手詰の問題をファイルに保存（SFENとKIF両方） |
| `.\bin\extract_sfen.exe --mate 9 -o` | 9手詰の問題をShogiHomeで直接開く（最も便利） |
| `.\bin\extract_sfen.exe -v` | バージョン情報を表示 |
| `.\bin\extract_sfen.exe --help` | ヘルプを表示 |

### 実行例と詳細出力

#### 例1: 7手詰の問題をクリップボードにコピーする

```
C:\詰将棋\extract_sfen> .\bin\extract_sfen.exe --mate 7

File : ..\mate3_5_7_9_11\mate7.sfen (Total 1000000 lines)
Line : 874321
SFEN :
l6k/4p1g2/2np1s3/p1p5p/2N1P4/2P6/PP2S1P2/1KGB1P3/L6NL b - 1
=> Copied to clipboard.
```

**出力内容の説明:**
- `File`: 読み込んだSFENファイルのパスと総行数
- `Line`: 抽出された行番号（Reservoir Samplingで選ばれた行）
- `SFEN`: 処理後の局面（盤面が反転済みの場合はこの時点で反転済み）
- 最後のメッセージ: クリップボードに正常にコピーされたことを確認

**その後の操作**: ShogiHome（または他の将棋GUI）を起動し、`Ctrl+V` で貼り付けると局面が表示されます。

#### 例2: ファイル保存（後で検討したい場合）

```
C:\詰将棋\extract_sfen> .\bin\extract_sfen.exe --mate 9 -f

Saved to file: mate9\mate9_Line299269.sfen
Saved to file: mate9\mate9_Line299269.kif
File : ..\mate3_5_7_9_11\mate9.sfen (Total 2000000 lines)
Line : 299269
SFEN :
2g1k2nl/1p1p1p3/p1ns5/5p2p/2P6/P2P5/1P1P1P1P1/2G2S1B1/LN1K2L1L b rb 1
=> Copied to clipboard.
```

#### 例3: ShogiHome直接起動（推奨：トレーニング用）

```
C:\詰将棋\extract_sfen> .\bin\extract_sfen.exe --mate 11 -o

Saved to file: mate11\mate11_Line567890.sfen
Saved to file: mate11\mate11_Line567890.kif
File : ..\mate3_5_7_9_11\mate11.sfen (Total 500000 lines)
Line : 567890
SFEN :
l1ks5/1r1p4p/2np1s3/p1p5p/2N1P4/2P6/PP2S1P2/1KGB1P3/L6NL b rb 1
=> Copied to clipboard.
```

**自動実行される処理:**
1. 局面がKIFファイルとして保存される
2. ShogiHomeが自動で起動（既存のプロセスは一度終了）
3. 保存されたKIFファイルが自動で開かれる
4. ShogiHome上で11手詰の局面が表示される

**この方法の利点:**
-   連続してトレーニング問題を生成できる
-   毎回新しい問題で ShogiHome が再起動される
-   詰将棋の自動トレーニングループが容易に実現できる

## 🎮 詰将棋トレーニング方法

本ツールを使った詰将棋トレーニングの標準的なワークフロー：

### ワークフロー1: 単発トレーニング（気が向いたときに1問解く）

```shell
# ShogiHomeで直接開く
.\bin\extract_sfen.exe --mate 5 -o

# ShogiHome上で詰将棋を解く
# （盤面の駒を動かして、詰みの形を目指す）

# 検討後、ウィンドウを閉じる
```

### ワークフロー2: 集中トレーニング（連続して複数問解く）

**バッチスクリプト例（`train.bat`）:**
```batch
@echo off
for /L %%i in (1,1,5) do (
    echo.
    echo ====== 第 %%i 問目 ======
    bin\extract_sfen.exe --mate 7 -o
    pause
)
echo 完了！
```

実行すると、ShogiHomeが5回起動し、毎回新しい7手詰の問題を表示します。各問題を解いた後 `Enter` を押すと次の問題が表示されます。

### ワークフロー3: 復習（保存した局面を後で解く）

```shell
# 複数の問題をファイルに保存
.\bin\extract_sfen.exe --mate 5 -f
.\bin\extract_sfen.exe --mate 5 -f
.\bin\extract_sfen.exe --mate 5 -f

# 後日、mate5 フォルダの .kif ファイルを
# ShogiHome上で開いて復習
```

### ワークフロー4: クリップボードから手動でShogiHomeに貼り付け

```shell
# SFENをコピー
.\bin\extract_sfen.exe --mate 3
```

1. ShogiHomeのメニューから「局面を開く」→「SFEN入力」を選択
2. `Ctrl+V` で貼り付け
3. 3手詰の局面が表示される

## ❓ よくある質問

### Q. 「盤面が反転された」とはどういう意味？

**A.** 詰将棋データセットには、「後手が詰ましてくる形」の局面も含まれています。本ツールはそのような局面を自動的に180度回転させて、「先手が詰ましていく形」に統一します。これにより、全ての問題が「攻め方（先手）」の視点で統一され、トレーニングが効率的に進みます。

具体的には：
- 元の局面が後手番（`w`）→ 盤面を180度回転 + 駒の色を反転 + 手番を先手番（`b`）に変更
- 元の局面が先手番（`b`）→ そのまま

### Q. 「Reservoir Sampling」は何のため？

**A.** 詰将棋データセット（mate9.sfenなど）には100万行以上のデータが含まれています。全てをメモリに読み込むと、メモリ不足になる可能性があります。Reservoir Samplingは、ファイルを1行ずつ読みながら、どの行も等確率でランダム選出される仕組みです。これにより、巨大なファイルも軽快に処理できます。

### Q. KIF形式が破損している場合は？

**A.** 以下を確認してください：
- 保存時にUTF-8 BOMが正しく付与されているか
- ファイルが存在し、読み取り権限があるか
- ShogiHomeが対応バージョンか

### Q. ShogiHomeが起動しない（`-o` オプションが機能しない）

**A.** 以下を確認してください：
1. ShogiHomeがインストールされているか：
   ```shell
   dir "%LOCALAPPDATA%\Programs\electron-shogi"
   ```
2. 別の場所にインストール済みの場合、`-f` オプションでファイル保存して手動で開く
3. ShogiHome.exeのパスが異なる場合、ソースコードの `shogihome_path` を修正してリビルド

### Q. 同じ問題が何度も出現する？

**A.** 「同じ問題が出現する」のではなく、「異なる問題が同じSFEN表現を持つ」可能性があります。詰将棋データセットは膨大で、構造的に似ている局面が存在します。これは正常な動作です。また、完全にランダムな抽出のため、統計的には同じ問題が選ばれることも稀にあります。

## 🔧 トラブルシューティング

| 問題 | 原因 | 対処方法 |
|------|------|---------|
| `Error: Cannot open file` | SFENファイルが見つからない | `mate3_5_7_9_11` フォルダが正しい位置にあるか確認 |
| `Error: File is empty` | SFENファイルが空 | ファイルが正しくダウンロード・配置されているか確認 |
| ShogiHomeが起動しない | インストール先が異なる | `%LOCALAPPDATA%\Programs\electron-shogi\` にインストール、またはソースコードを修正してリビルド |
| 文字化けが発生 | 文字コード不一致 | コンパイル時にUTF-8対応が必要 |
| コピーできない | クリップボードエラー | Windowsのクリップボード機能が正常か確認 |

## 📚 参考リソース

- **ShogiHome 公式ページ**: https://sunfish-shogi.github.io/shogihome/
- **ShogiHome GitHub**: https://github.com/sunfish-shogi/shogihome
- **ShogiHome Wiki**: https://github.com/sunfish-shogi/shogihome/wiki
- **詰将棋データセット配布元（やねうら王）**: https://yaneuraou.yaneu.com/
- **やねうら王公式からクリスマスプレゼントに詰将棋500万問を謹呈 **:　https://yaneuraou.yaneu.com/2020/12/25/christmas-present/
- **SFEN形式の詳細**: http://shogidokoro2.stars.ne.jp/usi.html#fen
- **USIプロトコル**: http://shogidokoro2.stars.ne.jp/usi.html

## 📝 ライセンス

このプロジェクトのソースコード（extract_sfen.c）は自由に利用・改変できます。

ただし、利用データ（詰将棋データセット）のライセンスについては、元のデータ配布元（やねうら王氏）を確認してください。

## 📌 バージョン

現在のバージョン: **1.0.0**
