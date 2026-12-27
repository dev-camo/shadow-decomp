#ifndef GAME_CHARACOLLIATTACK_H
#define GAME_CHARACOLLIATTACK_H

#include "Game/AttackKind.h"
#include "Game/AttackResult.h"
#include "Game/Callback.h"
#include "Game/CharInfo.h"
#include "Game/AttackWeakList.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

class CharaColliBase;

} // namespace CharaColli
namespace Range {
class RangeBase;
} // namespace Range
namespace CharaColli {

/* What the callbacks of an attack get: who hits whom, where and how (class name from the RTTI names
 * of the weapon stick's and ThreatObj's bound callbacks; the names of the members are inferred,
 * except m_damage). CharaColliManager::RunAttackCallbacks fills it. Nothing is known to use more
 * than these 0x5C bytes, but the original class may be larger. */
class AttackCallbackParam {
  public:
    /* Clears the members from m_direction to m_result and leaves the others to the caller
     * (out-of-line copy at USA (GUPE8P) 0x800C6600). */
    AttackCallbackParam()
        : m_direction(0.0f, 0.0f, 0.0f), field_0x40(0.0f, 0.0f, 0.0f), m_speed(0.0f),
          m_damage(0.0f), m_result(ATTACK_RESULT_NONE) {}

    /* 0x00 */ boost::weak_ptr<CharaColliAttack> m_attacker;
    /* 0x08 */ boost::weak_ptr<CharaColliAttack> m_defender;
    /* The ranges with which the two touch. When two objects touch, RunAttackCallbacks stores both,
     * but when the second one hits the first it stores them the wrong way round. For an object that
     * a query found it knows only that object's range and stores it in m_defenderRange when that
     * object is hit (USA (GUPE8P) 0x800C63A8) and in m_attackerRange when it hits (0x800C64C8); the
     * other member is left alone. */
    /* 0x10 */ Range::RangeBase *m_attackerRange;
    /* BkWormBase's slot 0x70 (0x80192F14) compares this range's field_0x20 with 0xBBF, the frame id
     * (name inferred) that it also passes to its display's fn_8019448C. */
    /* 0x14 */ Range::RangeBase *m_defenderRange;
    /* Where they touch, and the normal there. */
    /* 0x18 */ Vector3 m_point;
    /* 0x24 */ Vector3 m_normal;
    /* Set by a callback to skip the callbacks after it. */
    /* 0x30 */ bool m_isCancelled;
    /* The direction in which the attack hits, set by the attacker's callback before the hit: mostly
     * from the attacker to m_point or along the attacker's velocity, and not always of length 1.
     * Damage callbacks turn or push the target by it. */
    /* 0x34 */ Vector3 m_direction;
    /* The damage callbacks of CityBombSmall, CityBombBig and CityGadget copy m_normal here.
     * EggLastMech's damage callback gives its effect this direction, but no attack sets it. */
    /* 0x40 */ Vector3 field_0x40;
    /* The attack's speed. The callbacks before a hit of bullets, meteors and others set it; no
     * damage callback reads it. */
    /* 0x4C */ float m_speed;
    /* What the hit takes from the health. EggCannon::DamageCallback of the North American Xbox
     * release prints it: "Damage:%f Hp:%f" (0x1C4AA0, USA (GUPE8P) 0x800CE5E4). */
    /* 0x50 */ float m_damage;
    /* What the damage callback answers. When two objects attack each other,
     * CharaColliManager::RunAttackCallbacks uses one parameter for both directions and does not
     * clear this in between, so the second damage callback finds the answer of the first. */
    /* 0x54 */ AttackResult m_result;
    /* The payload that the caller of CharaColliManager::RunAttackCallbacks passed (stored at USA
     * (GUPE8P) 0x800C63E0 and 0x800C64D4). The callbacks run before that function returns, so what
     * it points to only has to live for that call. The manager does not know its type (void pointer
     * inferred): the caller and the callbacks of its attack object agree on it. The sweeps of the
     * bullets (fn_8005AFE4, fn_8005A9D0 and one in BulletHoming.cpp) pass their result object
     * (UnkResult_80051B58), whose field_0x38 and field_0x34 are set by OnHitAfter of the bullet;
     * Vehicle::AirSaucer and Vehicle::BirdBase pass the hit's normal (Vector3), which their
     * callbacks read; all others pass null. */
    /* 0x58 */ void *m_payload;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(SonicteamUSA::System::CharaColli::AttackCallbackParam, 0x5C);
CHECK_OFFSETOF(SonicteamUSA::System::CharaColli::AttackCallbackParam, m_damage, 0x50);
CHECK_OFFSETOF(SonicteamUSA::System::CharaColli::AttackCallbackParam, m_result, 0x54);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Included here, after the parameter class, where the typedef used to be: the boost::function
 * instantiation it starts must stay at this point for the includers' code to keep its order. */
#include "Game/AttackCallback.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* What lets a collision object attack and be attacked (class name from the RTTI of its shared
 * pointer's count; the names of the members and functions are inferred).
 * CharaColliManager::CreateAttack gives one to a collision object; bullets, beams and sticks have
 * one of their own, without a collision object, and pass it to the manager together with what they
 * touch. CharaColliManager::RunAttackCallbacks lets one attack hit another when m_attackEnabled and
 * m_hitBeforeCallback are set in the first, m_damageEnabled and m_damageCallback in the second,
 * m_strength is above the second's m_defense and the second is not in m_hits. It then calls
 * m_hitBeforeCallback, the second's m_damageCallback and m_hitAfterCallback. */
class CharaColliAttack {
  public:
    CharaColliAttack()
        : m_damage(0.0f), m_strength(3), m_defense(0), m_kindFlags(0), m_attackEnabled(false),
          m_damageEnabled(false) {}

