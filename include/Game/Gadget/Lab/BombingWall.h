#ifndef GAME_GADGET_LAB_BOMBINGWALL_H
#define GAME_GADGET_LAB_BOMBINGWALL_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The two words that the gadget parameters "Type 0:Out 1:In" and "Range (point)" fill, in this
 * order. */
struct BombingWallParams {
    /* 0x0 */ u32 type; /* BombingWall::Type ("Type 0:Out 1:In") */
    /* 0x4 */ float range;
};
CHECK_SIZEOF(BombingWallParams, 0x8);

/* BombingWall (class name from RTTI): a wall that breaks when the switch of its com id is on, when
 * an explosion hits it, or, for TYPE_OUT only, when the nearest character comes within its range.
 * It then shows the break effect of its type, plays a sound, turns that switch on and finishes
 * (behaviour inferred). Method names marked "(name inferred)" are not original; all member names
 * are inferred. */
class BombingWall : public Gadget {
  public:
    /* Parameter "Type 0:Out 1:In" values (names from the descriptor label). */
    enum Type { TYPE_OUT = 0, TYPE_IN = 1, TYPE_COUNT = 2 };

    /* State values (names inferred from UpdateBody and OnDamage). */
    enum State {
        STATE_INTACT = 0,
        /* Set by an accepted explosion attack in OnDamage; breaks the wall on the next update. */
        STATE_BREAK_BY_ATTACK = 1,
        /* Set in UpdateBody when the switch is on or a player enters range (TYPE_OUT); breaks the
         * wall on the next update. */
        STATE_BREAK_BY_TRIGGER = 2
    };

    BombingWall(Task *parent, SetAdapter *owner);
    virtual ~BombingWall();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BOMBINGWALL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation, com id and parameters (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Calls CreateModel(0, 0) (the entry with id 0 of the model's second table), attaches the
     * character info to part 0 and registers OnDamage with that part's attack object (name
     * inferred). */
    void SetupModel();
    /* Places the model at the character info's position and rotation, and the target at its
     * position (name inferred). */
    void UpdateModelMatrix();
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ State m_state;
    /* 0x34 */ BombingWallParams m_params;
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x4C */ boost::shared_ptr<Target> m_target;
    /* 0x54 */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(BombingWall, 0x58);

#endif
