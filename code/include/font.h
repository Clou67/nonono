#ifndef FONT_H
#define FONT_H

#include "stdint.h"

enum { FONT_MEDIUM = 1, FONT_SMALL = 2, FONT_LARGE = 3 };

enum FontWindowFlags {
    FONT_WINDOW_CENTER_X = 1,
    FONT_WINDOW_CENTER_Y = 2,
    FONT_WINDOW_MEASURE_ONLY = 4
};

// Shared RaC1 / DL four-byte letter metric (advance spacing, not glyph width).
struct fontLetter {
    uint8_t u;
    uint8_t v;
    int8_t drop;
    int8_t spacing;
};

struct FontWindow {
    int16_t win_top;
    int16_t win_bot;
    int16_t win_left;
    int16_t win_right;
    int16_t text_x;
    int16_t text_y;
    int16_t max_width;
    int16_t max_height;
    int16_t line_spacing;
    int16_t flags;
    int16_t sub_pixel_x;
    int16_t sub_pixel_y;
};

// Selects font and returns its TEX0 register value (RC1 layout; DL returns void).
uint64_t FontSet(int32_t fontName);
int32_t FontLen(char *s, int32_t len);
void FontPrintMediumLeft(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);
void SetFontWindow(FontWindow *window, int32_t win_top, int32_t win_bot, int32_t win_left, int32_t win_right, int32_t text_x, int32_t text_y, int32_t line_spacing, int32_t flags);
// The window printers take the font's TEX0 value and its width table.
void FontPrintWindow(FontWindow *window, uint64_t rgba, char *text, int32_t length, uint64_t tex0, void *metrics);
void FontPrintWindowMedium(FontWindow *window, uint64_t rgba, char *text, int32_t length);
int32_t FontPrintCenter(int32_t xpos, int32_t ypos, uint64_t rgba, char *s, int32_t len);
void FontPrintWindowSmall(FontWindow *window, uint64_t rgba, char *s, int32_t len);

void FontPrintSmallLeft(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);

void FontPrintLarge(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);

void FontPrintMediumRight(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);

void FontPrintSmallRight(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);

int32_t FontPrintCenterSmall(int32_t xpos, int32_t ypos, uint64_t rgba, char *s, int32_t len);

void FontPrintLargeRight(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);

int32_t FontPrintCenterLarge(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length);

int32_t FontPrintWrappedSmall(int32_t x, int32_t y, uint64_t rgba, char *text, int32_t length, int32_t width, int32_t spacing);

extern uint8_t FontNormalMetrics[];
extern uint8_t FontSmallMetrics[];
extern uint8_t FontLargeMetrics[];

int32_t FontLenWithTable(char *text, int32_t length, uint8_t *metrics);
void FontPrint(int32_t x, int32_t y, uint64_t color, char *text, int32_t length, uint64_t texture, uint8_t *metrics);

#endif
