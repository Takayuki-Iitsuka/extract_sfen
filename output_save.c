/*
 * output_save.c
 * 出力保存・ShogiHome起動モジュール / Output save and ShogiHome launch module
 *
 * 作成日 / Created on: 2026-03-03 火曜日
 * 更新日 / Updated on: 2026-05-29 金曜日
 */

#include "output_save.h"
#include "kif.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <tlhelp32.h>

#define FILENAME_SIZE 256
#define DIR_NAME_SIZE 64
#define COMMAND_BUFFER_SIZE 2048

// 指定した実行ファイルが起動中かどうかを調べる
static int is_process_running(const wchar_t *exe_name) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);
    int found = 0;
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, exe_name) == 0) {
                found = 1;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return found;
}

static int is_valid_mate_num(const char *mate_num) {
    const char *valid_mates[] = { "3", "5", "7", "9", "11", NULL };
    for (int i = 0; valid_mates[i] != NULL; i++) {
        if (strcmp(mate_num, valid_mates[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int save_extracted_files(const char *mate_num,
                        int         random_mode,
                        const char *selected_line,
                        unsigned int selected_line_num,
                        int         launch_shogihome) {
    if (!is_valid_mate_num(mate_num)) {
        fprintf(stderr, "エラー: 無効な手数 '%s' です。3, 5, 7, 9, 11のいずれかを指定してください。\n", mate_num);
        return 0;
    }

    char dir_name[DIR_NAME_SIZE];
    if (random_mode) {
        if (sprintf_s(dir_name, sizeof(dir_name), "mate_random") < 0) {
            fprintf(stderr, "エラー: ディレクトリ名の生成に失敗しました\n");
            return 0;
        }
    } else {
        if (sprintf_s(dir_name, sizeof(dir_name), "mate%s", mate_num) < 0) {
            fprintf(stderr, "エラー: ディレクトリ名の生成に失敗しました\n");
            return 0;
        }
    }

    if (!CreateDirectoryA(dir_name, NULL)) {
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            fprintf(stderr, "エラー: ディレクトリ '%s' を作成できません\n", dir_name);
            return 0;
        }
    }

    char out_filename[FILENAME_SIZE];
    if (random_mode) {
        if (sprintf_s(out_filename,
                      sizeof(out_filename),
                      "%s\\mate_random_Line%u.sfen",
                      dir_name,
                      selected_line_num) < 0) {
            fprintf(stderr, "エラー: 出力ファイル名の生成に失敗しました\n");
            return 0;
        }
    } else {
        if (sprintf_s(out_filename,
                      sizeof(out_filename),
                      "%s\\mate%s_Line%u.sfen",
                      dir_name,
                      mate_num,
                      selected_line_num) < 0) {
            fprintf(stderr, "エラー: 出力ファイル名の生成に失敗しました\n");
            return 0;
        }
    }

    FILE *fp = NULL;
    if (fopen_s(&fp, out_filename, "w") != 0 || !fp) {
        fprintf(stderr, "エラー: ファイル '%s' に保存できません\n", out_filename);
        return 0;
    }

    fprintf(fp, "%s", selected_line);
    fclose(fp);
    printf("ファイルに保存しました: %s\n", out_filename);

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

        // 起動中の場合のみ既存プロセスを終了する
        if (is_process_running(L"ShogiHome.exe")) {
            system("taskkill /F /IM ShogiHome.exe >nul 2>&1");
        }

        char cmd[COMMAND_BUFFER_SIZE];
        if (sprintf_s(cmd, sizeof(cmd), "start \"\" \"%s\" \"%s\"", shogihome_path, full_path) < 0) {
            fprintf(stderr, "エラー: コマンド文字列の生成に失敗しました\n");
            return 0;
        }
        if (system(cmd) != 0) {
            fprintf(stderr, "警告: ShogiHomeの起動に失敗しました\n");
        }
    }

    return 1;
}
