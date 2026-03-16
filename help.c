/*
 * help.c
 * ヘルプ表示モジュール / Help display module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 作成日 / Created on: 2026-03-03 火曜日
 */

#include "help.h"
#include <stdio.h>

#define VERSION_STRING "extract_sfen version 1.1.0 / 國學院大學 将棋部"

void show_version(void) {
    printf("%s\n", VERSION_STRING);
}

void show_usage(const char *program_name) {
    (void)program_name;
    printf("使い方: extract_sfen.exe --mate <3|5|7|9|11> [-number <2-50>] [-rows <行指定>] [-o]\n");
    printf("使い方: extract_sfen.exe -r [-number <2-50>] [-o]\n");
    printf("使い方: extract_sfen.exe --del\n");
    printf("\nオプション:\n");
    printf("  --mate <手数>   : 詰将棋の手数を指定 (3, 5, 7, 9, 11)\n");
    printf("  -r              : 手数をランダムに選択（-rows との併用不可）\n");
    printf("  -number <数>    : 抽出件数を指定 (2〜50)。省略時は1件\n");
    printf("  -rows <行指定>  : 抽出する行番号/範囲を指定 (最大50行、重複は自動除外)\n");
    printf("                    例: 874321, 1-10, 5-, -20, 3,8-12\n");
    printf("  -o              : 1局面抽出時のみ有効。保存したkifをShogiHomeで開く\n");
    printf("  --del           : 出力フォルダ (mate3, mate5, mate7, mate9, mate11, mate_random) を全削除\n");
    printf("  -v              : バージョン情報を表示\n");
    printf("  --help          : このヘルプを表示\n");

    printf("\n補足:\n");
    printf("  SFEN/KIF の保存は常に有効です。-f オプションは廃止されました。\n");
    printf("  -number と -rows を併用した場合は、指定された行の先頭から件数分を抽出します。\n");
    printf("  2局面以上を抽出する場合、クリップボードには最後に処理した局面が残ります。\n");
    printf("  -number や -rows により2局面以上を抽出する場合、-o は指定できません。\n");
}

void show_missing_mate_error(const char *program_name) {
    printf("エラー: --mate または -r を指定してください。\n\n");
    show_usage(program_name);
}
