#ifndef GAME_CHARACOLLIMOVEARGS_H
#define GAME_CHARACOLLIMOVEARGS_H

#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "layout_check.h"

class CharInfo;

namespace Vehicle {
class UnkCharaColliMoveRecord_803334A4;
} // namespace Vehicle

/* The argument of the callbacks that Vehicle::CharaColliMove calls (type name from the type
 * strings of the callback binders, for example "boost::_bi::bind_t<void, boost::_mfi::mf1<void,
 * Vehicle::AirSaucer, CharaColliMoveArgs &>, ...>" at USA (GUPE8P) 0x804CD0D8). Only the
 * members that Vehicle::AirSaucer's callback reads are mapped (USA 0x801B0CD4): it moves the
 * character info at 0x4 by the transform from the position and rotation at 0x28 and 0x34 to those
 * at 0xC and 0x18 (the meanings of the two sets are inferred from that use), and passes the record
 * at 0x0 on. The complete size is not known. */
struct CharaColliMoveArgs {
    /* 0x00 */ Vehicle::UnkCharaColliMoveRecord_803334A4 *field_0x0;
    /* 0x04 */ CharInfo *field_0x4;
    /* 0x08 */ u8 field_0x8[0xC - 0x8];
    /* 0x0C */ Fn8040Vector3 field_0xC;
    /* 0x18 */ UnkRotation3 field_0x18;
    /* The rotation order of field_0x18 (passed to fn_8040FFBC). */
    /* 0x24 */ int field_0x24;
    /* 0x28 */ Fn8040Vector3 field_0x28;
    /* 0x34 */ UnkRotation3 field_0x34;
    /* The rotation order of field_0x34 (passed to fn_8040FEBC). */
    /* 0x40 */ int field_0x40;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(CharaColliMoveArgs, 0x44);

/* The callback that Vehicle::CharaColliMove::fn_80335264 stores (typedef name inferred). Its
 * destructor (USA 0x8007FC44) and assignment (0x80094738) are the instances of the function1
 * template, and Vehicle::AirSaucer passes one built from a bound member function to
 * Vehicle::TVehicleBase::fn_801B61DC (0x801B25CC). */
typedef boost::function1<void, CharaColliMoveArgs &> CharaColliMoveCallback;
CHECK_SIZEOF(CharaColliMoveCallback, 0xC);

namespace Player {
class PlayerBase;
}

extern "C" {
/* Sets the collision-move callback on player->field_0x228 when non-null (USA (GUPE8P) 0x80078E58).
 * player must be non-null (unchecked). */
void fn_80078E58(Player::PlayerBase *player, const CharaColliMoveCallback &callback);
}

#endif
