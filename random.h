/*
 * random.h
 * Cryptographically Secure Random Number Generation Module
 */

#ifndef RANDOM_H
#define RANDOM_H

/*
 * Generate cryptographically secure random number (Modulo bias avoided version)
 * max: Upper limit of the random number to be generated (range of 0 to max-1)
 * return: A random number in the range of 0 to max-1
 */
unsigned int rand32_safe(unsigned int max);

/*
 * Cleanup of encryption context
 * Automatically called at program termination
 */
void cleanup_crypto(void);

#endif // RANDOM_H
