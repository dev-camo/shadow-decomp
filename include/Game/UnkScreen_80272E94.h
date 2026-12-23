#ifndef GAME_UNKSCREEN_80272E94_H
#define GAME_UNKSCREEN_80272E94_H

#include "layout_check.h"

struct Vector2;

/* A 2D point, a size, and a rectangle of an upper left corner and a size, with components of type
 * T (placeholder names, member names inferred). Game/fn_80272BFC.cpp has a table of five 0x30-byte
 * records that describe screens (0x80584104 in the USA release (GUPE8P)). Each holds two rectangles
 * of int, in pixels, at 0x8 and 0x18: CameraScreen's constructor makes its sub-rasters from the
 * first, and GiHPGaugeEnemyImpl compares projected screen coordinates with it.
 *
 * That they are class templates is inferred from the rectangle's accessors. The original calls
 * them at every use, also in the two files that hold their copies (USA 0x8000F850 and
 * 0x80063008). This compiler expands an ordinary or an inline function of that size, but it
 * creates the members that a class template defines outside the class only after the functions
 * that call them. The PS2 release (SLUS-21261) calls them as well, although its compiler expands
 * inline functions. */
template <class T> struct UnkPoint_80272EDC {
    UnkPoint_80272EDC() {}
    UnkPoint_80272EDC(T x_, T y_) : x(x_), y(y_) {}

    /* 0x0 */ T x;
    /* 0x4 */ T y;
};
CHECK_SIZEOF(UnkPoint_80272EDC<int>, 0x8);

template <class T> struct UnkSize_80272EDC {
    UnkSize_80272EDC(T w_, T h_) : w(w_), h(h_) {}

    /* 0x0 */ T w;
    /* 0x4 */ T h;
};
CHECK_SIZEOF(UnkSize_80272EDC<int>, 0x8);

template <class T> struct UnkRect_80272E94 {
    UnkRect_80272E94(const UnkPoint_80272EDC<T> &pos_, const UnkSize_80272EDC<T> &size_)
        : pos(pos_), size(size_) {}

    /* Names inferred from what they return. The compiler puts the copies in the order of these
     * declarations: GetBottom's (USA 0x80063008) stands in front of GetRight's (0x80063018). */
    T GetX() const;
    T GetY() const;
    T GetBottom() const;
    T GetRight() const;

    /* 0x0 */ UnkPoint_80272EDC<T> pos;
    /* 0x8 */ UnkSize_80272EDC<T> size;
};
CHECK_SIZEOF(UnkRect_80272E94<int>, 0x10);

template <class T> T UnkRect_80272E94<T>::GetX() const {
    return pos.x;
}

template <class T> T UnkRect_80272E94<T>::GetY() const {
    return pos.y;
}

template <class T> T UnkRect_80272E94<T>::GetBottom() const {
    return pos.y + size.h;
}

template <class T> T UnkRect_80272E94<T>::GetRight() const {
    return pos.x + size.w;
}

/* The user ID of the current screen (0x805F0170 in the USA release, a placeholder name):
 * fn_80271D28 stores it together with the screen's type (0x805F0174). It is the index of the camera
 * unit that Transform3DTo2D projects with. */
extern int lbl_805F0170;
/* The current screen's type (0x805F0174 in the USA release), stored by fn_80271D28 alongside
 * lbl_805F0170 and returned by UnkSingleton_8000DCC0::fn_800623A0. */
extern int lbl_805F0174;

/* Full-screen dimensions (width, height) in .sbss (USA 0x805F0160; placeholder name), initialized
 * by an earlier static constructor (USA 0x80272BB4). */
extern UnkSize_80272EDC<int> g_screenSize_805F0160;

/* An aspect ratio, 1.3195877 (about 640/485; placeholder name), in .sdata (USA 0x805EA980). The
 * screen code's static constructor (USA 0x80272BB4) and the camera projection helpers only read
 * it, but it is not const: the compiler places const floats in .sdata2. */
extern float lbl_805EA980;

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* Return the addresses of the rectangles 0x8 and 0x18 bytes into the table record of a screen type
 * (0..4; see GetScreenType). Original names: the North American Xbox release gives the full names
 * of both functions in the messages of their checks (0x2CC80 and 0x2CCB0). */
UnkRect_80272E94<int> *GetScreenRectangle(int screenType);
UnkRect_80272E94<int> *Get2DDrawRectangle(int screenType);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* The name, the const qualifiers and the parameter types are not known (inferred); the behaviour
 * comes from the body. */
extern "C" {
/* Computes the 2D HUD/aspect scale for `screen`. Requires `out` non-null (written unconditionally,
 * including for screen == -1). Writes (1.0f, 1.0f) when screen == -1; otherwise requires
 * 0 <= screen < 5 and writes s_screens[screen].scale * s_aspectScale (further scaled by 1.25f
 * when screen != 0). */
void fn_80272DB0(Vector2 *out, int screen);
}

#endif
