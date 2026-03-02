/*
 * clipboard.h
 * Clipboard Operation Module
 */

#ifndef CLIPBOARD_H
#define CLIPBOARD_H

/*
 * Copy text to clipboard
 * text: Text to be copied
 * return: 1 on success, 0 on failure
 */
int copyToClipboard(const char *text);

#endif // CLIPBOARD_H
