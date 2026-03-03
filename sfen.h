/*
 * sfen.h
 * SFEN処理モジュール / SFEN processing module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#ifndef SFEN_H
#define SFEN_H

#include <stddef.h>

/*
 * 後手番（w）のSFENを、盤面180度回転＋駒色反転で先手番（b）に正規化する
 * Normalize white-to-move (w) SFEN into black-to-move (b) by rotating the board 180°
 * and swapping piece colors.
 * sfen: 変換対象SFEN文字列（入出力）/ SFEN string to transform (in/out)
 * sfen_size: sfenバッファサイズ / Size of the sfen buffer
 */
void flip_sfen_if_white(char *sfen, size_t sfen_size);

#endif // SFEN_H
