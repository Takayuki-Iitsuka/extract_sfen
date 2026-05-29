# 更新履歴 / Change Log

`extract_sfen` の更新履歴 (change log) を管理する文書です。
日付は新しいものを上に記載します。年は括弧内に皇紀 (こうき) と和暦 (われき) を併記します。

書式は [Keep a Changelog](https://keepachangelog.com/ja/1.1.0/) を参考にしています。

---

## [未リリース / Unreleased] - 2026-05-29 金曜日（皇紀2686年・令和8年）

### 変更 / Changed

- 全ソースファイル (`*.c` / `*.h`) のヘッダーコメントに更新日 (updated on) を追加。
- `README.md`・`簡単な使い方.md`・`RANDOM_TECHNICAL_DETAILS.md` に更新日を追加。

### 追加 / Added

- 更新履歴を管理する `log.md` を新規作成。

### 削除 / Removed

- `README.pdf`・`RANDOM_TECHNICAL_DETAILS.pdf` を削除（Markdown 版へ一本化）。

---

## [1.0.0] - 2026-03-16 月曜日（皇紀2686年・令和8年）

### 変更 / Changed

- `-f` オプションを廃止（保存は常時有効）。

### 追加 / Added

- 行指定オプション `-rows`（単一行・カンマ区切り・範囲指定に対応）。
- 出力件数オプション `-number`（2〜50件）。

---

## [1.0.0 初版 / Initial] - 2026-03-03 火曜日（皇紀2686年・令和8年）

### 追加 / Added

- バージョン 1.0.0 として公開。
- `--help` によるヘルプ表示と作成者情報を追加。
- 詰将棋データセット (`mate3` 〜 `mate11`) から SFEN を抽出し、
  クリップボードへコピーしつつ `.sfen` / `.kif` として保存する基本機能。
- 後手番 (`w`) の局面を先手番 (`b`) に正規化する処理。
- `-o` 指定時に保存した `.kif` を `ShogiHome` で開く連携機能。
- `--mate` / `-r` / `--del` / `-v` の各オプション。

---

## [プロジェクト初期 / Project setup] - 2026-03-02 月曜日（皇紀2686年・令和8年）

### 追加 / Added

- プロジェクトファイル一式とプロジェクト構造を追加。
- `.gitignore`・`.gitattributes`・`README.md` を追加。
- `mate*.sfeb` ファイルを `.gitignore` の対象に追加。
