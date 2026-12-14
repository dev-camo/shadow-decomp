#ifndef GAME_UNKSCREEN_80272E94_H
#define GAME_UNKSCREEN_80272E94_H

#include "layout_check.h"

struct Fn8040Vector2;

/* 2D integer point and size stored in UnkRect_80272E94 (placeholder names, member names
 * inferred). */
struct UnkPoint_80272EDC {
#ifdef __cplusplus
    UnkPoint_80272EDC() {}
    UnkPoint_80272EDC(int x_, int y_) : x(x_), y(y_) {}
    UnkPoint_80272EDC(const UnkPoint_80272EDC &other) : x(other.x), y(other.y) {}
#endif
    /* 0x0 */ int x;
    /* 0x4 */ int y;
};
CHECK_SIZEOF(UnkPoint_80272EDC, 0x8);

struct UnkSize_80272EDC {
#ifdef __cplusplus
    UnkSize_80272EDC(int w_, int h_) : w(w_), h(h_) {}
    UnkSize_80272EDC(const UnkSize_80272EDC &other) : w(other.w), h(other.h) {}
#endif
    /* 0x0 */ int w;
    /* 0x4 */ int h;
};
CHECK_SIZEOF(UnkSize_80272EDC, 0x8);

/* A rectangle (placeholder name; the original type is unknown). Each record of the table of
 * 0x30-byte records at 0x80584104 in the USA release holds two of them, at 0x8 and 0x18;
 * GiHPGaugeEnemyImpl compares projected screen coordinates with the first, so the records are
 * taken to describe screens (meaning inferred). The member names are inferred from fn_80045EFC
 * and the sums that fn_80063018 and fn_80063008 return. */
struct UnkRect_80272E94 {
#ifdef __cplusplus
    /* Inline (inferred): its copy that the link keeps (USA (GUPE8P) 0x80045EFC) is in
     * Game/UnkHandleTable_80045E58.cpp, the first file in link order that calls it, and the E3
     * 2005 prototype (G9SJ8P) keeps the same code in another file (0x800225A8). It calls the
     * member copy constructors, so it is called out of line rather than expanded. */
    UnkRect_80272E94(const UnkPoint_80272EDC &pos_, const UnkSize_80272EDC &size_)
        : pos(pos_), size(size_) {}
    UnkRect_80272E94(const UnkRect_80272E94 &other) : pos(other.pos), size(other.size) {}
#endif
    /* 0x0 */ UnkPoint_80272EDC pos;
    /* 0x8 */ UnkSize_80272EDC size;
};
CHECK_SIZEOF(UnkRect_80272E94, 0x10);

#ifdef __cplusplus
/* Matching workaround: helpers that return a point and a size (inferred functions and names).
 * Game/UnkHandleTable_80045E58.cpp's static constructor and the one at USA (GUPE8P) 0x8004DEDC
 * initialize their point and size statics through out-of-line functions that store their two
 * arguments in the returned object (0x80045F90 for the points, 0x80045F84 for the sizes; the
 * copies that the link keeps follow Game/UnkHandleTable_80045E58.cpp's static constructor). The
 * constructors above are expanded where they are called (Game/fn_80272BFC.cpp), so the called
 * functions are inline functions that call them. The E3 2005 prototype (G9SJ8P) stores the same
 * values directly. Revisit when the original helpers or types are known. */
inline UnkPoint_80272EDC MakePoint(int x, int y) {
    return UnkPoint_80272EDC(x, y);
}

inline UnkSize_80272EDC MakeSize(int w, int h) {
    return UnkSize_80272EDC(w, h);
}
#endif

/* The first word of the table record of the current screen (0x805F0170 in the USA release, a
 * placeholder name): fn_80271D28 stores it together with the screen's index (0x805F0174). It is
 * the entry index that fn_8000F654 projects with. */
extern int lbl_805F0170;
/* The current screen's index (0x805F0174 in the USA release), stored by fn_80271D28 alongside
 * lbl_805F0170 and returned by UnkSingleton_8000DCC0::fn_800623A0. */
extern int lbl_805F0174;

/* Full-screen dimensions (width, height) in .sbss (USA 0x805F0160; placeholder name), initialized
 * by an earlier static constructor (USA 0x80272BB4). */
extern UnkSize_80272EDC g_screenSize_805F0160;

/* An aspect ratio, 1.3195877 (about 640/485; placeholder name), in .sdata (USA 0x805EA980). The
 * screen code's static constructor (USA 0x80272BB4) and the camera projection helpers only read
 * it, but it is not const: the compiler places const floats in .sdata2. */
extern float lbl_805EA980;

/* The names, the const qualifiers and the parameter types are not known (inferred); the behaviour
 * comes from the bodies. */
extern "C" {
/* Return the addresses of the rectangles 0x8 and 0x18 bytes into the 5-entry screen table record
 * for screen (requires 0 <= screen < 5). */
UnkRect_80272E94 *fn_80272E94(int screen);
UnkRect_80272E94 *fn_80272E7C(int screen);
/* Computes the 2D HUD/aspect scale for `screen`. Requires `out` non-null (written unconditionally,
 * including for screen == -1). Writes (1.0f, 1.0f) when screen == -1; otherwise requires
 * 0 <= screen < 5 and writes s_screens[screen].scale * s_aspectScale (further scaled by 1.25f via
 * fn_80033934 when screen != 0). */
void fn_80272DB0(Fn8040Vector2 *out, int screen);
/* Return rect's x and its y (0x8000F850 and 0x8000F858 in the USA release). */
int fn_8000F850(const UnkRect_80272E94 *rect);
int fn_8000F858(const UnkRect_80272E94 *rect);
/* Return rect's x plus its width and its y plus its height (0x80063018 and 0x80063008 in the USA
 * release). */
int fn_80063018(const UnkRect_80272E94 *rect);
int fn_80063008(const UnkRect_80272E94 *rect);
}

#endif
