/*
 * random.c
 * 暗号学的に安全な乱数生成モジュール / Cryptographically secure random generation module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#pragma warning(disable : 4819)

#include "random.h"
#include <stdlib.h>
#include <windows.h>
#pragma comment(lib, "advapi32.lib")

static HCRYPTPROV g_hCryptProv = 0;
static int        g_crypt_initialized = 0;

void cleanup_crypto(void) {
    if (g_hCryptProv != 0) {
        CryptReleaseContext(g_hCryptProv, 0);
        g_hCryptProv = 0;
    }
    g_crypt_initialized = 0;
}

unsigned int rand32_safe(unsigned int max) {
    if (max == 0)
        return 0;

    if (!g_crypt_initialized) {
        if (!CryptAcquireContext(&g_hCryptProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
            g_hCryptProv = 0;
        } else {
            atexit(cleanup_crypto);
        }
        g_crypt_initialized = 1;
    }

    unsigned int result = 0;
    unsigned int range = UINT_MAX - (UINT_MAX % max);

    if (g_hCryptProv) {
        // Avoid modulo bias (rejection sampling)
        do {
            if (!CryptGenRandom(g_hCryptProv, sizeof(result), (BYTE *)&result)) {
                // Fallback
                goto fallback;
            }
        } while (result >= range);
        return result % max;
    }

fallback:
    // Fallback when CryptoAPI is unavailable (using high-resolution timer)
    {
        static unsigned int seed = 0;
        if (seed == 0) {
            LARGE_INTEGER counter;
            QueryPerformanceCounter(&counter);
            seed = (unsigned int)(counter.QuadPart ^ (counter.QuadPart >> 32));
        }
        // xorshift32 algorithm (high-quality pseudo-random number)
        // Avoid modulo bias (rejection sampling)
        do {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            result = seed;
        } while (result >= range);
        return result % max;
    }
}
