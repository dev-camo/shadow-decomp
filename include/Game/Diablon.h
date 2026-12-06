#ifndef GAME_DIABLON_H
#define GAME_DIABLON_H

#include "Game/CharInfo.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Effect;
struct UnkDiablonCtrl_802D9E4C;

/* One of the three parameter tables at USA (GUPE8P) 0x80558710, 0x805587F4 and 0x805588D8
 * (placeholder name). The code at 0x802D8F54 passes one of them to the Diablon factory (0x802D9B18)
 * for Diablon::m_params: the first when the word at 0xA8 of lbl_8057D6A0 is 0x263, the second when
 * it is 0x265 and the third for any other value. The tables are 0xE4 bytes apart. Behavior::Move
 * and Desire::Move read the floats at 0x20 through 0x40; Parts::Beam reads the floats at 0x4C
 * through 0x58; Parts::Bomb grows its radius towards the float at 0x70 over the time at 0x74
 * (roles inferred). */
struct UnkDiablonParams_80558710 {
    /* 0x00 */ u8 field_0x0[0x20];
    /* Move desire fill time (0x20; must be nonzero on the in-cone, out-of-range path),
     * acceleration (0x24), damping (0x28), approach stop threshold (0x2C), direction threshold
     * used by Behavior::Move::Enter (0x30), retreat stop threshold used by Behavior::Move::Update
     * (0x34), forward-cone half-angle in degrees (0x38), and min/max target distances (0x3C, 0x40)
     * (roles inferred). */
    /* 0x20 */ float field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ u8 field_0x44[0x4C - 0x44];
    /* Beam's target-sampling delay, pitch limit, sweep angle and sweep duration (inferred). */
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;
    /* 0x54 */ float field_0x54;
    /* 0x58 */ float field_0x58;
    /* 0x5C */ u8 field_0x5C[0x70 - 0x5C];
    /* 0x70 */ float field_0x70;
    /* 0x74 */ float field_0x74;
    /* 0x78 */ u8 field_0x78[0xAC - 0x78];
    /* Message/voice ids passed to fn_801FAF00 by Behavior::Wipe (0xAC), Behavior::Beam (0xB0),
     * and Behavior::Bomb (0xB4) (roles inferred). */
    /* 0xAC */ s32 field_0xAC;
    /* 0xB0 */ s32 field_0xB0;
    /* 0xB4 */ s32 field_0xB4;
};
/* Checks only the recovered view; the complete extent is not established (tables are 0xE4 apart). */
CHECK_SIZEOF(Boss::Diablon::UnkDiablonParams_80558710, 0xB8);

/* Boss::Diablon::Diablon (class name from RTTI, with CharInfo as its only base): the boss's
 * character info. Its factory (0x802D9B18) allocates 0xD4 bytes; only the members that the parts
 * and behaviors use are mapped. The constructor (0x802D9878) clears m_effect and m_params. */
class Diablon : public CharInfo {
  public:
    /* Its vtable (0x80558C54) replaces the destructor (0x802D97EC) and fn_801DC980
     * (0x802D976C) and keeps CharInfo's other slots. */
    virtual ~Diablon();
    virtual void fn_801DC980(CharCommand *command);

    /* 0x64 */ u32 field_0x64;
    /* Passed to fn_802D9E4C (parts action broadcast) and fn_802D9ED8 (behavior transition). */
    /* 0x68 */ UnkDiablonCtrl_802D9E4C *field_0x68;
    /* The Boss::Diablon::Effect task that stores itself here in its constructor and clears the
     * pointer in its destructor (name inferred). */
    /* 0x6C */ Effect *m_effect;
    /* The constructor calls weak_ptr<CharInfo>'s constructor here. Parts::Beam locks it and
     * copies the character's position when it is nonempty (name inferred). */
    /* 0x70 */ boost::weak_ptr<CharInfo> m_target;
    /* The constructor and destructor also construct/destroy a weak CharInfo pointer here. */
    /* 0x78 */ boost::weak_ptr<CharInfo> field_0x78;
    /* 0x80 */ u8 field_0x80[0x88 - 0x80];
    /* Bitset accessed by fn_802D4ED4 (set), fn_802D4EF4 (clear) and fn_802D58FC (test). */
    /* 0x88 */ u32 field_0x88;
    /* The parameter table that the factory stores (name inferred). */
    /* 0x8C */ const UnkDiablonParams_80558710 *m_params;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the view ends at 0x90 of the 0xD4 bytes that the factory allocates, so a
     * memberwise copy would leave out the rest of the object. Declared and not defined. */
    Diablon(const Diablon &);
    Diablon &operator=(const Diablon &);
};
/* Checks only the recovered view; the factory's allocation gives a full size of 0xD4. */
CHECK_SIZEOF(Boss::Diablon::Diablon, 0x90);

} // namespace Diablon
} // namespace Boss

extern "C" {
/* Sets, clears, or tests bit `bit` in the Diablon state bitset at field_0x88 (behaviour from
 * their bodies; bit index is masked to 0..31 within each 32-bit word). */
void fn_802D4ED4(u32 *flags, s32 bit);
void fn_802D4EF4(u32 *flags, s32 bit);
bool fn_802D58FC(const u32 *flags, s32 bit);
/* Returns the horizontal (XZ) distance from diablon to its locked m_target, or 0.0f if m_target
 * is expired (behaviour from its body). */
float fn_802D94B8(const Boss::Diablon::Diablon *diablon);
/* Returns the dot product of Diablon's horizontal forward vector (0, 0, 1) rotated by
 * m_rotation.y with the normalized horizontal vector to m_target, or 1.0f if m_target is expired
 * (behaviour from its body). */
float fn_802D9570(const Boss::Diablon::Diablon *diablon);
}

#endif
