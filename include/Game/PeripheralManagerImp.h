#ifndef GAME_PERIPHERALMANAGERIMP_H
#define GAME_PERIPHERALMANAGERIMP_H

#include "Game/fn_8040E310.h"
#include "layout_check.h"

/* The peripheral manager interfaces and the implementations that fn_80349F28 installs (class
 * names from RTTI). The interfaces have inline destructors and pure virtual functions only: the
 * original's copies of their destructors and vtables are weak copies in GamePeripheralTask's
 * range, and the empty slots of the vtables give the number of pure functions. The signatures of
 * those functions are not recovered: the slot names are placeholders and the parameter lists are
 * unknown. */
namespace Sonicteam {
namespace System {
namespace Peripheral {

/* The pad manager interface, owned by fn_80009208's array (see fn_8040D8DC). */
class IManagerImp {
  public:
    virtual ~IManagerImp() {}
    virtual void UnkSlot0() = 0;
    virtual void UnkSlot1() = 0;
    virtual void UnkSlot2() = 0;
    virtual void UnkSlot3() = 0;
};
CHECK_SIZEOF(IManagerImp, 0x4);

/* The mouse manager interface, owned by Fn8040D640Owner (Game/fn_8040D640.h). */
class IMouseManagerImp {
  public:
    virtual ~IMouseManagerImp() {}
    virtual void UnkSlot0() = 0;
};
CHECK_SIZEOF(IMouseManagerImp, 0x4);

/* The keyboard manager interface, owned by fn_80177D1C's manager (Game/fn_8040D608.h). */
class IKeyboardManagerImp {
  public:
    virtual ~IKeyboardManagerImp() {}
    virtual void UnkSlot0() = 0;
    virtual void UnkSlot1() = 0;
    virtual void UnkSlot2() = 0;
};
CHECK_SIZEOF(IKeyboardManagerImp, 0x4);

/* The mouse emulated with a pad (inferred from the name). Its destructor and slot are at USA
 * (GUPE8P) 0x8040DFEC and 0x8040DF10, which are not decompiled. */
class Pad2MouseImplementor : public IMouseManagerImp {
  public:
    /* fn_80349F28 passes 3; the parameter type is inferred and the meaning of the value is not
     * established. */
    Pad2MouseImplementor(int arg) : field_0x4(arg) {}
    virtual ~Pad2MouseImplementor();
    virtual void UnkSlot0();

    /* 0x4 */ int field_0x4;
};
CHECK_SIZEOF(Pad2MouseImplementor, 0x8);

namespace Pad2Keyboard {

/* The keyboard emulated with a pad (inferred from the name). The constructor (USA 0x8040E274)
 * stores its argument (fn_80349F28 passes 3; parameter type inferred), constructs the 18 keys and clears the rest; the other
 * members are not recovered. */
class Implementor : public IKeyboardManagerImp {
  public:
    Implementor(int arg);
    virtual ~Implementor();
    virtual void UnkSlot0();
    virtual void UnkSlot1();
    virtual void UnkSlot2();

    /* 0x04 */ int field_0x4;
    /* 0x08 */ Fn8040E310Object m_keys[18];
    /* 0xE0 */ unsigned char field_0xE0[0x100 - 0xE0];
};
CHECK_OFFSETOF(Implementor, m_keys, 0x8);
CHECK_SIZEOF(Implementor, 0x100);

} // namespace Pad2Keyboard
} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

namespace PJSPeripheral {

/* The GameCube pad manager (inferred from the name). The constructor (USA 0x80358B14) clears four
 * halfwords and sets four bytes to -2; the members are not recovered. */
class ManagerImpGc : public Sonicteam::System::Peripheral::IManagerImp {
  public:
    ManagerImpGc();
    virtual ~ManagerImpGc();
    virtual void UnkSlot0();
    virtual void UnkSlot1();
    virtual void UnkSlot2();
    virtual void UnkSlot3();

    /* 0x4 */ unsigned char field_0x4[0x10 - 0x4];
};
CHECK_SIZEOF(ManagerImpGc, 0x10);

} // namespace PJSPeripheral

#endif
