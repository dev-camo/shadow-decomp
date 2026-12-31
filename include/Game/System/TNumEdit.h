#ifndef GAME_SYSTEM_TNUMEDIT_H
#define GAME_SYSTEM_TNUMEDIT_H

#include <dolphin/types.h>
#include "layout_check.h"

/* TNumEdit and its three derived classes (class names from RTTI): the controls that edit a number
 * in the game's debug menus, one class for each way to show it (meaning inferred). In the releases
 * only their RTTI records are left, from the casts in GadgetParamCursor::SetEditRange, and no build
 * at hand has their constructors or vtables.
 *
 * What is known of the members comes from the E3 2005 prototype (G9SJ8P). Its casts find the vtable
 * pointer at 0x4, so one word stands before it. It also keeps SetRange (name inferred) for
 * TNumEditHex (0x80202B94) and TNumEditInt (0x80202BDC). When min or max differs from the control's
 * own, the function stores them, marks the control as changed and stores value in the number that
 * is edited. That of TNumEditFloat is inferred from the other two. */
class TNumEdit {
  public:
    /* 0x0 */ u32 field_0x0;
    /* The casts need a virtual function; a virtual destructor is the least one. */
    virtual ~TNumEdit();
};
CHECK_SIZEOF(TNumEdit, 0x8);

/* The members of TNumEditHex and TNumEditInt are those that SetRange uses (names inferred). The
 * base class may declare some of them, and more may follow. */
class TNumEditHex : public TNumEdit {
  public:
    void SetRange(int value, int min, int max);

    /* 0x08 */ int *m_number;
    /* 0x0C */ u8 field_0xC[0x4];
    /* 0x10 */ int m_isChanged;
    /* 0x14 */ int m_min;
    /* 0x18 */ int m_max;
};
CHECK_SIZEOF(TNumEditHex, 0x1C);

class TNumEditInt : public TNumEdit {
  public:
    void SetRange(int value, int min, int max);

    /* 0x08 */ int *m_number;
    /* 0x0C */ u8 field_0xC[0x4];
    /* 0x10 */ int m_isChanged;
    /* 0x14 */ int m_min;
    /* 0x18 */ int m_max;
};
CHECK_SIZEOF(TNumEditInt, 0x1C);

/* Its members are not known. */
class TNumEditFloat : public TNumEdit {
  public:
    void SetRange(float value, float min, float max);
};

#endif
