/*
 * sfen.c
 * SFEN処理モジュール / SFEN processing module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#include "sfen.h"
#include <stdio.h>
#include <string.h>

// Constants for SFEN parsing
#define SFEN_BOARD_SIZE 512
#define SFEN_TURN_SIZE 16
#define SFEN_HAND_SIZE 128
#define SFEN_MOVES_SIZE 16

// Helper function to swap case (uppercase <-> lowercase)
static char swap_case(char c) {
    if (c >= 'a' && c <= 'z')
        return (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z')
        return (char)(c - 'A' + 'a');
    return c;
}

void flip_sfen_if_white(char *sfen, size_t sfen_size) {
    if (!sfen || sfen_size == 0) {
        return;
    }
    
    char board[SFEN_BOARD_SIZE] = { 0 };
    char turn[SFEN_TURN_SIZE] = { 0 };
    char hand[SFEN_HAND_SIZE] = { 0 };
    char moves[SFEN_MOVES_SIZE] = { 0 };

    // Parse SFEN into elements separated by spaces (considering cases where move count is omitted)
    int parsed = sscanf_s(sfen,
                          "%511s %15s %127s %15s",
                          board,
                          (unsigned)sizeof(board),
                          turn,
                          (unsigned)sizeof(turn),
                          hand,
                          (unsigned)sizeof(hand),
                          moves,
                          (unsigned)sizeof(moves));
    if (parsed >= 3) {
        if (strcmp(turn, "w") == 0) {  // Execute only if gote's turn
            char new_board[SFEN_BOARD_SIZE] = { 0 };
            int  len = (int)strlen(board);
            int  j = 0;

            // 1. Rotate board 180 degrees and flip piece colors (scan string from back)
            for (int i = len - 1; i >= 0 && j < (int)sizeof(new_board) - 1;) {
                if (board[i] == '/') {
                    new_board[j++] = '/';
                    i--;
                } else if (board[i] >= '0' && board[i] <= '9') {
                    new_board[j++] = board[i];
                    i--;
                } else {
                    // Handle promoted pieces (+): check if '+' exists before the piece in original string
                    char piece = board[i];
                    i--;
                    int is_promoted = 0;
                    if (i >= 0 && board[i] == '+') {
                        is_promoted = 1;
                        i--;
                    }
                    if (is_promoted && j < (int)sizeof(new_board) - 2) {
                        new_board[j++] = '+';
                    }
                    if (j < (int)sizeof(new_board) - 1) {
                        new_board[j++] = swap_case(piece);
                    }
                }
            }
            new_board[j] = '\0';

            // 2. Flip hand pieces colors
            char new_hand[SFEN_HAND_SIZE] = { 0 };
            if (strcmp(hand, "-") == 0) {
                strcpy_s(new_hand, sizeof(new_hand), "-");
            } else {
                size_t hand_len = strlen(hand);
                for (size_t i = 0; i < hand_len && i < sizeof(new_hand) - 1; i++) {
                    new_hand[i] = swap_case(hand[i]);
                }
            }

            // 3. Rejoin string (force turn to 'b')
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
