/*
 * SFEN抽出＆クリップボードコピープログラム
 * SFEN extraction and clipboard copy program
 *
 * 作成日 / Created on: 2026-03-03 火曜日
 * 更新日 / Updated on: 2026-05-29 金曜日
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
 *    ├── mate3/                        (出力フォルダ：抽出時に自動作成)
 *    ├── mate5/
 *    ├── mate7/
 *    ├── mate9/
 *    ├── mate11/
 *    ├── mate_random/
 *   └── README.md
 *
 * 指定された手数の詰将棋ファイルから1行(SFEN)をランダムに抽出し、
 * 後手番の場合は盤面を反転して先手番にし、その結果をクリップボードにコピーします。
 * Randomly extracts one SFEN line from the specified mate file,
 * normalizes white-to-move positions by board flip, and copies the result to the clipboard.
 *
 *  extract_sfen.exe --mate <3|5|7|9|11> [-number <2-50>] [-rows <行指定>] [-o]
 *  extract_sfen.exe -r [-number <2-50>] [-o]
 *  extract_sfen.exe --del
 *  extract_sfen.exe -v | --help
 */

#include "clipboard.h"
#include "help.h"
#include "output_cleanup.h"
#include "output_save.h"
#include "random.h"
#include "sfen.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// 定数定義
#define LINE_BUFFER_SIZE 512
#define MAX_EXTRACT_COUNT 50
#define ROWS_ARG_BUFFER_SIZE 1024

static int file_exists_readable(const char *path) {
    FILE *f = NULL;
    if (fopen_s(&f, path, "r") == 0 && f) {
        fclose(f);
        return 1;
    }
    return 0;
}

// 詰将棋データファイルのパスを解決する。
// 実行ファイルのあるディレクトリを基準に数階層さかのぼって探し、
// 見つからなければカレントディレクトリ基準でも探す（後方互換）。
static int resolve_input_path(const char *mate_num, char *out, size_t out_size) {
    const char *rel_dirs[] = {
        "mate3_5_7_9_11",
        "..\\mate3_5_7_9_11",
        "..\\..\\mate3_5_7_9_11",
        "..\\..\\..\\mate3_5_7_9_11",
        NULL
    };

    char  exe_dir[MAX_PATH] = { 0 };
    DWORD len = GetModuleFileNameA(NULL, exe_dir, (DWORD)sizeof(exe_dir));
    if (len > 0 && len < sizeof(exe_dir)) {
        char *slash = strrchr(exe_dir, '\\');
        if (slash) {
            *slash = '\0';
        } else {
            exe_dir[0] = '\0';
        }
    } else {
        exe_dir[0] = '\0';
    }

    // 実行ファイル基準
    for (int i = 0; exe_dir[0] != '\0' && rel_dirs[i] != NULL; i++) {
        if (sprintf_s(out, out_size, "%s\\%s\\mate%s.sfen", exe_dir, rel_dirs[i], mate_num) > 0 &&
            file_exists_readable(out)) {
            return 1;
        }
    }

    // カレントディレクトリ基準（後方互換）
    for (int i = 0; rel_dirs[i] != NULL; i++) {
        if (sprintf_s(out, out_size, "%s\\mate%s.sfen", rel_dirs[i], mate_num) > 0 &&
            file_exists_readable(out)) {
            return 1;
        }
    }

    return 0;
}

static int parse_positive_uint(const char *text, unsigned int *value) {
    // strtoul は先頭の空白・符号（+/-）を受理してしまうため、明示的に拒否する
    const char *cursor = text;
    while (*cursor && isspace((unsigned char)*cursor)) {
        cursor++;
    }
    if (*cursor == '+' || *cursor == '-') {
        return 0;
    }

    char *end_ptr = NULL;
    unsigned long parsed = strtoul(text, &end_ptr, 10);

    if (text == end_ptr || *end_ptr != '\0' || parsed == 0 || parsed > UINT_MAX) {
        return 0;
    }

    *value = (unsigned int)parsed;
    return 1;
}

static void trim_whitespace(char *text) {
    size_t start = 0;
    size_t len = strlen(text);
    while (start < len && isspace((unsigned char)text[start])) {
        start++;
    }

    size_t end = len;
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }

    if (start > 0 || end < len) {
        memmove(text, text + start, end - start);
        text[end - start] = '\0';
    }
}

static int add_row_if_missing(unsigned int *rows, int *row_count, unsigned int row) {
    if (*row_count >= MAX_EXTRACT_COUNT) {
        return 0;
    }

    for (int i = 0; i < *row_count; i++) {
        if (rows[i] == row) {
            return 1;
        }
    }

    rows[*row_count] = row;
    (*row_count)++;
    return 1;
}

static int append_row_range(unsigned int *rows,
                            int          *row_count,
                            unsigned int  start,
                            unsigned int  end) {
    if (start == 0 || end == 0 || start > end) {
        return 0;
    }

    for (unsigned int row = start; row <= end; row++) {
        if (!add_row_if_missing(rows, row_count, row)) {
            return 0;
        }
    }

    return 1;
}

