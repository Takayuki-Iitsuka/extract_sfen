/*
 * clipboard.c
 * Clipboard Operation Module
 */

#pragma warning(disable : 4819)

#include "clipboard.h"
#include <string.h>
#include <windows.h>

int copyToClipboard(const char *text) {
    if (!OpenClipboard(NULL))
        return 0;
    EmptyClipboard();

    size_t  len = strlen(text) + 1;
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
