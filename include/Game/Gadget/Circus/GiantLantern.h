#ifndef GAME_GADGET_CIRCUS_GIANTLANTERN_H
#define GAME_GADGET_CIRCUS_GIANTLANTERN_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class GiantLanternSetState;

/* GiantLantern (class name from RTTI; the gadget's descriptor has the same name): a gadget without
 * a model of its own. A collision sphere around its character info carries an attack object, and an
 * attack with fire lights the lantern. Once lit it starts an effect at its position, plays
 * SE_Z4049_IGNITE and SE_Z4048_TORCHFIRE, sets the state of its com id, adds one to the count of
 * the dark mission if there is one, calls SetAdapter::KeepState on its owner and drops the mission
 * target (GiMissionTarget::Create) that it shows above itself while unlit (behaviour inferred).
 * Method and member names are inferred unless they are placeholders. */
class GiantLantern : public Gadget {
  public:
    /* Bit indices in m_flags (name inferred from OnDamage and UpdateBody). */
    enum Flag { FLAG_IGNITE_PENDING = 0 };

    GiantLantern(Task *parent, SetAdapter *owner);
    virtual ~GiantLantern();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * gadget under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Passes the character info's position to the effect's base transform (SetBasePosition) when
     * the weak effect reference has not expired and locks to a non-null effect, and, while there is
     * a mission target, places it s_missionTargetHeight above that position (name inferred). */
    void UpdatePositions();
    /* The damage callback (behaviour inferred): a player or NPC (IsAttackedByPlayerOrNpc) who
     * attacks with fire lights the lantern while it is unlit and gets ATTACK_RESULT_DAMAGED. Every
     * other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback before a hit (name inferred): stores the normalised direction from the
     * character info's position to param's m_point in m_direction, 10 in m_speed and 1 in
     * m_damage. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit (name inferred); it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* Present while the lantern is unlit. */
    /* 0x40 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* FLAG_IGNITE_PENDING is set by OnDamage when a player or NPC hits the unlit lantern with
     * fire. The next UpdateBody lights the lantern and clears the flag. */
    /* 0x50 */ BitSet32 m_flags;
    /* 0x54 */ GiantLanternSetState *m_data;
    /* 0x58 */ AudioLoopHandle m_sound;
    /* 0x74 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF_GC(GiantLantern, 0x78);
CHECK_SIZEOF_PS2(GiantLantern, 0xA0);

#endif
