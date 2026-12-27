#ifndef GAME_UNKRESULT_80051B58_H
#define GAME_UNKRESULT_80051B58_H

#include "Game/CharaColliAttack.h"
#include "Game/CullingGroup.h"
#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class UnkParams_80051D10;

/* The object that fn_8005AFE4 returns by value (placeholder name; the original class is unknown).
 * Its constructor (0x80051B58) copies the vector at 0x805E07A0 into the three vectors, constructs
 * the weak pointer, clears the words at 0x2C and 0x30 and the byte at 0x35 and stores its argument
 * in the byte at 0x34; its copy constructor (0x80052844) also copies the word at 0x38, which gives
 * the size. The copy constructor and the destructor (0x800528C4, which destroys the weak pointer)
 * are implicit: both copies are byte for byte the members this compiler generates, and the laser
 * bullet's hit record keeps its constructor and destructor out of line (USA (GUPE8P) 0x80220F14 and
 * 0x80220EC8), which it does only when they call inline members of this class. fn_8005AFE4 sets
 * field_0x34 (and field_0x35) for a hit when attack is empty or HasDamageCallback returns false for
 * the hit object, and stops at that hit; the callbacks it runs for the other hits receive the
 * result's address (AttackCallbackParam::m_payload), and OnHitAfter of
 * Weapon::Bullet::ChaosSpear::ChaosSpear sets field_0x34 to 1 for ATTACK_RESULT_DAMAGED,
 * ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED (behaviour from the bodies). */
class UnkResult_80051B58 {
  public:
    /* Zero-initialises the three vectors, field_0x2C, field_0x30 and field_0x35, and stores hit in
     * field_0x34 (parameter name and bool type inferred from USA (GUPE8P) 0x80051B58). */
    UnkResult_80051B58(bool hit);
    /* Initialises the three vectors from pos, normal and dir, zeroes field_0x2C, field_0x30 and
     * field_0x35, and stores hit in field_0x34 (inferred from USA (GUPE8P) 0x80057428). */
    UnkResult_80051B58(bool hit, const Vector3 &pos, const Vector3 &normal, const Vector3 &dir)
        : field_0x0(pos), field_0xC(normal), field_0x18(dir), field_0x2C(0), field_0x30(0),
          field_0x34(hit), field_0x35(0) {}

    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ Vector3 field_0x18;
    /* 0x24 */ boost::weak_ptr<CharInfo> field_0x24;
    /* 0x2C */ u32 field_0x2C;
    /* 0x30 */ u32 field_0x30;
    /* 0x34 */ u8 field_0x34;
    /* 0x35 */ u8 field_0x35;
    /* 0x38 */ s32 field_0x38; /* the AttackResult of the last hit */
};
CHECK_SIZEOF(UnkResult_80051B58, 0x3C);

extern "C" {
/* Tests attack against the objects that fn_80021FE4 finds along the segment from start to end
 * (flags 3 and the culling group) and returns a result object (behaviour inferred; the meaning of
 * the result is unknown). */
UnkResult_80051B58
fn_8005AFE4(int group, const Vector3 *start, const Vector3 *end,
            const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
/* As fn_8005AFE4, with one more argument (USA (GUPE8P) 0x8005A9D0): when stopAtHit is nonzero, it
 * sets the result's field_0x34 once the callbacks for a hit have run (0x8005AD1C-0x8005AD28), so
 * that the test stops at the first object it hits (behaviour from its body; the parameter's name
 * and its bool type, read with clrlwi 24, are inferred). The laser bullet passes true. */
UnkResult_80051B58
fn_8005A9D0(int group, const Vector3 *start, const Vector3 *end,
            const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack,
            bool stopAtHit);
/* Returns a result built by the constructor at 0x80051B58 with 0 when the owner in params has
 * expired. Otherwise it calls fn_8005AFE4 with group and attack on the segment that ends at params'
 * field_0x10 and starts at the point of the line through field_0x10 along field_0x1C (normalised)
 * nearest to the locked owner's position, so that it tests what lies between the owner and the
 * muzzle (USA (GUPE8P) 0x8005B1F8; behaviour from its body, the references are inferred). */
UnkResult_80051B58
fn_8005B1F8(const UnkParams_80051D10 &params, int group,
            const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
/* Tests the segment from start to end without an attack object, excluding the hits of owners whose
 * m_userID is userID, unless that is -1 (USA (GUPE8P) 0x8005B2F0; behaviour from its body). */
UnkResult_80051B58 fn_8005B2F0(int group, const Vector3 *start, const Vector3 *end, int userID);
/* Like fn_8005B1F8, without an attack object: calls fn_8005B2F0 with the locked owner's m_userID
 * (USA (GUPE8P) 0x8005B490; behaviour from its body). */
UnkResult_80051B58 fn_8005B490(const UnkParams_80051D10 &params, int group);
/* Returns the result of the function at 0xC of the record that fn_80051C34 uses for kind, called
 * with params and arg2, when the pointer and that function are set, and otherwise a result built by
 * the constructor at 0x80051B58 with 0 (behaviour from its body). The GunLift vehicle passes
 * Weapon::Kind::GunBattery and 5.0f. */
UnkResult_80051B58 fn_80051AF0(Weapon::Kind::Id kind, const UnkParams_80051D10 &params, float arg2);
}

/* Requests a hit effect for a result whose field_0x34 and field_0x35 are set and whose field_0x2C
 * is nonzero without bit 0x20000: the id is the entry of s_hitEffects at index field_0x30 for kind
 * 1, and 0x199, 0x257, 0x25B and 0x25C for kinds 2 to 5; other kinds request nothing. The effect is
 * placed at field_0x0 along field_0xC, has no owner and is not kept (name inferred; USA (GUPE8P)
 * 0x802B3FE8; behaviour from its body, the void return and the reference are inferred). */
void PlayBulletHitEffect(int kind, const UnkResult_80051B58 &hit);

#endif
