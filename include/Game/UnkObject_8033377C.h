#ifndef GAME_UNKOBJECT_8033377C_H
#define GAME_UNKOBJECT_8033377C_H

#include "Game/TVehicleBase.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x28-byte object that Vehicle::AirSaucer and Vehicle::Walker allocate in their constructors
 * and keep at 0x9C and 0xA8 (placeholder name; USA (GUPE8P) constructor 0x8033377C, which
 * receives the vehicle, and destructor 0x8033372C). Only the vector at 0xC, which both read, is
 * mapped. The behaviour of the members is not established; they are named after their addresses,
 * and the meanings in the parameter names are inferred from AirSaucer's uses. */
class UnkObject_8033377C {
  public:
    explicit UnkObject_8033377C(Vehicle::TVehicleBase *vehicle);
    ~UnkObject_8033377C();

    bool fn_803334F0();
    bool fn_80333518();
    bool fn_80333540();
    void fn_80333568();
    /* AirSaucer passes the position to move from and the movement, both of which it reads back,
     * and its probes to ignore (or null). */
    void fn_80333590(Fn8040Vector3 *position, Fn8040Vector3 *movement, int arg2,
                     UnkContainer_80097D98 *ignored);
    void fn_80333700(bool value);
    void fn_80333708(float dt);

    /* 0x00 */ u8 field_0x0[0xC];
    /* 0x0C */ Fn8040Vector3 field_0xC;
    /* 0x18 */ u8 field_0x18[0x28 - 0x18];

  private:
    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_8033377C(const UnkObject_8033377C &);
    UnkObject_8033377C &operator=(const UnkObject_8033377C &);
};
CHECK_SIZEOF(UnkObject_8033377C, 0x28);

#endif
