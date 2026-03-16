# 乱数生成と抽出処理の技術的詳細

## 作成者情報 / Author Information

- 所属 / Affiliation: 國學院大學 将棋部 (Kokugakuin University Shogi Club)
- 作成日 / Created on: 2026-03-03 火曜日

## 概要

この文書は、`extract_sfen` の**現行実装**を前提に、乱数生成・行選択・SFEN 正規化・保存処理の流れを整理したものです。

以前の説明にあった一部の内容は、現在のソースコードとは一致していませんでした。特に重要なのは次の点です。

- 現在の乱数生成は `random.c` の `rand32_safe()` が担当する
- 範囲内乱数では**モジュロバイアス回避**を行う
- ただし、抽出処理そのものは**リザーバーサンプリングではない**
- 現在の抽出は「総行数を数える」→「対象行を決める」→「その行を読む」という二段階方式

---

## 1. 乱数生成 (`random.c`)

### 1.1 優先される乱数源

`rand32_safe(unsigned int max)` は、まず Windows CryptoAPI を使います。

- 初回呼び出し時に `CryptAcquireContext()` を実行
- 以後は `CryptGenRandom()` で 32 ビット乱数を取得
- 終了時は `atexit(cleanup_crypto)` でコンテキストを解放

概略:

```c
if (!g_crypt_initialized) {
    if (!CryptAcquireContext(&g_hCryptProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        g_hCryptProv = 0;
    } else {
        atexit(cleanup_crypto);
    }
    g_crypt_initialized = 1;
}
```

### 1.2 フォールバック

CryptoAPI が使えない場合は、`XORShift32` にフォールバックします。

- シードは `QueryPerformanceCounter()` 由来
- 32 ビット状態を更新し続ける単純な PRNG
- 現行コードではあくまでフォールバック用

概略:

```c
seed ^= seed << 13;
seed ^= seed >> 17;
seed ^= seed << 5;
result = seed;
```

### 1.3 モジュロバイアス回避

`rand32_safe(max)` は単純な `% max` を直接使わず、リジェクションサンプリングを行います。

```c
unsigned int range = UINT_MAX - (UINT_MAX % max);
do {
    CryptGenRandom(..., &result);
} while (result >= range);
return result % max;
```

これにより、`max` が 2 の累乗でない場合でも偏りを抑えられます。

---

## 2. 現在の抽出アルゴリズム (`main.c`)

### 2.1 全体の流れ

現行実装は次の手順で動きます。

1. コマンドライン引数を解析
2. `--mate` または `-r` で対象ファイルを決定
3. 入力ファイルを最後まで読んで総行数を数える
4. 抽出対象の行番号を決定する
5. ファイルをもう一度読み、対象行だけを取り出す
6. SFEN を正規化してクリップボードへコピー
7. `.sfen` / `.kif` を保存し、必要なら `ShogiHome` を起動

### 2.2 総行数カウント

まず入力ファイル全体を 1 回読み、`line_count` を求めます。

```c
while (fgets(current_line, sizeof(current_line), file)) {
    line_count++;
}
```

このため、現行実装は巨大ファイルに対して**少なくとも 2 パス**必要です。

### 2.3 ランダム抽出時の行番号決定

`-rows` を使わない場合は、`1..line_count` の範囲から重複しない行番号を選びます。

```c
while (generated < target_count) {
    unsigned int candidate = rand32_safe(line_count) + 1;
    if (!contains_row(target_rows, generated, candidate)) {
        target_rows[generated] = candidate;
        generated++;
    }
}
```

特徴:

- 抽出件数は既定で 1 件
- `-number` 指定時は 2～50 件
- 同じ行番号は重複して選ばれない

### 2.4 `-rows` 指定時の行番号決定

`-rows` は以下の書式を扱います。

- 単一行: `874321`
- 範囲: `1-10`
- 開始指定のみ: `5-`
- 終了指定のみ: `-20`
- 複合指定: `3,8-12,100`

現行仕様:

- 最大 50 行まで
- 重複は自動除外
- 入力順を保持
- `-number` を併用した場合は、展開後の**先頭から件数分**だけを使う

例:

```text
-rows 10-15 -number 3
```

この場合に使われるのは `10, 11, 12` です。`10-15` の中からランダムに 3 件選ぶ動作ではありません。

