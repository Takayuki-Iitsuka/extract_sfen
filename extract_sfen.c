/*
* SFEN抽出・クリップボードコピープログラム
*
* 指定された手数の詰将棋ファイルからランダムに1行（SFEN）を抽出し、
* 後手番の場合は先手番になるように盤面を反転させ、
* 結果をクリップボードにコピーします。
*
*  .\bin\app.exe --mate 11
*/

#pragma warning(disable: 4819)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include <wincrypt.h>
#pragma comment(lib, "advapi32.lib")

// 暗号学的に安全な乱数生成（モジュロバイアス回避版）
static HCRYPTPROV g_hCryptProv = 0;
static int g_crypt_initialized = 0;

void cleanup_crypto(void) {
    if (g_hCryptProv) {
        CryptReleaseContext(g_hCryptProv, 0);
        g_hCryptProv = 0;
    }
}

unsigned int rand32_safe(unsigned int max) {
    if (max == 0) return 0;

    if (!g_crypt_initialized) {
        if (!CryptAcquireContext(&g_hCryptProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
            g_hCryptProv = 0;
        } else {
            atexit(cleanup_crypto);
        }
        g_crypt_initialized = 1;
    }

    unsigned int result;
    unsigned int range = UINT_MAX - (UINT_MAX % max);

    if (g_hCryptProv) {
        // モジュロバイアスを回避（rejection sampling）
        do {
            if (!CryptGenRandom(g_hCryptProv, sizeof(result), (BYTE*)&result)) {
                // フォールバック
                goto fallback;
            }
        } while (result >= range);
        return result % max;
    }

fallback:
    // CryptoAPIが使えない場合のフォールバック（高解像度タイマー使用）
    {
        static unsigned int seed = 0;
        if (seed == 0) {
            LARGE_INTEGER counter;
            QueryPerformanceCounter(&counter);
            seed = (unsigned int)(counter.QuadPart ^ (counter.QuadPart >> 32));
        }
        // xorshift32アルゴリズム（高品質な擬似乱数）
        // モジュロバイアス回避（rejection sampling）
        do {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            result = seed;
        } while (result >= range);
        return result % max;
    }
}

// クリップボードへのコピールーチン（戻り値：成功時1、失敗時0）
int copyToClipboard(const char *text) {
    if (!OpenClipboard(NULL))
        return 0;
    EmptyClipboard();

    size_t len = strlen(text) + 1;
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, len);
    if (hMem == NULL) {
        CloseClipboard();
        return 0;
    }

    void *pMem = GlobalLock(hMem);
    if (pMem == NULL) {
        GlobalFree(hMem);
        CloseClipboard();
        return 0;
    }

    memcpy(pMem, text, len);
    GlobalUnlock(hMem);

    if (!SetClipboardData(CF_TEXT, hMem)) {
        GlobalFree(hMem);
        CloseClipboard();
        return 0;
    }

    CloseClipboard();
    return 1;
}

