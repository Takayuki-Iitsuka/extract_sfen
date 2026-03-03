/*
 * help.c
 * ヘルプ表示モジュール / Help display module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#include "help.h"
#include <stdio.h>

#define VERSION_STRING "Iitsuka extract_sfen version 1.0.0"

void show_version(void) {
    printf("%s\n", VERSION_STRING);
}

void show_usage(const char *program_name) {
    printf("使い方: %s --mate <手数> [-f] [-o]\n", program_name);
    printf("\nオプション:\n");
    printf("  --mate <手数>   : 詰将棋の手数を指定 (例: 3, 5, 7, 9, 11)\n");
    printf("  -f              : 抽出したSFENとkif(UTF-8)ファイルを保存\n");
    printf("  -o              : 生成したkifファイルをShogiHomeで開く\n");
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
    printf("      ├── src/\n");
    printf("      ├── mate3/               (出力フォルダ: -f オプション使用時に自動作成)\n");
    printf("      ├── mate5/\n");
    printf("      ├── mate7/\n");
    printf("      ├── mate9/\n");
    printf("      ├── mate11/\n");
    printf("      └── README.md\n");
    
    printf("\n出力フォルダについて:\n");
    printf("  -f または -o オプションを使用すると、mate<手数>/ フォルダに以下が保存されます:\n");
    printf("    - mate<手数>_Line<行番号>.sfen (SFEN形式)\n");
    printf("    - mate<手数>_Line<行番号>.kif  (KIF形式: ShogiHomeで表示可能)\n");
    printf("  これらの出力ファイルは練習後に不要であれば削除可能です。\n");
}

void show_missing_mate_error(const char *program_name) {
    printf("エラー: --mate オプションは必須です。\n\n");
    show_usage(program_name);
}
