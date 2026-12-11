#ifndef GAME_DIABLONPARTSBODY_H
#define GAME_DIABLONPARTSBODY_H

#include "Game/CharaColliAttack.h"
#include "Game/Diablon.h"
#include "Game/DiablonPartsModelBase.h"
#include "Game/EffectElement.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_8040_vector_types.h"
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

/* Boss::Diablon::Parts::Body (class name from RTTI, with ModelBase as its only base): the root
 * part of the boss's model. The constructor creates the head, charge meter, shoulder, charge and
 * barrier parts at the matrices of its nodes, starts four effects and a sound, and creates a
 * sphere collider with an attack object for each of the eight entries of its collider table;
 * the first entry's attack also reports hits on the boss (OnDamage). OnAction plays the motion of
 * most action kinds (kind 12 only requests effect 0x228 and sound 0x7E42) and creates the beam and
 * bomb parts. While bit 0 of m_flags is set, Update moves the motion blend toward the angle to the
 * target. It then moves the colliders to their nodes and handles the motion events, and probes
 * the segment at the boss's x and z between the fixed world heights 10 and -10: when the probe
 * hits, it calls fn_80356400 at (boss x, 0.2, boss z), whatever the hit position or the boss's
 * height. The attack callbacks are bound to the raw Body pointer, so an attack that can still
 * invoke them needs the Body to be alive. Method and member
 * names are inferred, as are the pointer, reference and const spellings. The factory allocates
 * 0xF4 bytes. */
class Body : public ModelBase {
  public:
    /* An entry of the collider table (USA (GUPE8P) 0x805019CC; member names inferred). Every entry
     * gets a sphere collider of radius; ReplaceColliders replaces those of the entries whose
     * field_0x4 is set. The attack of an entry whose receivesDamage is set reports hits to
     * OnDamage, and SetAttackGroup raises the attacks of the entries whose attackGroup it is
     * given. */
    struct ColliderDesc {
        /* 0x0 */ float radius;
        /* 0x4 */ u8 field_0x4;
        /* 0x5 */ u8 receivesDamage;
        /* 0x8 */ s32 attackGroup;
    };

    Body(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *rootMatrix);
    virtual ~Body();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);

    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802D643C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802D6440(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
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

    /* The effects that StartEffects starts at nodes 9 to 12. */
    /* 0x28 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effects[4];
    /* The effect that OnAction starts at node 8 for kind 12; the destructor deactivates it. */
    /* 0x48 */ boost::weak_ptr< ::Effect::System::EffectElement> field_0x48;
    /* One collider and attack per entry of the collider table, at nodes 13 to 20. */
    /* 0x50 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colliders[8];
    /* 0x90 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attacks[8];
    /* 0xD0 */ UnkSoundHandle_801D3DC8 m_sound;
    /* Bit 0 is set while Update steers the turn blend (kind 1 actions with a turn direction). */
    /* 0xEC */ UnkBitFlags_80014E04 m_flags;
    /* The blend ratio that Update passes to fn_802DA80C while bit 0 of m_flags is set. */
    /* 0xF0 */ float m_blendRatio;
};
CHECK_SIZEOF(Boss::Diablon::Parts::Body, 0xF4);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" {
/* Creates the Body part beneath parent following rootMatrix and returns it (null when the
 * allocation fails). The return type and pointer spellings are inferred. */
Boss::Diablon::Parts::PartsBase *
fn_802D6214(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *rootMatrix);

/* Factories of the parts that the Body constructor creates (classes from the RTTI of the vtables
 * their constructors store): fn_802D7B64 creates a Parts::Charge, fn_802D80A0 and fn_802D8044 a
 * Parts::ChargeMeter, fn_802D82F0 a Parts::Head (with two matrices) and fn_802D86B4 a
 * Parts::Shoulder. They are defined with those parts, which are not decompiled yet; the return
 * type and pointer spellings are inferred, and the results are discarded. */
Boss::Diablon::Parts::PartsBase *
fn_802D7B64(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
Boss::Diablon::Parts::PartsBase *
fn_802D8044(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
Boss::Diablon::Parts::PartsBase *
fn_802D80A0(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
Boss::Diablon::Parts::PartsBase *
fn_802D82F0(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix,
            Fn8040Matrix34 *secondMatrix);
Boss::Diablon::Parts::PartsBase *
fn_802D86B4(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
}

#endif