    /* Whether attack is in m_hits. Also true when attack no longer exists (USA (GUPE8P)
     * 0x8005AEAC). */
    bool HasHit(boost::weak_ptr<CharaColliAttack> attack) {
        if (attack.expired()) {
            return true;
        }
        for (AttackWeakListIterator it(m_hits.Begin()); it != m_hits.End(); it++) {
            if (!(*it).expired() && (*it).lock().get() == attack.lock().get()) {
                return true;
            }
        }
        return false;
    }

    /* Lets the attack hit others. The place of damage in the parameter list is inferred: the body
     * stores the three values in this order, and AttackObject's constructor loads the float between
     * the two words (USA (GUPE8P) 0x8019954C). */
    void SetAttack(int strength, float damage, int kindFlags, AttackCallback hitBeforeCallback,
                   AttackCallback hitAfterCallback) {
        m_attackEnabled = true;
        m_strength = strength;
        m_damage = damage;
        m_kindFlags = kindFlags;
        m_hitBeforeCallback = hitBeforeCallback;
        m_hitAfterCallback = hitAfterCallback;
    }
    /* Lets others hit the attack when their strength is above defense. */
    void SetDamageCallback(int defense, const AttackCallback &callback) {
        m_damageEnabled = true;
        m_defense = defense;
        m_damageCallback = callback;
    }
    /* Keeps this attack from hitting the other one from now on. */
    void AddHit(boost::weak_ptr<CharaColliAttack> attack) {
        m_hits.PushFront(attack);
    }

    /* Keeps this attack from hitting those in the other one's m_hits. */
    void CopyHits(boost::weak_ptr<CharaColliAttack> other) {
        if (!other.expired()) {
            boost::shared_ptr<CharaColliAttack> locked(other);
            if (locked.get() == 0) {
                return;
            }
            for (AttackWeakListIterator it(locked->m_hits.Begin()); it != locked->m_hits.End();
                 it++) {
                AddHit(*it);
            }
        }
    }

    /* 0x00 */ boost::weak_ptr<CharaColliBase> m_collision;
    /* 0x08 */ boost::weak_ptr<CharInfo> m_owner;
    /* 0x10 */ CallbackSlot<void, AttackCallbackParam &> m_hitBeforeCallback;
    /* 0x1C */ CallbackSlot<void, AttackCallbackParam &> m_damageCallback;
    /* 0x28 */ CallbackSlot<void, AttackCallbackParam &> m_hitAfterCallback;
    /* 0x34 */ float m_damage;
    /* An attack hits only what has a smaller defense. The strengths go from 0 to 5: mostly 1 for a
     * touch, 3 for the player's own attacks, sticks and vehicles, 4 for the attacks of enemies and
     * gadgets and 5 for bullets. Strength and defense are words here and single bytes in the PS2
     * release (SLUS-21261, stored at 0x2ED070 and 0x2EACC8), as an enumeration would be; nothing
     * names its values. */
    /* 0x38 */ int m_strength;
    /* Mostly 0 or 1; 2 for a player who attacks, 4 for what only a strength of 5 hits and 6 for
     * what nothing hits. */
    /* 0x3C */ int m_defense;
    /* What kind of attack it is. Unsigned (inferred): 0x80192F14 compares its masked bits with
     * cmplwi, which a signed field compared with an unsigned mask also gives. */
    /* 0x40 */ u32 m_kindFlags;
    /* 0x44 */ AttackWeakList m_hits; /* those that it does not hit (again) */
    /* 0x54 */ bool m_attackEnabled;
    /* 0x55 */ bool m_damageEnabled;
};
CHECK_SIZEOF(CharaColliAttack, 0x58);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Factory scope and scalar spellings are inferred; arg0 is unused. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
fn_8005A300(int arg0, boost::weak_ptr<CharInfo> owner, AttackCallback hitBeforeCallback,
            AttackCallback hitAfterCallback, float damage);
}

#endif
