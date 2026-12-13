#ifndef GAME_CHARACOLLIMOVEARGS_H
#define GAME_CHARACOLLIMOVEARGS_H

#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Vehicle {
class UnkCharaColliMoveRecord_803334A4;
} // namespace Vehicle

/* Position, Euler rotation and rotation-order word sampled from a CharaColliMove record by
 * fn_80333098 (placeholder name after its constructor at USA (GUPE8P) 0x80094F50; assignment at
 * 0x80094CC0). */
struct UnkPose_80094F50 {
    UnkPose_80094F50() {
        field_0xC.x = 0.0f;
        field_0xC.y = 0.0f;
        field_0xC.z = 0.0f;
    }

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ UnkRotation3 field_0xC;
    /* 0x18 */ int field_0x18;
};
CHECK_SIZEOF(UnkPose_80094F50, 0x1C);

/* The argument of the callbacks that Player::CharaColliMove and Vehicle::CharaColliMove call
 * (type name from the RTTI strings of the callback binders, e.g. USA (GUPE8P) 0x804B1440 and
 * 0x804CD0D8). Its constructor (0x80094F04) clears field_0x0, default-constructs field_0x4,
 * field_0xC and field_0x28; its destructor (0x80094E08) destroys field_0x4. */
struct CharaColliMoveArgs {
    CharaColliMoveArgs() : field_0x0(0) {}

    /* 0x00 */ Vehicle::UnkCharaColliMoveRecord_803334A4 *field_0x0;
    /* 0x04 */ boost::shared_ptr<CharInfo> field_0x4;
    /* 0x0C */ UnkPose_80094F50 field_0xC;
    /* 0x28 */ UnkPose_80094F50 field_0x28;
};
CHECK_SIZEOF(CharaColliMoveArgs, 0x44);

/* The callback that Player::CharaColliMove and Vehicle::CharaColliMove store (typedef name
 * inferred). Its destructor (USA 0x8007FC44) and assignment (0x80094738) are the instances of the
 * function1 template. */
typedef boost::function1<void, CharaColliMoveArgs &> CharaColliMoveCallback;
CHECK_SIZEOF(CharaColliMoveCallback, 0xC);

/* Thin wrapper around boost::function1<void, Arg> shared by Player::CharaColliMove and
 * Vehicle::CharaColliMove (placeholder name after its constructor at USA (GUPE8P) 0x80094F64;
 * IsValid is behavior-inferred). */
template <class Arg> struct UnkMoveCallback_80094F64 {
    UnkMoveCallback_80094F64() {}
    ~UnkMoveCallback_80094F64() {}

    UnkMoveCallback_80094F64 &operator=(const boost::function1<void, Arg> &callback) {
        m_func = callback;
        return *this;
    }

    bool IsValid() const {
        return !m_func.empty();
    }

    operator bool() const {
        return IsValid();
    }

    void operator()(Arg args) {
        if (!m_func.empty()) {
            m_func(args);
        }
    }

    boost::function1<void, Arg> m_func;
};

namespace Player {
class PlayerBase;
}

extern "C" {
/* Sets the collision-move callback on player->field_0x228 when non-null (USA (GUPE8P) 0x80078E58).
 * player must be non-null (unchecked). */
void fn_80078E58(Player::PlayerBase *player, const CharaColliMoveCallback &callback);
/* Samples the current pose of the collision-move record into out (USA (GUPE8P) 0x80333098). */
void fn_80333098(UnkPose_80094F50 *out, const Vehicle::UnkCharaColliMoveRecord_803334A4 *record);
/* Returns whether two collision-move records differ (USA (GUPE8P) 0x803331B0; behaviour inferred
 * from Player::CharaColliMove::fn_8009414C). */
bool fn_803331B0(const Vehicle::UnkCharaColliMoveRecord_803334A4 *left,
                 const Vehicle::UnkCharaColliMoveRecord_803334A4 *right);
}

#endif
