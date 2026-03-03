/*
 * SFEN抽出＆クリップボードコピープログラム
 * SFEN extraction and clipboard copy program
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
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
 */

#include "clipboard.h"
#include "help.h"
#include "kif.h"
#include "random.h"
#include "sfen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// 定数定義
#define FILENAME_SIZE 256
#define LINE_BUFFER_SIZE 512
#define DIR_NAME_SIZE 64
#define COMMAND_BUFFER_SIZE 2048

int main(int argc, char *argv[]) {
    char *mate_num = NULL;
    int   save_file = 0;
    int   launch_shogihome = 0;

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
        } else if (strcmp(argv[i], "-f") == 0) {
            save_file = 1;
        } else if (strcmp(argv[i], "-o") == 0) {
            launch_shogihome = 1;
            save_file = 1;
        }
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
    unsigned int selected_line_num = 0;  // 抽出した行番号を保持する変数

    // Reservoir Sampling（リザーバーサンプリング）
    while (fgets(current_line, sizeof(current_line), file)) {
        count++;
        if (rand32_safe(count) == 0) {
            strcpy_s(selected_line, sizeof(selected_line), current_line);
            selected_line_num = count;  // 上書き時に行番号を記録
        }
    }
    fclose(file);

    if (count == 0) {
        fprintf(stderr, "エラー: ファイル '%s' が空です。\n", filename);
        return 1;
    }

    // 改行文字の削除
    size_t len = strcspn(selected_line, "\r\n");
    selected_line[len] = '\0';

    // 後手番の場合は盤面を反転して先手番にする
    flip_sfen_if_white(selected_line, sizeof(selected_line));

    // クリップボードにコピー
    if (!copyToClipboard(selected_line)) {
        fprintf(stderr, "警告: クリップボードへのコピーに失敗しました。\n");
    }

    // -fオプション指定時のファイル保存処理
    if (save_file) {
        // mate_numの妥当性チェック（詰将棋は3,5,7,9,11のみ有効）
        const char *valid_mates[] = { "3", "5", "7", "9", "11", NULL };
        int         valid = 0;
        for (int i = 0; valid_mates[i] != NULL; i++) {
            if (strcmp(mate_num, valid_mates[i]) == 0) {
                valid = 1;
                break;
            }
        }
        if (!valid) {
            fprintf(stderr, "エラー: 無効な手数 '%s' です。3, 5, 7, 9, 11のいずれかを指定してください。\n", mate_num);
            return 1;
        }

        char dir_name[DIR_NAME_SIZE];
        if (sprintf_s(dir_name, sizeof(dir_name), "mate%s", mate_num) < 0) {
            fprintf(stderr, "エラー: ディレクトリ名の生成に失敗しました\n");
            return 1;
        }
        if (!CreateDirectoryA(dir_name, NULL)) {
            // ディレクトリ作成失敗（既に存在する場合は無視）
            if (GetLastError() != ERROR_ALREADY_EXISTS) {
                fprintf(stderr, "エラー: ディレクトリ '%s' を作成できません\n", dir_name);
                return 1;
            }
        }

        char out_filename[FILENAME_SIZE];
        if (sprintf_s(out_filename,
            sizeof(out_filename),
            "%s\\mate%s_Line%u.sfen",
            dir_name,
            mate_num,
            selected_line_num) < 0) {
            fprintf(stderr, "エラー: 出力ファイル名の生成に失敗しました\n");
            return 1;
        }

        FILE *fp = NULL;
        if (fopen_s(&fp, out_filename, "w") == 0 && fp) {
            fprintf(fp, "%s", selected_line);
            fclose(fp);
            printf("ファイルに保存しました: %s\n", out_filename);

            // KIFファイルも保存
            char kif_filename[FILENAME_SIZE];
            strcpy_s(kif_filename, sizeof(kif_filename), out_filename);
            char *ext = strrchr(kif_filename, '.');
            if (ext) {
                size_t remaining = sizeof(kif_filename) - (size_t)(ext - kif_filename);
                strcpy_s(ext, remaining, ".kif");
            } else {
                strcat_s(kif_filename, sizeof(kif_filename), ".kif");
            }
            save_as_kif(kif_filename, selected_line);

            if (launch_shogihome) {
                char  full_path[MAX_PATH];
                char *file_part = NULL;
                if (GetFullPathNameA(kif_filename, sizeof(full_path), full_path, &file_part) == 0) {
                    strcpy_s(full_path, sizeof(full_path), kif_filename);
                }

                char   shogihome_path[MAX_PATH];
                char   local_app_data[MAX_PATH];
                size_t required_size = 0;
                if (getenv_s(&required_size, local_app_data, sizeof(local_app_data), "LOCALAPPDATA") == 0 &&
                    required_size > 0) {
                    sprintf_s(shogihome_path,
                              sizeof(shogihome_path),
                              "%s\\Programs\\electron-shogi\\ShogiHome.exe",
                              local_app_data);
                } else {
                    strcpy_s(shogihome_path, sizeof(shogihome_path), "ShogiHome.exe");
                }

                // 既存のShogiHomeプロセスを終了（多重起動防止）
                system("taskkill /F /IM ShogiHome.exe >nul 2>&1");

                char cmd[COMMAND_BUFFER_SIZE];
                if (sprintf_s(cmd, sizeof(cmd), "start \"\" \"%s\" \"%s\"", shogihome_path, full_path) < 0) {
                    fprintf(stderr, "エラー: コマンド文字列の生成に失敗しました\n");
                } else if (system(cmd) != 0) {
                    fprintf(stderr, "警告: ShogiHomeの起動に失敗しました\n");
                }
            }
        } else {
            fprintf(stderr, "エラー: ファイル '%s' に保存できません\n", out_filename);
        }
    }

    // 実行結果の出力（抽出した行番号も含む）
    printf("ファイル: %s (全%u行)\n", filename, count);
    printf("行番号  : %u\n", selected_line_num);  // 抽出した行番号を出力
    printf("SFEN    : \n%s\n", selected_line);
    printf("=> クリップボードにコピーしました。\n");

    return 0;
}
