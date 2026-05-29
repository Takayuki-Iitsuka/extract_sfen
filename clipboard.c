/*
 * clipboard.c
 * クリップボード操作モジュール / Clipboard operation module
 *
 * 作成日 / Created on: 2026-03-03 火曜日
 * 更新日 / Updated on: 2026-05-29 金曜日
 */

//#pragma warning(disable : 4819)

#include "clipboard.h"
#include <windows.h>

int copyToClipboard(const char *text) {
    // UTF-8 とみなして UTF-16 に変換し、CF_UNICODETEXT で設定する
    int wlen = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    if (wlen <= 0)
        return 0;

    if (!OpenClipboard(NULL))
        return 0;
    EmptyClipboard();

    SIZE_T  bytes = (SIZE_T)wlen * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hMem == NULL) {
        CloseClipboard();
        return 0;
    }

    wchar_t *pMem = (wchar_t *)GlobalLock(hMem);
    if (pMem == NULL) {
        GlobalFree(hMem);
        CloseClipboard();
        return 0;
    }

    if (MultiByteToWideChar(CP_UTF8, 0, text, -1, pMem, wlen) == 0) {
        GlobalUnlock(hMem);
        GlobalFree(hMem);
        CloseClipboard();
        return 0;
    }
    GlobalUnlock(hMem);

    if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
        GlobalFree(hMem);
        CloseClipboard();
        return 0;
    }

    CloseClipboard();
    return 1;
}
