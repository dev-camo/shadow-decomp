#ifndef GAME_GADGET_RUINS_STONESTATUE_H
#define GAME_GADGET_RUINS_STONESTATUE_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Common/Target.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The state that the owner remembers between the creations of a stone statue (class name from
 * RTTI, derived from SetAdapterState): the health that attacks use up (name inferred). The
 * constructor leaves it unset; StoneStatue::ReadOwner resets it. */
class StoneStatueSetState : public SetAdapterState {
  public:
    StoneStatueSetState() {}
    virtual ~StoneStatueSetState() {}

    /* Restores the full health (name inferred). */
    void Reset() {
        m_health = 2.0f;
    }

    /* 0x04 */ float m_health;
};
CHECK_SIZEOF(StoneStatueSetState, 0x8);

/* The gadget parameters in the order of the descriptor's table ("ACTIVE 0:off 1:On",
 * "MIRROR 0:off 1:On", "RANGE_RADIUS m", "RANGE_HEIGHT m"). ReadOwner converts the two ranges from
 * metres to the game's units. */
struct StoneStatueParams {
    /* 0x0 */ u32 active; /* turns to a character in range and puts a weapon down when broken */
    /* 0x4 */ u32 mirror; /* the model index, and the index of the break file */
    /* 0x8 */ float rangeRadius;
    /* 0xC */ float rangeHeight;
};
CHECK_SIZEOF(StoneStatueParams, 0x10);

/* StoneStatue (class name from RTTI): the gadget of a stone statue (model file STONESTATUE.BIN)
 * that breaks when attacks have used up its health and, when it is active, turns to the nearest
 * character once one has come into its range (behaviour inferred). Method names marked "(name
 * inferred)" are not original. */
class StoneStatue : public Gadget {
  public:
    StoneStatue(Task *parent, SetAdapter *owner);
    virtual ~StoneStatue();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests STONESTATUE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, the rotation and the parameters from the owner, clears m_tracking and
     * restores the remembered health to 2 (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Puts the model and the target where the character info is (name inferred). */
    void UpdateModelMatrix();
    /* Whether the character nearest to the statue is inside the range cylinder: within
     * rangeRadius horizontally, and from s_rangeDepth below the statue's position (m_charInfo) up
     * to rangeHeight above that (name inferred). */
    bool IsCharacterInRange();
    /* Turns the statue about its y axis towards the nearest character by at most 40 degrees a
     * second, and not at all when it is less than 5 degrees off (name inferred). */
    void TurnToCharacter(float dt);
    /* The attack object's callback (behaviour inferred): an attack takes its damage off the
     * remembered health, and a statue whose health is used up breaks. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Plays the break sound and effect, puts a Weapon::Kind::BlackSword on the ground when the
     * statue is active (SetWeapon::WeaponTask) and finishes the gadget (name inferred). */
    void Break();
    /* Queues a debug cylinder of the range (name inferred). */
    void DrawRange();

    static const char *s_name;

    /* Set once a character has come into the range; the statue then keeps turning to the nearest
     * character (name inferred). */
    /* 0x30 */ bool m_tracking;
    /* 0x34 */ StoneStatueParams m_params;
    /* 0x44 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x4C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x54 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* The sound that plays while the statue turns. */
    /* 0x5C */ AudioLoopHandle m_sound;
    /* 0x78 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x80 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF_GC(StoneStatue, 0x88);
CHECK_SIZEOF_PS2(StoneStatue, 0xA0);

#endif
