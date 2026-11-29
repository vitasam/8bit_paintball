/* hwlib.h - the assembly hardware layer, callable from C (cc65)
 *
 * Thin wrappers in hwlib.s around the assembly routines of the platform
 * (platforms/<platform>/; the MPF-II: platforms/mpf2/). Everything
 * draws on the draw page; hw_flip() shows it. Coordinates: x 0-279,
 * y 0-191, text columns 0-39 and rows 0-23. Text: ASCII $20-$5F
 * (upper case, digits, punctuation).
 */
#ifndef HWLIB_H
#define HWLIB_H

/* Black-and-white hi-res, draw on page 1, show page 2, keyboard ready,
   lines in OR mode. Call once at start. */
void hw_init(void);

/* Fill the draw page with black. About 90 ms. */
void hw_clear(void);

/* Show the draw page, then draw on the other page. */
void hw_flip(void);

/* Copy the shown page into the draw page (8 KB, about 115 ms). After
   hw_flip(); hw_copy(); both pages hold the same picture. */
void hw_copy(void);

/* Draw on the other page: after hw_swap() drawing goes to the page on
   screen (for short XOR animations that are erased again); call it once
   more to go back. Does not change which page is shown. */
void hw_swap(void);

/* Draw a zero-terminated string / a byte as two hex digits at (col, row). */
void __fastcall__ hw_text(unsigned char col, unsigned char row, const char *s);
void __fastcall__ hw_hex(unsigned char col, unsigned char row, unsigned char value);

/* Line from (x0, y0) to (x1, y1), both ends included. No clipping. */
void __fastcall__ hw_line(unsigned x0, unsigned char y0, unsigned x1, unsigned char y1);
void hw_line_or(void);          /* lines set dots (default) */
void hw_line_xor(void);         /* lines flip dots: drawing again erases */

/* Wait for a key press; returns its code (see platforms/mpf2/keyboard.inc). */
unsigned char hw_key(void);

/* 1 if SHIFT was held when the key returned by hw_key() went down. */
unsigned char hw_shift(void);

/* Keyboard scans hw_key() made while waiting (one per ~20 ms): varies
   with the player's timing, used to seed random numbers. */
extern unsigned hw_ticks;

/* Wait ms milliseconds (1-255). */
void __fastcall__ hw_wait(unsigned char ms);

/* Key codes for the arrows and RETURN (same as platforms/mpf2/keyboard.inc). */
#define KEY_LEFT   0x08
#define KEY_RIGHT  0x15
#define KEY_DOWN   0x0A
#define KEY_UP     0x0B
#define KEY_RETURN 0x0D

#endif
