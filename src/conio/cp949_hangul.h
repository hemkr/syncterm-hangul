#ifndef CP949_HANGUL_H
#define CP949_HANGUL_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Return values for cp949_pair_to_hangul() */
#define CP949_HANGUL_OTHER 0xFFFEu
#define CP949_HANGUL_INVALID 0xFFFFu

bool cp949_is_lead(uint8_t b);
bool cp949_is_trail(uint8_t b);

/*
 * Decode a CP949 double-byte pair.
 * Returns Hangul syllable index 0..11171 (Unicode U+AC00 + index),
 * CP949_HANGUL_OTHER for a valid non-Hangul pair, or
 * CP949_HANGUL_INVALID if the pair is not valid CP949.
 */
uint16_t cp949_pair_to_hangul(uint8_t lead, uint8_t trail);

/*
 * Map a CP949 double-byte pair used by Korean ANSI-BBS screens to one or
 * two CP437 output bytes (for example, KS X 1001 box drawing and the
 * extended 1-column half/full block glyphs).
 * Returns the number of output bytes (0, 1, or 2), or 0 if the pair has no
 * CP437 approximation.
 */
int cp949_pair_to_ansi_symbol(uint8_t lead, uint8_t trail, uint8_t out[2]);

#ifdef __cplusplus
}
#endif

#endif
