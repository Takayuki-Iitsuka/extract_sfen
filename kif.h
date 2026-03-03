/*
 * kif.h
 * KIFファイル生成モジュール / KIF file generation module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#ifndef KIF_H
#define KIF_H

/*
 * SFENをKIF形式（UTF-8）でファイル保存する
 * Save SFEN to a file in KIF format (UTF-8).
 * filename: 保存先ファイル名 / Destination file name
 * sfen: SFEN文字列 / SFEN string
 */
void save_as_kif(const char *filename, const char *sfen);

#endif // KIF_H
