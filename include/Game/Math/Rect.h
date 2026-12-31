#ifndef GAME_MATH_RECT_H
#define GAME_MATH_RECT_H

#include "layout_check.h"

/* A 2D point, a size, and a rectangle given by its upper left corner and its size, with components
 * of type T (names inferred).
 *
 * That they are class templates is inferred from the rectangle's accessors. The original calls them
 * at every use, also in the two files that hold their copies (USA (GUPE8P) 0x8000F850 and
 * 0x80063008). This compiler expands an ordinary or an inline function of that size, but it creates
 * the members that a class template defines outside the class only after the functions that call
 * them. The PS2 release (SLUS-21261) calls them as well, although its compiler expands inline
 * functions. */
template <class T> struct Point {
    Point() {}
    Point(T x_, T y_) : x(x_), y(y_) {}

    /* 0x0 */ T x;
    /* 0x4 */ T y;
};
CHECK_SIZEOF(Point<int>, 0x8);

template <class T> struct Size {
    Size(T w_, T h_) : w(w_), h(h_) {}

    /* 0x0 */ T w;
    /* 0x4 */ T h;
};
CHECK_SIZEOF(Size<int>, 0x8);

template <class T> struct Rect {
    Rect(const Point<T> &pos_, const Size<T> &size_) : pos(pos_), size(size_) {}

    /* Names inferred from what they return. The compiler puts the copies in the order of these
     * declarations: GetBottom's (USA (GUPE8P) 0x80063008) stands in front of GetRight's
     * (0x80063018). */
    T GetX() const;
    T GetY() const;
    T GetBottom() const;
    T GetRight() const;

    /* 0x0 */ Point<T> pos;
    /* 0x8 */ Size<T> size;
};
CHECK_SIZEOF(Rect<int>, 0x10);

template <class T> T Rect<T>::GetX() const {
    return pos.x;
}

template <class T> T Rect<T>::GetY() const {
    return pos.y;
}

template <class T> T Rect<T>::GetBottom() const {
    return pos.y + size.h;
}

template <class T> T Rect<T>::GetRight() const {
    return pos.x + size.w;
}

#endif