// 盤面反転用のヘルパー関数（大文字・小文字を入れ替え）
char swap_case(char c) {
    if (c >= 'a' && c <= 'z')
        return (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z')
        return (char)(c - 'A' + 'a');
    return c;
}

// 後手番(w)のSFENを、盤面を180度回転させて先手番(b)にする関数
void flip_sfen_if_white(char *sfen, size_t sfen_size) {
    char board[512] = { 0 }, turn[16] = { 0 }, hand[128] = { 0 }, moves[16] = { 0 };

    // SFENを空白区切りで要素に分解（手数が省略されているケースも考慮）
    int parsed = sscanf_s(sfen, "%511s %15s %127s %15s", board, (unsigned)sizeof(board), turn, (unsigned)sizeof(turn), hand, (unsigned)sizeof(hand), moves, (unsigned)sizeof(moves));
    if (parsed >= 3) {
        if (strcmp(turn, "w") == 0) { // 後手番である場合のみ実行
            char new_board[512] = { 0 };
            int len = (int)strlen(board);
            int j = 0;

            // 1. 盤面の180度回転と駒の白黒反転（文字列を後ろから走査）
            for (int i = len - 1; i >= 0; ) {
                if (board[i] == '/') {
                    new_board[j++] = '/';
                    i--;
                } else if (board[i] >= '0' && board[i] <= '9') {
                    new_board[j++] = board[i];
                    i--;
                } else {
                    // 成り駒（+）の処理：元の文字列で直前（逆順なので後ろ）に '+' があるか確認
                    char piece = board[i];
                    i--;
                    int is_promoted = 0;
                    if (i >= 0 && board[i] == '+') {
                        is_promoted = 1;
                        i--;
                    }
                    if (is_promoted) {
                        new_board[j++] = '+';
                    }
                    new_board[j++] = swap_case(piece);
                }
            }
            new_board[j] = '\0';

            // 2. 持ち駒の白黒反転
            char new_hand[128] = { 0 };
            if (strcmp(hand, "-") == 0) {
                strcpy_s(new_hand, sizeof(new_hand), "-");
            } else {
                size_t hand_len = strlen(hand);
                for (size_t i = 0; i < hand_len && i < sizeof(new_hand) - 1; i++) {
                    new_hand[i] = swap_case(hand[i]);
                }
            }

            // 3. 文字列の再結合（手番を 'b' に強制）
            if (parsed == 4) {
                if (sprintf_s(sfen, sfen_size, "%s b %s %s", new_board, new_hand, moves) < 0) {
                    fprintf(stderr, "Error: Failed to format SFEN string\n");
                }
            } else {
                if (sprintf_s(sfen, sfen_size, "%s b %s", new_board, new_hand) < 0) {
                    fprintf(stderr, "Error: Failed to format SFEN string\n");
                }
            }
        }
    }
}

// UTF-8出力用のヘルパー関数
void write_utf8(FILE *fp, const wchar_t *wstr) {
    char buf[1024];
    if (!wstr)
        return;
    int len =
        WideCharToMultiByte(CP_UTF8, 0, wstr, -1, buf, sizeof(buf), NULL, NULL);
    if (len > 0) {
        fputs(buf, fp);
    }
}

// KIF形式保存用の持ち駒出力ヘルパー
void print_kif_hand(FILE *fp, const wchar_t *label, int *hand_counts) {
    const wchar_t *kanji_nums[] = { L"",     L"",     L"二",   L"三",   L"四",
        L"五",   L"六",   L"七",   L"八",   L"九",
        L"十",   L"十一", L"十二", L"十三", L"十四",
        L"十五", L"十六", L"十七", L"十八" };
    const wchar_t *kanji_pieces[] = { L"歩", L"香", L"桂", L"銀",
        L"金", L"角", L"飛" };
    // 表示順: 飛 角 金 銀 桂 香 歩
    int order[] = { 6, 5, 4, 3, 2, 1, 0 };

    write_utf8(fp, label);
    int has_piece = 0;
    for (int i = 0; i < 7; i++) {
        int idx = order[i];
        int cnt = hand_counts[idx];
        if (cnt > 0) {
            if (has_piece)
                write_utf8(fp, L"　");
            write_utf8(fp, kanji_pieces[idx]);
            if (cnt > 1 && cnt <= 18)
                write_utf8(fp, kanji_nums[cnt]);
            else if (cnt > 18)
                fprintf(fp, "%d", cnt);
            has_piece = 1;
        }
    }
    if (!has_piece)
        write_utf8(fp, L"なし");
    fprintf(fp, "\n");
}

// KIF形式(UTF-8)で保存する関数
void save_as_kif(const char *filename, const char *sfen) {
    FILE *fp = NULL;
    if (fopen_s(&fp, filename, "w") != 0 || !fp) {
        fprintf(stderr, "Error: Cannot save to file '%s'\n", filename);
        return;
    }

    // UTF-8 BOM (ShogiHomeなどのツールが読み込むために推奨)
    fprintf(fp, "\xEF\xBB\xBF");

    // ヘッダー
    fprintf(fp, "#KIF version=2.0 encoding=UTF-8\n");
    write_utf8(fp, L"手合割：その他\n");

    char board_str[512] = { 0 }, turn[8] = { 0 }, hand_str[128] = { 0 };
    // SFENの解析 (movesは無視)
    sscanf_s(sfen, "%511s %7s %127s", board_str, (unsigned)sizeof(board_str), turn, (unsigned)sizeof(turn), hand_str, (unsigned)sizeof(hand_str));

    // 持ち駒の解析
    // 0:Sente, 1:Gote. Indices: 0:P, 1:L, 2:N, 3:S, 4:G, 5:B, 6:R
    int hands[2][7] = { 0 };
    const char *piece_chars = "PLNSGBR";

    if (strcmp(hand_str, "-") != 0) {
        int count = 0;
        for (size_t i = 0; hand_str[i] != '\0'; i++) {
            if (hand_str[i] >= '0' && hand_str[i] <= '9') {
                count = count * 10 + (hand_str[i] - '0');
            } else {
                if (count == 0)
                    count = 1;
                char p = hand_str[i];
                int owner = (p >= 'a' && p <= 'z') ? 1 : 0; // 0=Sente, 1=Gote
                if (owner)
                    p = (char)(p - 'a' + 'A');

                const char *ptr = strchr(piece_chars, p);
                if (ptr) {
                    hands[owner][ptr - piece_chars] += count;
                }
                count = 0;
            }
        }
    }

    print_kif_hand(fp, L"後手の持駒：", hands[1]);

    // 盤面出力
    write_utf8(fp, L"  ９ ８ ７ ６ ５ ４ ３ ２ １\n");
    fprintf(fp, "+---------------------------+\n");

    const wchar_t *kanji_row_nums[] = { L"一", L"二", L"三", L"四", L"五",
        L"六", L"七", L"八", L"九" };
    int row = 0;

    fprintf(fp, "|");
    for (size_t i = 0; board_str[i] != '\0'; i++) {
        char c = board_str[i];
        if (c == '/') {
            fprintf(fp, "|");
            write_utf8(fp, kanji_row_nums[row]);
            fprintf(fp, "\n|");
            row++;
            continue;
        }
        if (c >= '1' && c <= '9') {
            int spaces = c - '0';
            for (int k = 0; k < spaces; k++)
                write_utf8(fp, L" ・");
            continue;
        }
        int promoted = 0;
        if (c == '+') {
            promoted = 1;
            i++;
            c = board_str[i];
        }
        int owner = (c >= 'a' && c <= 'z') ? 1 : 0; // 1=Gote
        char p_upper = owner ? (char)(c - 'a' + 'A') : c;
        const wchar_t *p_str = L"?";
        if (p_upper == 'P')
            p_str = promoted ? L"と" : L"歩";
        else if (p_upper == 'L')
            p_str = promoted ? L"杏" : L"香";
        else if (p_upper == 'N')
            p_str = promoted ? L"圭" : L"桂";
        else if (p_upper == 'S')
            p_str = promoted ? L"全" : L"銀";
        else if (p_upper == 'G')
            p_str = L"金";
        else if (p_upper == 'B')
            p_str = promoted ? L"馬" : L"角";
        else if (p_upper == 'R')
            p_str = promoted ? L"龍" : L"飛";
        else if (p_upper == 'K')
            p_str = L"玉";

        if (owner)
            fprintf(fp, "v");
        else
            fprintf(fp, " ");
        write_utf8(fp, p_str);
    }
    fprintf(fp, "|");
    write_utf8(fp, kanji_row_nums[row]);
    fprintf(fp, "\n");
    fprintf(fp, "+---------------------------+\n");

    print_kif_hand(fp, L"先手の持駒：", hands[0]);

    write_utf8(fp, L"先手番\n");
    write_utf8(fp, L"手数----指手---------消費時間--\n");
    fclose(fp);
    printf("Saved to file: %s\n", filename);
}

int main(int argc, char *argv[]) {
    char *mate_num = NULL;
    int save_file = 0;
    int launch_shogihome = 0;

    // 引数の解析
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s --mate <number> [-f]\n", argv[0]);
            printf("\nOptions:\n");
            printf("  --mate <number> : 詰将棋の手数を指定します (例: 3, 5, 7, 9, "
                   "11)\n");
            printf(
                "  -f              : 抽出したSFENとkif(UTF-8)ファイルを保存します\n");
            printf(
                "  -o              : 生成されたkifファイルをShogiHomeで開きます\n");
            printf("  --help          : このヘルプを表示します\n");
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
        fprintf(stderr, "Usage: %s --mate <number>\n", argv[0]);
        return 1;
    }

    char filename[256];
    if (sprintf_s(filename, sizeof(filename), "..\\mate3_5_7_9_11\\mate%s.sfen",
                  mate_num) < 0) {
        fprintf(stderr, "Error: Failed to format filename\n");
        return 1;
    }

    FILE *file = NULL;
    if (fopen_s(&file, filename, "r") != 0 || !file) {
        fprintf(stderr, "Error: Cannot open file '%s'\n", filename);
        return 1;
    }

    char current_line[512];
    char selected_line[512] = { 0 };
    unsigned int count = 0;
    unsigned int selected_line_num = 0; // 抽出された行番号を保持する変数を追加

    // Reservoir Sampling
    while (fgets(current_line, sizeof(current_line), file)) {
        count++;
        if (rand32_safe(count) == 0) {
            strcpy_s(selected_line, sizeof(selected_line), current_line);
            selected_line_num = count; // 上書きされた時点の行番号を記録
        }
    }
    fclose(file);

    if (count == 0) {
        fprintf(stderr, "Error: File '%s' is empty.\n", filename);
        return 1;
    }

    // 改行コードの除去
    size_t len = strcspn(selected_line, "\r\n");
    selected_line[len] = '\0';

    // === 追加: 後手番なら先手番になるよう盤面を180度反転させる ===
    flip_sfen_if_white(selected_line, sizeof(selected_line));

    // クリップボードへコピー
    if (!copyToClipboard(selected_line)) {
        fprintf(stderr, "Warning: Failed to copy to clipboard.\n");
    }

    // -f オプション指定時のファイル保存処理
    if (save_file) {
        // mate_numの検証（詰将棋の手数は3,5,7,9,11のみ有効）
        const char *valid_mates[] = { "3", "5", "7", "9", "11", NULL };
        int valid = 0;
        for (int i = 0; valid_mates[i] != NULL; i++) {
            if (strcmp(mate_num, valid_mates[i]) == 0) {
                valid = 1;
                break;
            }
        }
        if (!valid) {
            fprintf(stderr, "Error: Invalid mate number '%s'. Use 3, 5, 7, 9, or 11.\n", mate_num);
            return 1;
        }

        char dir_name[64];
        if (sprintf_s(dir_name, sizeof(dir_name), "mate%s", mate_num) < 0) {
            fprintf(stderr, "Error: Failed to format directory name\n");
            return 1;
        }
        if (!CreateDirectoryA(dir_name, NULL)) {
            // ディレクトリ作成失敗（既存の場合は無視）
            if (GetLastError() != ERROR_ALREADY_EXISTS) {
                fprintf(stderr, "Error: Cannot create directory '%s'\n", dir_name);
                return 1;
            }
        }

        char out_filename[256];
        if (sprintf_s(out_filename, sizeof(out_filename), "%s\\mate%s_Line%u.sfen",
                      dir_name, mate_num, selected_line_num) < 0) {
            fprintf(stderr, "Error: Failed to format output filename\n");
            return 1;
        }

        FILE *fp = NULL;
        if (fopen_s(&fp, out_filename, "w") == 0 && fp) {
            fprintf(fp, "%s", selected_line);
            fclose(fp);
            printf("Saved to file: %s\n", out_filename);

            // KIFファイルも保存
            char kif_filename[256];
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
                char full_path[MAX_PATH];
                char *file_part;
                if (GetFullPathNameA(kif_filename, sizeof(full_path), full_path,
                    &file_part) == 0) {
                    strcpy_s(full_path, sizeof(full_path), kif_filename);
                }

                char shogihome_path[MAX_PATH];
                char local_app_data[MAX_PATH];
                size_t required_size = 0;
                if (getenv_s(&required_size, local_app_data, sizeof(local_app_data), "LOCALAPPDATA") == 0 && required_size > 0) {
                    sprintf_s(shogihome_path, sizeof(shogihome_path),
                              "%s\\Programs\\electron-shogi\\ShogiHome.exe",
                              local_app_data);
                } else {
                    strcpy_s(shogihome_path, sizeof(shogihome_path), "ShogiHome.exe");
                }

                // 既存のShogiHomeプロセスを終了させる（多重起動防止）
                system("taskkill /F /IM ShogiHome.exe >nul 2>&1");

                char cmd[2048];
                if (sprintf_s(cmd, sizeof(cmd), "start \"\" \"%s\" \"%s\"", shogihome_path,
                              full_path) < 0) {
                    fprintf(stderr, "Error: Failed to format command string\n");
                } else if (system(cmd) != 0) {
                    fprintf(stderr, "Warning: Failed to launch ShogiHome\n");
                }
            }
        } else {
            fprintf(stderr, "Error: Cannot save to file '%s'\n", out_filename);
        }
    }

    // 実行結果の標準出力（抽出行数を追加）
    printf("File : %s (Total %u lines)\n", filename, count);
    printf("Line : %u\n", selected_line_num); // 抽出した行番号を出力
    printf("SFEN : \n%s\n", selected_line);
    printf("=> Copied to clipboard.\n");

    return 0;
}