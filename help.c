/*
 * help.c
 * ヘルプ表示モジュール / Help display module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 2026-03-03 火曜日
 */

#include "help.h"
#include <stdio.h>

#define VERSION_STRING "extract_sfen version 1.0.0 / 國學 将棋部 祐太"

void show_version(void) {
    printf("%s\n", VERSION_STRING);
}

void show_usage(const char *program_name) {
    printf("使い方: %s --mate <手数> [-f] [-o]\n", program_name);
    printf("使い方: %s -r\n", program_name);
    printf("使い方: %s --del\n", program_name);
    printf("\nオプション:\n");
    printf("  --mate <手数>   : 詰将棋の手数を指定 (例: 3, 5, 7, 9, 11)\n");
    printf("  -r              : 手数をランダムに選択してShogiHomeで開く（-f, -o 自動有効化）\n");
    printf("  -f              : 抽出したSFENとkif(UTF-8)ファイルを保存\n");
    printf("  -o              : 生成したkifファイルをShogiHomeで開く\n");
    printf("  --del           : 出力フォルダ (mate3, mate5, mate7, mate9, mate11, mate_random) を全削除\n");
    printf("  -v              : バージョン情報を表示\n");
    printf("  --help          : このヘルプを表示\n");
    
    printf("\n詰将棋データについて:\n");
    printf("  本ツールは、やねうら王氏が公開している詰将棋データセットを使用します。\n");
    printf("  データソース: https://yaneuraou.yaneu.com/2020/12/25/christmas-present/\n");
    printf("  (クリスマスプレゼントに詰将棋500万問を謹呈)\n");
    
    printf("\n各ファイルの棋譜数:\n");
    printf("  mate3.sfen  :  998,404問\n");
    printf("  mate5.sfen  :  998,824問\n");
    printf("  mate7.sfen  :  999,071問\n");
    printf("  mate9.sfen  :  999,672問\n");
    printf("  mate11.sfen :  999,998問\n");
    printf("  合計        : 4,995,969問\n");
    
    printf("\nディレクトリ構成:\n");
    printf("  詰将棋/\n");
    printf("  ├── mate3_5_7_9_11/          ← 詰将棋データフォルダ\n");
    printf("  │   ├── mate3.sfen\n");
    printf("  │   ├── mate5.sfen\n");
    printf("  │   ├── mate7.sfen\n");
    printf("  │   ├── mate9.sfen\n");
    printf("  │   └── mate11.sfen\n");
    printf("  └── extract_sfen/            ← 本ツールフォルダ\n");
    printf("      ├── bin/\n");
    printf("      │   └── extract_sfen.exe\n");
    printf("      ├── mate3/               (出力フォルダ: -f オプション使用時に自動作成)\n");
    printf("      ├── mate5/\n");
    printf("      ├── mate7/\n");
    printf("      ├── mate9/\n");
    printf("      ├── mate11/\n");
    printf("      ├── mate_random/        （ランダムモードの出力フォルダ）\n");
    printf("      └── README.md\n");
    
    printf("\n出力フォルダについて:\n");
    printf("  -f または -o オプションを使用すると、以下のフォルダに出力ファイルが保存されます:\n");
    printf("\n  【通常モード（--mate 指定時）】\n");
    printf("    フォルダ: mate<手数>/ (例: mate3/, mate5/, ...)\n");
    printf("    ファイル: mate<手数>_Line<行番号>.sfen / .kif\n");
    printf("    例: mate7_Line874321.sfen, mate7_Line874321.kif\n");
    printf("\n  【ランダムモード（-r 指定時）】\n");
    printf("    フォルダ: mate_random/\n");
    printf("    ファイル: mate_random_Line<行番号>.sfen / .kif\n");
    printf("    例: mate_random_Line874321.sfen, mate_random_Line874321.kif\n");
    printf("    (手数がファイル名に含まれないため、解く前に難易度が分かりません)\n");
    printf("\n  これらの出力ファイルは練習後に不要であれば削除可能です。\n");
    printf("  まとめて削除する場合は --del オプションを使用してください。\n");
}

void show_missing_mate_error(const char *program_name) {
    printf("エラー: --mate オプションは必須です。\n\n");
    show_usage(program_name);
}