static int parse_rows_argument(const char *arg,
                               unsigned int max_line,
                               unsigned int *rows,
                               int          *row_count) {
    char buffer[ROWS_ARG_BUFFER_SIZE];
    if (strcpy_s(buffer, sizeof(buffer), arg) != 0) {
        return 0;
    }

    *row_count = 0;
    char *context = NULL;
    char *token = strtok_s(buffer, ",", &context);

    while (token != NULL) {
        trim_whitespace(token);
        if (*token == '\0') {
            return 0;
        }

        char *hyphen = strchr(token, '-');
        if (!hyphen) {
            unsigned int single_row = 0;
            if (!parse_positive_uint(token, &single_row) || single_row > max_line) {
                return 0;
            }
            if (!add_row_if_missing(rows, row_count, single_row)) {
                return 0;
            }
        } else {
            if (strchr(hyphen + 1, '-') != NULL) {
                return 0;
            }

            *hyphen = '\0';
            char *left = token;
            char *right = hyphen + 1;
            trim_whitespace(left);
            trim_whitespace(right);

            unsigned int start = 1;
            unsigned int end = max_line;

            if (*left != '\0') {
                if (!parse_positive_uint(left, &start)) {
                    return 0;
                }
            }
            if (*right != '\0') {
                if (!parse_positive_uint(right, &end)) {
                    return 0;
                }
            }

            if (start > max_line || end > max_line) {
                return 0;
            }

            if (!append_row_range(rows, row_count, start, end)) {
                return 0;
            }
        }

        token = strtok_s(NULL, ",", &context);
    }

    return *row_count > 0;
}

