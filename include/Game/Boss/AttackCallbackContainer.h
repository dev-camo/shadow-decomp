#ifndef GAME_BOSS_ATTACKCALLBACKCONTAINER_H
#define GAME_BOSS_ATTACKCALLBACKCONTAINER_H

#include "Game/Collision/CharaColliAttack.h"
#include "layout_check.h"

/* AttackCallbackContainer (class name from RTTI, with no bases): a base class whose only member is
 * its vtable pointer. The six virtual functions are declared in the order of its vtable
 * (0x8055D348); the class has no virtual destructor. The first three implementations are empty
 * (0x80233574, 0x80233578, 0x8023357C) and inline: the vtable is emitted with the last three, in
 * BossVarParam.cpp, and the kept copies of the empty bodies lie in another unit's code. Each of the
 * last three (0x80335FFC, 0x80335D6C, 0x80335A80) binds one of the first three to this (the
 * pointers to member at 0x8055D324, 0x8055D330 and 0x8055D33C select vtable offsets 8, 0xC and
 * 0x10) through the same binding function (0x80336734) and returns the binding as a 0xC-byte
 * object, whose constructor (0x80335B1C) clears three words and then stores the binding; the
 * AttackCallback return type is inferred from that. The RTTI name of the binding's type in the DOL
 * contains boost::_mfi::mf1<void, AttackCallbackContainer,
 * SonicteamUSA::System::CharaColli::AttackCallbackParam &>, which gives the signature of the first
 * three. Boss control units install GetHitBeforeCallback as CharaColliAttack::m_hitBeforeCallback
 * and GetDamageCallback as m_damageCallback (names inferred from the calls in RunAttackCallbacks
 * and from the bosses' overrides). Nothing calls the middle pair, OnHitAfter and
 * GetHitAfterCallback. Its name is inferred from the other two: an attack object has three
 * callbacks, and AttackObject declares its three in the same order. */
class AttackCallbackContainer {
  public:
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {}
    virtual void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {}
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {}
    virtual AttackCallback GetHitBeforeCallback();
    virtual AttackCallback GetHitAfterCallback();
    virtual AttackCallback GetDamageCallback();
};
CHECK_SIZEOF(AttackCallbackContainer, 0x4);

#endif
