/*
 * output_cleanup.c
 * 出力フォルダ削除モジュール / Output directory cleanup module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 2026-03-03 火曜日
 */

#include "output_cleanup.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

// 出力フォルダを再帰的に削除する
static int delete_directory_recursive(const char *dir_path) {
    char search_path[MAX_PATH];
    if (sprintf_s(search_path, sizeof(search_path), "%s\\*", dir_path) < 0) {
        return 0;
    }

    WIN32_FIND_DATAA find_data;
    HANDLE           hfind = FindFirstFileA(search_path, &find_data);
    if (hfind != INVALID_HANDLE_VALUE) {
        do {
            if (strcmp(find_data.cFileName, ".") == 0 || strcmp(find_data.cFileName, "..") == 0) {
                continue;
            }

            char child_path[MAX_PATH];
            if (sprintf_s(child_path, sizeof(child_path), "%s\\%s", dir_path, find_data.cFileName) < 0) {
                FindClose(hfind);
                return 0;
            }

            if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (!delete_directory_recursive(child_path)) {
                    FindClose(hfind);
                    return 0;
                }
            } else {
                if (!DeleteFileA(child_path)) {
                    FindClose(hfind);
                    return 0;
                }
            }
        } while (FindNextFileA(hfind, &find_data));
        FindClose(hfind);
    } else {
        DWORD err = GetLastError();
        if (err == ERROR_PATH_NOT_FOUND || err == ERROR_FILE_NOT_FOUND) {
            return 1;
        }
        return 0;
    }

    if (!RemoveDirectoryA(dir_path)) {
        DWORD err = GetLastError();
        if (err == ERROR_PATH_NOT_FOUND) {
            return 1;
        }
        return 0;
    }

    return 1;
}

int delete_output_directories(void) {
    const char *output_dirs[] = { "mate3", "mate5", "mate7", "mate9", "mate11", "mate_random", NULL };
    int         deleted_any = 0;

    for (int i = 0; output_dirs[i] != NULL; i++) {
        DWORD attrs = GetFileAttributesA(output_dirs[i]);
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            continue;
        }
        if (!(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
            continue;
        }

        if (!delete_directory_recursive(output_dirs[i])) {
            fprintf(stderr, "エラー: 出力フォルダ '%s' の削除に失敗しました\n", output_dirs[i]);
            return 0;
        }
        printf("削除しました: %s\n", output_dirs[i]);
        deleted_any = 1;
    }

    if (!deleted_any) {
        printf("削除対象の出力フォルダは見つかりませんでした。\n");
    }

    return 1;
}