int main(int argc, char *argv[]) {
    char *mate_num = NULL;
    int   launch_shogihome = 0;
    int   random_mode = 0;
    int   delete_mode = 0;
    int   number = 1;
    int   number_specified = 0;
    int   rows_mode = 0;

    char rows_arg[ROWS_ARG_BUFFER_SIZE] = { 0 };

    unsigned int parsed_rows[MAX_EXTRACT_COUNT] = { 0 };
    int          parsed_row_count = 0;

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
        } else if (strcmp(argv[i], "-o") == 0) {
            launch_shogihome = 1;
        } else if (strcmp(argv[i], "--del") == 0) {
            delete_mode = 1;
        } else if (strcmp(argv[i], "-number") == 0 && i + 1 < argc) {
            unsigned int parsed_number = 0;
            if (!parse_positive_uint(argv[i + 1], &parsed_number) || parsed_number < 2 || parsed_number > 50) {
                fprintf(stderr, "エラー: -number は 2 から 50 の範囲で指定してください。\n");
                return 1;
            }
            number = (int)parsed_number;
            number_specified = 1;
            i++;
        } else if (strcmp(argv[i], "-rows") == 0 && i + 1 < argc) {
            if (strcpy_s(rows_arg, sizeof(rows_arg), argv[i + 1]) != 0) {
                fprintf(stderr, "エラー: -rows 引数が長すぎます。\n");
                return 1;
            }
            if (rows_arg[0] == '\0') {
                fprintf(stderr, "エラー: -rows の指定が空です。\n");
                return 1;
            }
            rows_mode = 1;
            i++;
        } else if (strcmp(argv[i], "-f") == 0) {
            fprintf(stderr, "エラー: -f オプションは廃止されました。ファイル保存は常に有効です。\n");
            return 1;
        } else {
            fprintf(stderr, "エラー: 不明なオプション '%s' です。\n", argv[i]);
            show_usage(argv[0]);
            return 1;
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

    // 副作用（手数のランダム選択・メッセージ表示）の前に併用不可を検証する
    if (random_mode && rows_mode) {
        fprintf(stderr, "エラー: ランダム指定（-r）のときは行指定（-rows）は使用できません。\n");
        return 1;
    }

    // -r モード：手数をランダムに選択
    if (random_mode) {
        const char *valid_mates[] = { "3", "5", "7", "9", "11" };
        int         selected_index = rand32_safe(5);
        mate_num = (char *)valid_mates[selected_index];
        printf("ランダムに手数を選択しました。頑張って！\n");
    }

    if (mate_num == NULL) {
        show_missing_mate_error(argv[0]);
        return 1;
    }

    unsigned int target_rows[MAX_EXTRACT_COUNT] = { 0 };
    int          target_count = 0;

    if (!rows_mode) {
        target_count = number;
    }

    if (target_count < 0 || target_count > MAX_EXTRACT_COUNT) {
        fprintf(stderr, "エラー: 抽出数が無効です。\n");
        return 1;
    }

    char filename[MAX_PATH];
    if (!resolve_input_path(mate_num, filename, sizeof(filename))) {
        fprintf(stderr,
                "エラー: データファイル mate%s.sfen が見つかりません（mate3_5_7_9_11 フォルダを確認してください）。\n",
                mate_num);
        return 1;
    }

    char         selected_lines[MAX_EXTRACT_COUNT][LINE_BUFFER_SIZE] = { 0 };
    unsigned int selected_line_nums[MAX_EXTRACT_COUNT] = { 0 };
    char         current_line[LINE_BUFFER_SIZE];
    unsigned int line_count = 0;
    FILE        *file = NULL;

    if (rows_mode) {
        // 行指定モード：総行数を数えてから対象行を抽出（2パス）
        if (fopen_s(&file, filename, "r") != 0 || !file) {
            fprintf(stderr, "エラー: ファイル '%s' を開けません\n", filename);
            return 1;
        }
        while (fgets(current_line, sizeof(current_line), file)) {
            line_count++;
        }
        fclose(file);

        if (line_count == 0) {
            fprintf(stderr, "エラー: ファイル '%s' が空です。\n", filename);
            return 1;
        }

        if (!parse_rows_argument(rows_arg, line_count, parsed_rows, &parsed_row_count)) {
            fprintf(stderr,
                    "エラー: -rows は 行番号/範囲 を指定してください（例: 1-10, 5-, -20, 3,8-12）。最大50行。\n");
            return 1;
        }

        if (number_specified && number > parsed_row_count) {
            fprintf(stderr, "エラー: -number が -rows で指定された行数を超えています。\n");
            return 1;
        }

        target_count = number_specified ? number : parsed_row_count;
        for (int i = 0; i < target_count; i++) {
            target_rows[i] = parsed_rows[i];
        }

        if (launch_shogihome && target_count != 1) {
            fprintf(stderr, "エラー: -o オプションは 1局面抽出時のみ指定できます。\n");
            return 1;
        }

        if (fopen_s(&file, filename, "r") != 0 || !file) {
            fprintf(stderr, "エラー: ファイル '%s' を再度開けません\n", filename);
            return 1;
        }

        int          found_count = 0;
        unsigned int current_line_num = 0;
        while (fgets(current_line, sizeof(current_line), file)) {
            current_line_num++;
            for (int i = 0; i < target_count; i++) {
                if (target_rows[i] == current_line_num && selected_line_nums[i] == 0) {
                    strcpy_s(selected_lines[i], sizeof(selected_lines[i]), current_line);
                    selected_line_nums[i] = current_line_num;
                    found_count++;
                    break;
                }
            }
            if (found_count == target_count) {
                break;
            }
        }
        fclose(file);

        if (found_count != target_count) {
            fprintf(stderr, "エラー: 指定された行の抽出に失敗しました。\n");
            return 1;
        }
    } else {
        // ランダム抽出：リザーバーサンプリングで1パス処理（総行数も同時に取得）
        if (launch_shogihome && target_count != 1) {
            fprintf(stderr, "エラー: -o オプションは 1局面抽出時のみ指定できます。\n");
            return 1;
        }

        if (fopen_s(&file, filename, "r") != 0 || !file) {
            fprintf(stderr, "エラー: ファイル '%s' を開けません\n", filename);
            return 1;
        }
        while (fgets(current_line, sizeof(current_line), file)) {
            line_count++;
            if ((int)line_count <= target_count) {
                int idx = (int)line_count - 1;
                strcpy_s(selected_lines[idx], sizeof(selected_lines[idx]), current_line);
                selected_line_nums[idx] = line_count;
            } else {
                // [0, line_count-1] の一様乱数。target_count 未満なら置換する
                unsigned int j = rand32_safe(line_count);
                if ((int)j < target_count) {
                    strcpy_s(selected_lines[j], sizeof(selected_lines[j]), current_line);
                    selected_line_nums[j] = line_count;
                }
            }
        }
        fclose(file);

        if (line_count == 0) {
            fprintf(stderr, "エラー: ファイル '%s' が空です。\n", filename);
            return 1;
        }
        if ((int)line_count < target_count) {
            fprintf(stderr,
                    "エラー: 行数(%u)が抽出数(%d)より少ないため抽出できません。\n",
                    line_count,
                    target_count);
            return 1;
        }
    }

    for (int i = 0; i < target_count; i++) {
        size_t len = strcspn(selected_lines[i], "\r\n");
        selected_lines[i][len] = '\0';
        flip_sfen_if_white(selected_lines[i], sizeof(selected_lines[i]));

        if (!copyToClipboard(selected_lines[i])) {
            fprintf(stderr, "警告: クリップボードへのコピーに失敗しました。\n");
        }

        if (!save_extracted_files(mate_num,
                                  random_mode,
                                  selected_lines[i],
                                  selected_line_nums[i],
                                  launch_shogihome)) {
            return 1;
        }

        if (!random_mode) {
            printf("ファイル: %s (全%u行)\n", filename, line_count);
        }
        printf("SFEN    : \n%s\n", selected_lines[i]);
        printf("=> クリップボードにコピーしました。\n");
    }

    return 0;
}
