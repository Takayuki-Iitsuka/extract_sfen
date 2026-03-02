/*
 * sfen.h
 * SFEN Processing Module
 */

#ifndef SFEN_H
#define SFEN_H

#include <stddef.h>

/*
 * Convert the SFEN of the black anticipated move(w) to the SFEN of the white 
 * move(b) by rotating the board 180 degrees.
 * sfen: SFEN string to be converted (in/out)
 * sfen_size: Size of the sfen buffer
 */
void flip_sfen_if_white(char *sfen, size_t sfen_size);

#endif // SFEN_H
