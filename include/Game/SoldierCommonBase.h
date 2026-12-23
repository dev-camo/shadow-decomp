#ifndef GAME_SOLDIERCOMMONBASE_H
#define GAME_SOLDIERCOMMONBASE_H

#include "Game/EnemyWalkerCommon.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

struct UnkParameters_8018ED00;

/* One of the four records at SoldierCommonBase::field_0x288 (placeholder name; the original type
 * name is unknown). Its constructor (0x8018EE4C) clears the vector and zeroes the other three
 * members. */
struct UnkSoldierEntry_8018EE4C {
    UnkSoldierEntry_8018EE4C();

    /* 0x00 */ Vector3 field_0x0;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ int field_0x14;
};
CHECK_SIZEOF(UnkSoldierEntry_8018EE4C, 0x18);

/* Original RTTI name; BkSoldierBase and GunSoldier::GunSoldierBase derive from it. Its members
 * follow EnemyWalkerCommon's and its constructor (0x8018ED74) initialises them. Its vtable adds
 * six pure slots (0x238-0x24C): two of its own, named after BkSoldierBase's implementations,
 * then four overrides of secondary-base slots that it redeclares pure. */
class SoldierCommonBase : public EnemyWalkerCommon {
  public:
    SoldierCommonBase(UnkEnemyKind kind);
    inline virtual ~SoldierCommonBase();
    /* Returns an int for the record field_0x288[index] (the BkSoldierBase and GunSoldierBase
     * implementations switch on the record's field_0x14). */
    virtual int fn_8018D6E4(int index) = 0;
    /* Returns 0 to 3, derived from field_0x274 in both implementations; fn_801989D4 stores it in
     * field_0x27C and selects by it the records it sets up. */
    virtual int fn_8018D694() = 0;
    /* Redeclared pure here: the four secondary-base slots that fill the rest of this class's
     * vtable (0x240-0x24C, zero in USA 0x80531B9C), in that order. */
    virtual int fn_80191A58() = 0;
    virtual void fn_801A7FA0() = 0;
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) = 0;
    virtual void fn_801A84DC() = 0;

    void fn_801989D4(const UnkParameters_8018ED00 &parameters, const Vector3 &position);
    void fn_80198B5C();
    /* WaitAction_Moving::Update nests these calls in SetTimer. The compiler emits
     * both bodies immediately after Update (USA 0x80188DF4 and 0x80188E04), before the empty
     * EnemyDispFunc slot at 0x80188E0C. The index is unchecked. The constructor initializes
     * field_0x280 at 0x8018EE30 and the waiting states keep it in the range 0 to 3. */
    float fn_80188DF4(int index) {
        return field_0x288[index].field_0xC;
    }
    int fn_80188E04() {
        return field_0x280;
    }
    /* Returns the weapon type, which fn_801989D4 copies from the parameters. Matching workaround:
     * an inferred inline member (name inferred); no release has a copy. The fn_8019B3A0 of
     * BkSoldierBase and GunSoldierBase load the type before they build the weapon's first
     * constructor argument (USA (GUPE8P) 0x8018DD7C against 0x8018DD88 and 0x80197C3C against
     * 0x80197C48), where the compiler reads an inline function's result. In the plain form the
     * second argument names the member, which is then read after the calls of the first. Revisit
     * when a release with a copy turns up. */
    int GetWeaponType() const {
        return field_0x278;
    }

    /* 0x270 */ bool field_0x270;
    /* 0x274 */ int field_0x274;
    /* 0x278 */ int field_0x278;
    /* 0x27C */ int field_0x27C;
    // Index into field_0x288, set by the SoldierCommonAI WaitAction states.
    /* 0x280 */ int field_0x280;
    /* 0x284 */ float field_0x284;
    /* 0x288 */ UnkSoldierEntry_8018EE4C field_0x288[4];
};
CHECK_SIZEOF(SoldierCommonBase, 0x2EC);

#endif
