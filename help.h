#ifndef HELP_H
#define HELP_H

/*
 * help.h
 * ヘルプ表示モジュール / Help display module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

/**
 * プログラムのバージョン情報を表示する
 * Display the program version information.
 */
void show_version(void);

/**
 * プログラムの使用方法を表示する
 * Display usage instructions.
 * @param program_name プログラム名（argv[0]）/ Program name (argv[0])
 */
void show_usage(const char *program_name);

/**
 * --mateオプションが指定されていないエラーを表示する
 * Display an error when --mate is not specified.
 * @param program_name プログラム名（argv[0]）/ Program name (argv[0])
 */
void show_missing_mate_error(const char *program_name);

#endif // HELP_H
