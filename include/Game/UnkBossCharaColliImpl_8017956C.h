#ifndef GAME_UNKBOSSCHARACOLLIIMPL_8017956C_H
#define GAME_UNKBOSSCHARACOLLIIMPL_8017956C_H

#include "Game/UnkPtrList_80028B30.h"
#include "layout_check.h"

class BossVarParam;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
}
} // namespace System
} // namespace SonicteamUSA

/* The object of the BossCharaColli task (placeholder name after its constructor); its functions
 * are defined in BossCharaColli.cpp. EggMecaCtrlUnit_AttackCallback's constructor walks its
 * probes. */
/* The boss's collision probes. The constructor makes probes only when the variables have a
 * character info and a motion and the table has records at field_0x14; it then walks them up to the
 * one whose shape list is null and whose index is -1: a record makes a probe from its shape list
 * when it has one, then from the boss resource's entry at its index unless that is -1 (replacing
 * the first probe). When the probe is not null, its byte 0x2C is set, it is kept in the list, and
 * CreateAttack creates its attack object, which gets the record's settings when the returned
 * pointer locks (it is empty for a probe that fails CreateAttack's dynamic cast). The constructor
 * moves to the next record after every record, also after one whose null probe it did not keep (USA
 * (GUPE8P) 0x801797BC), while Update takes the records in order from the first and moves to the
 * next one only after a non-null probe (0x801790D8); so once a probe has failed, each later probe
 * is paired in Update with an earlier record than the one that made it. Update writes to an attack
 * object only when the variables' field_0x18 has changed since the last update and the probe's
 * attack object still exists: it sets byte 0x55 to 0, or to the record's field_0x20 when field_0x18
 * is zero, and byte 0x54 to 1 when the variables' field_0x1A is non-zero and to 0 otherwise. It
 * then moves the character info only when the table has a sphere at field_0x1C and fn_80021CA4
 * returns a list of what the sphere touches: it adds to the position the sum of the push vectors of
 * the list's non-null hits, scaled by the variables' field_0x58, field_0x5C and field_0x60
 * (behaviour inferred). */
class UnkBossCharaColliImpl_8017956C {
  public:
    UnkBossCharaColliImpl_8017956C(BossVarParam *param);
    ~UnkBossCharaColliImpl_8017956C();
    void Update(float arg);

    /* 0x00 */ UnkPtrList_80028B30<SonicteamUSA::System::CharaColli::CharaColliBase> m_probes;
    /* 0x10 */ BossVarParam *m_param;
    /* The value of the variables' field_0x18 at the last update; 1 from the constructor. */
    /* 0x14 */ u8 field_0x14;
};
CHECK_SIZEOF(UnkBossCharaColliImpl_8017956C, 0x18);

#endif
