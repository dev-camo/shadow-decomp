#ifndef GAME_BOSS_DIABLON_DIABLONPARTSBODY_H
#define GAME_BOSS_DIABLON_DIABLONPARTSBODY_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonPartsModelBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Body (class name from RTTI, with ModelBase as its only base): the root part
 * of the boss's model. The constructor creates the head, charge meter, shoulder, charge and barrier
 * parts at the matrices of its frames, starts four effects and a sound, and creates a sphere
 * collider with an attack object for each of the eight entries of its collider table; the first
 * entry's attack also reports hits on the boss (OnDamage). OnAction plays the motion of most action
 * kinds (TYPE_DEFEAT_START only requests COMMON_EFFECT_BOSS_END and SE_ZE066_DAMAGE3) and creates
 * the beam and bomb parts. While FLAG_TURN_BLEND is set in m_flags, Update moves the motion blend
 * toward the angle to the target. It then moves the colliders to their frames and handles the
 * motion events, and probes the segment at the boss's x and z between the fixed world heights 10
 * and -10: when the probe hits, it calls AddShadow at (boss x, 0.2, boss z), whatever the hit
 * position or the boss's height. The attack callbacks are bound to the raw Body pointer, so an
 * attack that can still invoke them needs the Body to be alive. Method and member names are
 * inferred, as are the pointer, reference and const spellings. The factory allocates 0xF4 bytes. */
class Body : public ModelBase {
  public:
    /* Bit indices in m_flags (name inferred from Update and OnAction). */
    enum Flag { FLAG_TURN_BLEND = 0 };
    /* The rows of the motion table (names inferred from the actions that play them). Of two rows
     * for one motion the first plays while Diablon::FLAG_TO_UNDER is set and the second while it is
     * clear (OnAction adds 0 or 1). */
    enum Motion {
        MOTION_FLY = 0,
        MOTION_FLY_FORWARD = 2,
        MOTION_FLY_BACK = 3,
        MOTION_TURN_RIGHT = 4,
        MOTION_TURN_LEFT = 6,
        MOTION_WIPE_START = 8,
        MOTION_WIPE_ATTACK = 9,
        MOTION_WIPE_END = 10,
        MOTION_BEAM_START = 11,
        MOTION_BEAM_AIM = 13,
        MOTION_BOMB_START = 15,
        MOTION_BOMB_EXPLODE = 17,
        MOTION_START = 19,
        MOTION_TO_UNDER = 20,
        MOTION_DEFEAT = 21,
        MOTION_HIT = 22,
        MOTION_COUNT = 23
    };
    /* An entry of the collider table (USA (GUPE8P) 0x805019CC; member names inferred). Every entry
     * gets a sphere collider of radius; ReplaceColliders (called on TYPE_EVENT_TO_UNDER) replaces
     * those of the entries whose replaceOnToUnder is set. The attack of an entry whose
     * receivesDamage is set reports hits to OnDamage, and SetAttackGroup raises the attacks of the
     * entries whose attackGroup it is given. */
    struct ColliderDesc {
        /* 0x0 */ float radius;
        /* 0x4 */ u8 replaceOnToUnder;
        /* 0x5 */ u8 receivesDamage;
        /* 0x8 */ s32 attackGroup;
    };

    Body(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *rootMatrix);
    virtual ~Body();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);

    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void SetAttackGroup(int group);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> CreateAttack(
        const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &collider,
        const ColliderDesc &desc);
    void ReplaceColliders();
    void CreateColliders();
    void UpdateColliders();
    void StopEffects();
    void StartEffects();
    void HandleMotionEvents();

    /* The effects that StartEffects starts at frames 9 to 12. */
    /* 0x28 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effects[4];
    /* The effect that OnAction starts at frame 8 for TYPE_DEFEAT_START; the destructor deactivates
     * it. */
    /* 0x48 */ boost::weak_ptr< ::Effect::System::EffectElement> m_defeatEffect;
    /* One collider and attack per entry of the collider table, at frames 13 to 20. */
    /* 0x50 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colliders[8];
    /* 0x90 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attacks[8];
    /* 0xD0 */ AudioLoopHandle m_sound;
    /* FLAG_TURN_BLEND is set while Update steers the turn blend (TYPE_MOVE actions with a turn
     * direction). */
    /* 0xEC */ BitSet32 m_flags;
    /* The blend ratio that Update passes to SetBlendRatio while FLAG_TURN_BLEND is set. */
    /* 0xF0 */ float m_blendRatio;
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Body, 0xF4);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Body, 0x110);

/* Creates the Body part beneath parent following rootMatrix and returns it (null when the
 * allocation fails). The name, return type and pointer spellings are inferred. */
PartsBase *CreateBody(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *rootMatrix);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
