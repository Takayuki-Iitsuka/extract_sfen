/*
 * kif.h
 * KIF File Generation Module
 */

#ifndef KIF_H
#define KIF_H

/*
 * Save SFEN as KIF format (UTF-8) to file
 * filename: Destination file name
 * sfen: SFEN character string
 */
void save_as_kif(const char *filename, const char *sfen);

#endif // KIF_H
