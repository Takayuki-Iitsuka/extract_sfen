/*
 * output_save.h
 * 出力保存・ShogiHome起動モジュール / Output save and ShogiHome launch module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 2026-03-03 火曜日
 */

#ifndef OUTPUT_SAVE_H
#define OUTPUT_SAVE_H

/*
 * 抽出したSFEN/KIFを保存し、必要に応じてShogiHomeを起動する
 * Save extracted SFEN/KIF files and optionally launch ShogiHome.
 * return: 成功=1 / 失敗=0
 */
int save_extracted_files(const char *mate_num,
                        int         random_mode,
                        const char *selected_line,
                        unsigned int selected_line_num,
                        int         launch_shogihome);

#endif // OUTPUT_SAVE_H
