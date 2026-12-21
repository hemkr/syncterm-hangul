#ifndef HANGUL_H
#define HANGUL_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HANGUL_STYLE_COUNT 5

/* Returns true if the 8x4x4 composition font for the style is available. */
bool hangul_style_available(int style);

/*
 * Compose the 16x16 bitmap for a precomposed Hangul syllable.
 * style is 0..4 (tbg1.fnt..tbg5.fnt), syllable is 0..11171
 * (Unicode codepoint U+AC00 + syllable).
 * rows receives 16 rows, bit 15 of each row is the leftmost pixel.
 * Returns false if the style is unknown or the font file could not be loaded.
 */
bool hangul_compose(int style, uint16_t syllable, uint16_t rows[16]);

#ifdef __cplusplus
}
#endif

#endif
