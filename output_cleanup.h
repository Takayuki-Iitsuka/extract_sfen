/*
 * output_cleanup.h
 * 出力フォルダ削除モジュール / Output directory cleanup module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 2026-03-03 火曜日
 */

#ifndef OUTPUT_CLEANUP_H
#define OUTPUT_CLEANUP_H

/*
 * 出力用フォルダ（mate3〜mate11, mate_random）を一括削除する
 * Delete all output directories (mate3 to mate11, mate_random).
 * return: 成功=1 / 失敗=0
 */
int delete_output_directories(void);

#endif // OUTPUT_CLEANUP_H
