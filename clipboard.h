/*
 * clipboard.h
 * クリップボード操作モジュール / Clipboard operation module
 *
 * 作成日 / Created on: 2026-03-03 火曜日
 * 更新日 / Updated on: 2026-05-29 金曜日
 */

#ifndef CLIPBOARD_H
#define CLIPBOARD_H

/*
 * テキストをクリップボードにコピーする
 * Copy text to the clipboard.
 * text: コピー対象テキスト / Text to copy
 * return: 成功時1、失敗時0 / 1 on success, 0 on failure
 */
int copyToClipboard(const char *text);

#endif // CLIPBOARD_H
