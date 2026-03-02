/*
 * SFEN Extraction & Clipboard Copy Program
 *
 * Randomly extracts one line (SFEN) from a tsume-shogi file with the specified number of moves,
 * flips the board if it's gote's turn to make it sente's turn,
 * and copies the result to the clipboard.
 *
 *  .\bin\extract_sfen.exe --mate 11
 */

#include "clipboard.h"
#include "kif.h"
#include "random.h"
#include "sfen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// Constants
#define FILENAME_SIZE 256
#define LINE_BUFFER_SIZE 512
#define DIR_NAME_SIZE 64
#define COMMAND_BUFFER_SIZE 2048
#define VERSION_STRING "extract_sfen version 1.0.0"

int main(int argc, char *argv[]) {
    char *mate_num = NULL;
    int   save_file = 0;
    int   launch_shogihome = 0;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s --mate <number> [-f]\n", argv[0]);
            printf("\nOptions:\n");
            printf("  --mate <number> : Specify the number of moves for tsume-shogi (e.g., 3, 5, 7, 9, 11)\n");
            printf("  -f              : Save extracted SFEN and kif(UTF-8) file\n");
            printf("  -o              : Open the generated kif file with ShogiHome\n");
            printf("  -v              : Display version information\n");
            printf("  --help          : Display this help\n");
            return 0;
        }
        if (strcmp(argv[i], "-v") == 0) {
            printf("%s\n", VERSION_STRING);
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

    char filename[FILENAME_SIZE];
    if (sprintf_s(filename, sizeof(filename), "..\\mate3_5_7_9_11\\mate%s.sfen", mate_num) < 0) {
        fprintf(stderr, "Error: Failed to format filename\n");
        return 1;
    }

    FILE *file = NULL;
    if (fopen_s(&file, filename, "r") != 0 || !file) {
        fprintf(stderr, "Error: Cannot open file '%s'\n", filename);
        return 1;
    }

    char         current_line[LINE_BUFFER_SIZE];
    char         selected_line[LINE_BUFFER_SIZE] = { 0 };
    unsigned int count = 0;
    unsigned int selected_line_num = 0;  // Variable to hold the extracted line number

    // Reservoir Sampling
    while (fgets(current_line, sizeof(current_line), file)) {
        count++;
        if (rand32_safe(count) == 0) {
            strcpy_s(selected_line, sizeof(selected_line), current_line);
            selected_line_num = count;  // Record the line number when overwritten
        }
    }
    fclose(file);

    if (count == 0) {
        fprintf(stderr, "Error: File '%s' is empty.\n", filename);
        return 1;
    }

    // Remove newline characters
    size_t len = strcspn(selected_line, "\r\n");
    selected_line[len] = '\0';

    // Flip the board to make it sente's turn if it's gote's turn
    flip_sfen_if_white(selected_line, sizeof(selected_line));

    // Copy to clipboard
    if (!copyToClipboard(selected_line)) {
        fprintf(stderr, "Warning: Failed to copy to clipboard.\n");
    }

    // File save processing when -f option is specified
    if (save_file) {
        // Validate mate_num (only 3,5,7,9,11 are valid for tsume-shogi)
        const char *valid_mates[] = { "3", "5", "7", "9", "11", NULL };
        int         valid = 0;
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

        char dir_name[DIR_NAME_SIZE];
        if (sprintf_s(dir_name, sizeof(dir_name), "mate%s", mate_num) < 0) {
            fprintf(stderr, "Error: Failed to format directory name\n");
            return 1;
        }
        if (!CreateDirectoryA(dir_name, NULL)) {
            // Directory creation failed (ignore if already exists)
            if (GetLastError() != ERROR_ALREADY_EXISTS) {
                fprintf(stderr, "Error: Cannot create directory '%s'\n", dir_name);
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
            fprintf(stderr, "Error: Failed to format output filename\n");
            return 1;
        }

        FILE *fp = NULL;
        if (fopen_s(&fp, out_filename, "w") == 0 && fp) {
            fprintf(fp, "%s", selected_line);
            fclose(fp);
            printf("Saved to file: %s\n", out_filename);

            // Save KIF file as well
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

                // Terminate existing ShogiHome process (prevent multiple instances)
                system("taskkill /F /IM ShogiHome.exe >nul 2>&1");

                char cmd[COMMAND_BUFFER_SIZE];
                if (sprintf_s(cmd, sizeof(cmd), "start \"\" \"%s\" \"%s\"", shogihome_path, full_path) < 0) {
                    fprintf(stderr, "Error: Failed to format command string\n");
                } else if (system(cmd) != 0) {
                    fprintf(stderr, "Warning: Failed to launch ShogiHome\n");
                }
            }
        } else {
            fprintf(stderr, "Error: Cannot save to file '%s'\n", out_filename);
        }
    }

    // Output execution result (including extracted line number)
    printf("File : %s (Total %u lines)\n", filename, count);
    printf("Line : %u\n", selected_line_num);  // Output the extracted line number
    printf("SFEN : \n%s\n", selected_line);
    printf("=> Copied to clipboard.\n");

    return 0;
}
