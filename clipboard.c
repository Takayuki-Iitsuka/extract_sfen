/*
 * clipboard.c
 * クリップボード操作モジュール / Clipboard operation module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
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
