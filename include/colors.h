#ifndef D0F51827_3250_49B2_9614_254FFF11BBC3
#define D0F51827_3250_49B2_9614_254FFF11BBC3


typedef unsigned char color_t;

/* Possible background colors 18, 41, 45 */

#define COLOR_TURQUISE 50 // 50

enum grays {
    COLOR_VGA_DARKEST_GRAY = 17,
    COLOR_VGA_DARK_GRAY = 19,
    COLOR_VGA_MEDIUM_DARK_GRAY = 21,
    COLOR_VGA_MEDIUM_GRAY = 23,
    COLOR_VGA_MEDIUM_LIGHT_GRAY = 25,
    COLOR_VGA_LIGHT_GRAY = 27,
    COLOR_VGA_LIGHTER_GRAY = 29,
    COLOR_VGA_LIGHTEST_GRAY = 31
};

/**
 * Transparent: not drawn in icons, or in a GFX_IS_TRANSPARENT window's content. It's black otherwise, which index 0
 * already gives
 */
#define COLOR_TRANSPARENT 0xFF

#define COLOR_VGA_BG 18
#define COLOR_VGA_FG 90
#define COLOR_VGA_MISC 125
#define COLOR_VGA_RED 4
#define COLOR_VGA_GREEN 0x2
#define COLOR_VGA_PURPLE 0x3b
#define COLOR_VGA_YELLOW 0x44
#define COLOR_VGA_LIGHT_BLUE 0x36

/* Black and white */
#define COLOR_BLACK 0x00
#define COLOR_WHITE 0x0F

/* The brand's core colors (brand/GUIDE.md, "Color"), which lib/palette.c puts in entries the VGA palette leaves black */
#define COLOR_DESKTOP_BLUE 248
#define COLOR_INK 249
#define COLOR_CASE_CREAM 250
#define COLOR_PAPER 251
#define COLOR_SUNRISE_ORANGE 252
#define COLOR_SIGNAL_RED 253
#define COLOR_SCREEN 254

/* Sky, one of the brand's support colors, and what's behind selected text and files */
#define COLOR_SKY 245
#define COLOR_SELECTION COLOR_SKY

/* Steel and Dark Steel, two more support colors, for images: the foot of the brand's monitor */
#define COLOR_STEEL 243
#define COLOR_STEEL_DARK 244

/**
 * The interface's raised parts, like window frames, the taskbar and buttons: Case Cream, with a white light edge, and
 * two darker creams from the brand's ramp, one for a scroll bar's track and one for shadows and quiet lines
 */
#define COLOR_FACE COLOR_CASE_CREAM
#define COLOR_FACE_LIGHT COLOR_VGA_LIGHTEST_GRAY
#define COLOR_FACE_TRACK 246
#define COLOR_FACE_SHADOW 247
/* Quiet text on a face, like an inactive window's title: a warm dark gray, 4.6:1 on Case Cream */
#define COLOR_FACE_TEXT_QUIET 163

#endif /* D0F51827_3250_49B2_9614_254FFF11BBC3 */