### 2.5 現行実装はリザーバーサンプリングではない

以前の文書では、巨大ファイルから 1 行を選ぶ方式としてリザーバーサンプリングが説明されていました。

しかし、現在の `main.c` は以下の方式です。

- 先に総行数を数える
- 行番号を決める
- もう一度読んで該当行を取る

したがって、現時点の実装説明としては**二段階の行番号選択方式**と書くのが正確です。

---

## 3. SFEN 正規化 (`sfen.c`)

抽出した行は `flip_sfen_if_white()` で正規化されます。

### 動作

- 手番が `b` のときはそのまま
- 手番が `w` のときは盤面を 180 度反転
- 駒の大文字/小文字を入れ替える
- 持ち駒の表記も反転する
- 最終的に手番は `b` に統一する

目的は、常に「先手番の詰将棋」として扱いやすくすることです。

---

## 4. クリップボードと保存 (`main.c`, `output_save.c`)

### 4.1 クリップボード

各局面は処理のたびに `copyToClipboard()` へ渡されます。

そのため複数件抽出した場合は、**最後に処理された 1 局面**がクリップボードに残ります。

### 4.2 保存

保存は常に有効です。`-f` は廃止済みです。

- 通常モード: `mate3`, `mate5`, `mate7`, `mate9`, `mate11`
- ランダムモード: `mate_random`

ファイル名の例:

```text
mate5\mate5_Line12345.sfen
mate5\mate5_Line12345.kif
mate_random\mate_random_Line67890.sfen
mate_random\mate_random_Line67890.kif
```

### 4.3 `ShogiHome` 起動

`-o` 指定時は `.kif` 保存後に `ShogiHome` を起動します。

現行コードの前提パス:

```text
%LOCALAPPDATA%\Programs\electron-shogi\ShogiHome.exe
```

また、起動前に次のコマンドで既存プロセスを終了します。

```text
taskkill /F /IM ShogiHome.exe
```

`-o` は 1 局面抽出時のみ有効です。

---

## 5. パスの前提

入力ファイルは、実行時のカレントディレクトリから見て次の相対パスで開かれます。

```text
..\mate3_5_7_9_11\mate3.sfen
..\mate3_5_7_9_11\mate5.sfen
..\mate3_5_7_9_11\mate7.sfen
..\mate3_5_7_9_11\mate9.sfen
..\mate3_5_7_9_11\mate11.sfen
```

出力ディレクトリは、実行時のカレントディレクトリ直下に作られます。

このため、実行場所が変わると入力の見え方と出力先も変わります。

---

## 6. 制約と注意点

### 6.1 Windows 依存

以下の理由により Windows 専用です。

- `windows.h`
- CryptoAPI
- クリップボード API
- `CreateDirectoryA` / `RemoveDirectoryA`
- `taskkill` / `start`

### 6.2 大規模ファイル時の特性

現行実装は 2 パス方式のため、ファイルサイズが大きいほど I/O 時間の影響を受けます。

ただし、保持するのは次の程度です。

- 現在行バッファ
- 抽出対象行の番号配列
- 最大 50 件分の抽出結果バッファ

### 6.3 既知の仕様

- `-r` と `-rows` は併用不可
- `-o` は 1 件抽出時のみ有効
- `-number` は 2～50 のみ指定可能
- `-number` 未指定時は 1 件抽出
- `--del` は出力フォルダだけを削除する

---

## 7. まとめ

現行の `extract_sfen` は次の構成です。

1. `rand32_safe()` による範囲内乱数生成
2. 1 回目の走査で総行数を数える
3. 対象行番号を決める
4. 2 回目の走査で該当行を取り出す
5. `w` 局面を `b` 局面へ正規化する
6. クリップボードコピーと `.sfen` / `.kif` 保存を行う

つまり、現在の実装の中心は

- **CryptoAPI + XORShift32 フォールバック**
- **リジェクションサンプリングによるモジュロバイアス回避**
- **二段階の行番号選択方式**

です。リザーバーサンプリングを採用しているという説明は、現行コードには当てはまりません。

---

## バージョン情報

- ドキュメント対象: `extract_sfen` 現行ソースコード
- 更新方針: 実装準拠
