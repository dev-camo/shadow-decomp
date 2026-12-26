#ifndef GAME_GIANTLANTERN_H
#define GAME_GIANTLANTERN_H

#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectElement.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GiMissionTarget.h"
#include "Game/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class GiantLanternSetState;

/* GiantLantern (class name from RTTI; the gadget's descriptor has the same name): a gadget without
 * a model of its own. A probe sphere around its character info carries an attack object, and an
 * attack whose flag word has bit 0x400 lights the lantern. Once lit it starts an effect at its
 * position, plays the sounds 0x7431 and 0x7430, sets the state of its com id, calls AddCount(1, 0)
 * on the mission that fn_800740E4 returns for 0 when it locks to a non-null pointer, calls
 * SetAdapter::KeepState on its owner and drops the object (GiMissionTarget::Create) that it shows
 * above itself while unlit (behaviour inferred). Method and member names are inferred unless they
 * are placeholders. */
class GiantLantern : public Gadget {
  public:
    GiantLantern(Task *parent, SetAdapter *owner);
    virtual ~GiantLantern();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * gadget under task root 11. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Passes the character info's position to the effect's base transform (SetBasePosition) when
     * the weak effect reference has not expired and locks to a non-null effect, and, while there
     * is an object, places it s_objectHeight above that position (name inferred). */
    void UpdatePositions();
    /* The attack object's callback that fn_80096B64 installs (behaviour inferred): an attack of a
     * player or NPC (IsAttackedByPlayerOrNpc) whose flag word has bit 0x400 lights the lantern
     * while it is unlit and is answered with 1; every other attack is answered with 5. */
    void OnAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The first callback passed to fn_80054DD0 (name inferred): stores the normalised direction
     * from the character info's position to param's field_0x18 in field_0x34, 10 in field_0x4C
     * and 1 in m_damage. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The second callback passed to fn_80054DD0 (name inferred); it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* Present while the lantern is unlit. */
    /* 0x40 */ boost::shared_ptr<GiMissionTarget> m_object;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Bit 0 is set by OnAttack when the lantern is lit and consumed by UpdateBody. */
    /* 0x50 */ UnkBitFlags_80014E04 m_flags;
    /* 0x54 */ GiantLanternSetState *m_data;
    /* 0x58 */ AudioLoopHandle m_sound;
    /* 0x74 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(GiantLantern, 0x78);

#endif
