/*
 * kif.c
 * KIFファイル生成モジュール / KIF file generation module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#pragma warning(disable : 4819)

#include "kif.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

// Constants
#define UTF8_BUFFER_SIZE 1024
#define BOARD_STRING_SIZE 512
#define TURN_STRING_SIZE 8
#define HAND_STRING_SIZE 128
#define NUM_PIECE_TYPES 7
#define MAX_PIECE_COUNT 18

// Helper function for UTF-8 output
static void write_utf8(FILE *fp, const wchar_t *wstr) {
    char buf[UTF8_BUFFER_SIZE];
    if (!fp || !wstr)
        return;
    
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, buf, sizeof(buf), NULL, NULL);
    if (len > 0) {
        fputs(buf, fp);
    } else {
        fprintf(stderr, "Warning: UTF-8 conversion failed\n");
    }
}

// Helper function for outputting captured pieces in KIF format
static void print_kif_hand(FILE *fp, const wchar_t *label, int *hand_counts) {
    if (!fp || !label || !hand_counts)
        return;
    
    const wchar_t *kanji_nums[] = { 
        L"", L"", L"\x4e8c", L"\x4e09", L"\x56db", L"\x4e94", 
        L"\x516d", L"\x4e03", L"\x516b", L"\x4e5d", L"\x5341",
        L"\x5341\x4e00", L"\x5341\x4e8c", L"\x5341\x4e09", 
        L"\x5341\x56db", L"\x5341\x4e94", L"\x5341\x516d", 
        L"\x5341\x4e03", L"\x5341\x516b" 
    };
    const wchar_t *kanji_pieces[] = { 
        L"\x6b69", L"\x9999", L"\x6842", L"\x9280", 
        L"\x91d1", L"\x89d2", L"\x98db" 
    };
    // Display order: Rook(6), Bishop(5), Gold(4), Silver(3), Knight(2), Lance(1), Pawn(0)
    int order[] = { 6, 5, 4, 3, 2, 1, 0 };

    write_utf8(fp, label);
    int has_piece = 0;
    for (int i = 0; i < NUM_PIECE_TYPES; i++) {
        int idx = order[i];
        if (idx < 0 || idx >= NUM_PIECE_TYPES) {
            fprintf(stderr, "Warning: Invalid piece index %d\n", idx);
            continue;
        }
        
        int cnt = hand_counts[idx];
        if (cnt > 0) {
            if (has_piece)
                write_utf8(fp, L"\x3000");
            write_utf8(fp, kanji_pieces[idx]);
            if (cnt > 1 && cnt <= MAX_PIECE_COUNT)
                write_utf8(fp, kanji_nums[cnt]);
            else if (cnt > MAX_PIECE_COUNT)
                fprintf(fp, "%d", cnt);
            has_piece = 1;
        }
    }
    if (!has_piece)
        write_utf8(fp, L"\x306a\x3057");
    fprintf(fp, "\n");
}

void save_as_kif(const char *filename, const char *sfen) {
    if (!filename || !sfen) {
        fprintf(stderr, "Error: Invalid arguments\n");
        return;
    }
    
    FILE *fp = NULL;
    if (fopen_s(&fp, filename, "w") != 0 || !fp) {
        fprintf(stderr, "Error: Cannot save to file '%s'\n", filename);
        return;
    }

    // UTF-8 BOM (recommended for tools like ShogiHome to read correctly)
    fprintf(fp, "\xEF\xBB\xBF");

    // Header
    fprintf(fp, "#KIF version=2.0 encoding=UTF-8\n");
    write_utf8(fp, L"\x624b\x5408\x5272\xff1a\x305d\x306e\x4ed6\n");

    char board_str[BOARD_STRING_SIZE] = { 0 };
    char turn[TURN_STRING_SIZE] = { 0 };
    char hand_str[HAND_STRING_SIZE] = { 0 };
    
    // Parse SFEN (moves are ignored)
    int parsed = sscanf_s(sfen,
                          "%511s %7s %127s",
                          board_str,
                          (unsigned)sizeof(board_str),
                          turn,
                          (unsigned)sizeof(turn),
                          hand_str,
                          (unsigned)sizeof(hand_str));
    
    if (parsed < 2) {
        fprintf(stderr, "Error: Invalid SFEN format\n");
        fclose(fp);
        return;
    }

    // Parse captured pieces
    // 0:Sente(Black), 1:Gote(White). Indices: 0:Pawn, 1:Lance, 2:Knight, 3:Silver, 4:Gold, 5:Bishop, 6:Rook
    int         hands[2][NUM_PIECE_TYPES] = { 0 };
    const char *piece_chars = "PLNSGBR";

    if (parsed >= 3 && strcmp(hand_str, "-") != 0) {
        int count = 0;
        for (size_t i = 0; hand_str[i] != '\0' && i < sizeof(hand_str); i++) {
            if (hand_str[i] >= '0' && hand_str[i] <= '9') {
                count = count * 10 + (hand_str[i] - '0');
            } else {
                if (count == 0)
                    count = 1;
                char p = hand_str[i];
                int  owner = (p >= 'a' && p <= 'z') ? 1 : 0;  // 0=Sente, 1=Gote
                if (owner)
                    p = (char)(p - 'a' + 'A');

                const char *ptr = strchr(piece_chars, p);
                if (ptr) {
                    int piece_idx = (int)(ptr - piece_chars);
                    if (piece_idx >= 0 && piece_idx < NUM_PIECE_TYPES) {
                        hands[owner][piece_idx] += count;
                    }
                }
                count = 0;
            }
        }
    }

    print_kif_hand(fp, L"\x5f8c\x624b\x306e\x6301\x99d2\xff1a", hands[1]);

    // Board output
    write_utf8(fp, L"\x3000\xff19\x3000\xff18\x3000\xff17\x3000\xff16\x3000\xff15\x3000\xff14\x3000\xff13\x3000\xff12\x3000\xff11\n");
    fprintf(fp, "+---------------------------+\n");

    const wchar_t *kanji_row_nums[] = { 
        L"\x4e00", L"\x4e8c", L"\x4e09", L"\x56db", L"\x4e94", 
        L"\x516d", L"\x4e03", L"\x516b", L"\x4e5d" 
    };
    int row = 0;

    fprintf(fp, "|");
    for (size_t i = 0; board_str[i] != '\0' && i < sizeof(board_str); i++) {
        char c = board_str[i];
        if (c == '/') {
            fprintf(fp, "|");
            if (row >= 0 && row < 9)
                write_utf8(fp, kanji_row_nums[row]);
            fprintf(fp, "\n|");
            row++;
            continue;
        }
        if (c >= '1' && c <= '9') {
            int spaces = c - '0';
            for (int k = 0; k < spaces; k++)
                write_utf8(fp, L"\x3000\x30fb");
            continue;
        }
        int promoted = 0;
        if (c == '+') {
            promoted = 1;
            i++;
            if (i >= sizeof(board_str) || board_str[i] == '\0')
                break;
            c = board_str[i];
        }
        int            owner = (c >= 'a' && c <= 'z') ? 1 : 0;  // 1=Gote(White)
        char           p_upper = owner ? (char)(c - 'a' + 'A') : c;
        const wchar_t *p_str = L"?";
        
        switch (p_upper) {
            case 'P': p_str = promoted ? L"\x3068" : L"\x6b69"; break;  // Pawn/Tokin
            case 'L': p_str = promoted ? L"\x674f" : L"\x9999"; break;  // Lance/Promoted Lance
            case 'N': p_str = promoted ? L"\x572d" : L"\x6842"; break;  // Knight/Promoted Knight
            case 'S': p_str = promoted ? L"\x5168" : L"\x9280"; break;  // Silver/Promoted Silver
            case 'G': p_str = L"\x91d1"; break;                          // Gold
            case 'B': p_str = promoted ? L"\x99ac" : L"\x89d2"; break;  // Bishop/Horse
            case 'R': p_str = promoted ? L"\x9f8d" : L"\x98db"; break;  // Rook/Dragon
            case 'K': p_str = L"\x7389"; break;                          // King
            default:  p_str = L"?"; break;
        }

        fprintf(fp, owner ? "v" : " ");
        write_utf8(fp, p_str);
    }
    fprintf(fp, "|");
    if (row >= 0 && row < 9)
        write_utf8(fp, kanji_row_nums[row]);
    fprintf(fp, "\n");
    fprintf(fp, "+---------------------------+\n");

    print_kif_hand(fp, L"\x5148\x624b\x306e\x6301\x99d2\xff1a", hands[0]);

    write_utf8(fp, L"\x5148\x624b\x756a\n");
    write_utf8(fp, L"\x624b\x6570----\x6307\x624b---------\x6d88\x8cbb\x6642\x9593--\n");
    fclose(fp);
    printf("Saved to file: %s\n", filename);
}
