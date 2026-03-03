/*
 * SFEN抽出＆クリップボードコピープログラム
 * SFEN extraction and clipboard copy program
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 2026-03-03 火曜日
 *
 * やねうら王公式からクリスマスプレゼントに詰将棋500万問を謹呈
 * 5 million tsume-shogi problems published by YaneuraOu as a Christmas gift
 * https://yaneuraou.yaneu.com/2020/12/25/christmas-present/
 *
 *詰将棋/
 *├── mate3_5_7_9_11/          ← 詰将棋データフォルダ
 *│   ├── mate3.sfen
 *│   ├── mate5.sfen
 *│   ├── mate7.sfen
 *│   ├── mate9.sfen
 *│   └── mate11.sfen
 *└── extract_sfen/            ← 本ツールフォルダ
 *    ├── bin/
 *    │   └── extract_sfen.exe          (ビルド後の実行ファイル)
 *    ├── src/
 *    │   └── extract_sfen.c
 *    ├── mate3/                        (出力フォルダ：-f オプション使用時に自動作成)
 *    ├── mate5/
 *    ├── mate7/
 *    ├── mate9/
 *    ├── mate11/
 *   └── README.md
 *
 * 指定された手数の詰将棋ファイルから1行(SFEN)をランダムに抽出し、
 * 後手番の場合は盤面を反転して先手番にし、その結果をクリップボードにコピーします。
 * Randomly extracts one SFEN line from the specified mate file,
 * normalizes white-to-move positions by board flip, and copies the result to the clipboard.
 *
 *  .\bin\extract_sfen.exe --mate <手数> [-f] [-o]
 *  .\bin\extract_sfen.exe -r
 *  .\bin\extract_sfen.exe --del
 */

#include "clipboard.h"
#include "help.h"
#include "output_cleanup.h"
#include "output_save.h"
#include "random.h"
#include "sfen.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

// 定数定義
#define FILENAME_SIZE 256
#define LINE_BUFFER_SIZE 512

int main(int argc, char *argv[]) {
    char *mate_num = NULL;
    int   save_file = 0;
    int   launch_shogihome = 0;
    int   random_mode = 0;
    int   delete_mode = 0;

    // コンソール出力を UTF-8 に設定（日本語の文字化け対策）
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    // コマンドライン引数の解析
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            show_usage(argv[0]);
            return 0;
        }
        if (strcmp(argv[i], "-v") == 0) {
            show_version();
            return 0;
        }
        if (strcmp(argv[i], "--mate") == 0 && i + 1 < argc) {
            mate_num = argv[i + 1];
            i++;
        } else if (strcmp(argv[i], "-r") == 0) {
            random_mode = 1;
        } else if (strcmp(argv[i], "-f") == 0) {
            save_file = 1;
        } else if (strcmp(argv[i], "-o") == 0) {
            launch_shogihome = 1;
            save_file = 1;
        } else if (strcmp(argv[i], "--del") == 0) {
            delete_mode = 1;
        }
    }

    // --del: 出力フォルダ（mate3〜mate11, mate_random）を全削除して終了
    if (delete_mode) {
        if (!delete_output_directories()) {
            return 1;
        }
        printf("出力フォルダの削除が完了しました。\n");
        return 0;
    }

    // -r モード：手数をランダムに選択
    if (random_mode) {
        const char *valid_mates[] = { "3", "5", "7", "9", "11" };
        int         selected_index = rand32_safe(5);
        mate_num = (char *)valid_mates[selected_index];
        save_file = 1;
        launch_shogihome = 1;
        printf("ランダムに手数を選択しました。頑張って！\n");
    }

    if (mate_num == NULL) {
        show_missing_mate_error(argv[0]);
        return 1;
    }

    char filename[FILENAME_SIZE];
    if (sprintf_s(filename, sizeof(filename), "..\\mate3_5_7_9_11\\mate%s.sfen", mate_num) < 0) {
        fprintf(stderr, "エラー: ファイル名の生成に失敗しました\n");
        return 1;
    }

    FILE *file = NULL;
    if (fopen_s(&file, filename, "r") != 0 || !file) {
        fprintf(stderr, "エラー: ファイル '%s' を開けません\n", filename);
        return 1;
    }

    char         current_line[LINE_BUFFER_SIZE];
    char         selected_line[LINE_BUFFER_SIZE] = { 0 };
    unsigned int count = 0;
    unsigned int selected_line_num = 0;

    // Reservoir Sampling（リザーバーサンプリング）
    while (fgets(current_line, sizeof(current_line), file)) {
        count++;
        if (rand32_safe(count) == 0) {
            strcpy_s(selected_line, sizeof(selected_line), current_line);
            selected_line_num = count;
        }
    }
    fclose(file);

    if (count == 0) {
        fprintf(stderr, "エラー: ファイル '%s' が空です。\n", filename);
        return 1;
    }

    size_t len = strcspn(selected_line, "\r\n");
    selected_line[len] = '\0';

    flip_sfen_if_white(selected_line, sizeof(selected_line));

    if (!copyToClipboard(selected_line)) {
        fprintf(stderr, "警告: クリップボードへのコピーに失敗しました。\n");
    }

    if (save_file) {
        if (!save_extracted_files(mate_num, random_mode, selected_line, selected_line_num, launch_shogihome)) {
            return 1;
        }
    }

    printf("ファイル: %s (全%u行)\n", filename, count);
    printf("行番号  : %u\n", selected_line_num);
    printf("SFEN    : \n%s\n", selected_line);
    printf("=> クリップボードにコピーしました。\n");

    return 0;
}
