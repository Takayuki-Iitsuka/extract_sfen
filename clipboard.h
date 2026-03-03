/*
 * clipboard.h
 * クリップボード操作モジュール / Clipboard operation module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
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
