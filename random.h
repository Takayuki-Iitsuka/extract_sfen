/*
 * random.h
 * 暗号学的に安全な乱数生成モジュール / Cryptographically secure random generation module
 *
 * 所属 / Affiliation : 國學院大學 将棋部 (Kokugakuin University Shogi Club)
 * 氏名 / Author      : 飯塚 祐太 (Yuta Iitsuka)
 * 作成日 / Created on: 本日 (2026-03-03)
 */

#ifndef RANDOM_H
#define RANDOM_H

/*
 * 暗号学的に安全な乱数を生成する（モジュロバイアス回避）
 * Generate a cryptographically secure random number (modulo bias avoided).
 * max: 乱数上限（0〜max-1）/ Upper bound (0 to max-1)
 * return: 0〜max-1の乱数 / Random value in range [0, max-1]
 */
unsigned int rand32_safe(unsigned int max);

/*
 * 暗号コンテキストをクリーンアップする
 * Cleanup cryptographic context.
 * プログラム終了時に自動呼び出しされる
 * Automatically called at program termination.
 */
void cleanup_crypto(void);

#endif // RANDOM_H
