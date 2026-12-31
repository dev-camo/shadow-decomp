#ifndef GAME_GADGET_ARK_ARKCANNON_H
#define GAME_GADGET_ARK_ARKCANNON_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <vector>
#include "layout_check.h"

/* The two words that the gadget parameters "0:GRAND 1:AIR" and "RANGE m" fill, in this order. */
struct ArkCannonParams {
    /* 0x0 */ u32 type; /* ArkCannon::Type values ("0:GRAND 1:AIR") */
    /* 0x4 */ float range;
};
CHECK_SIZEOF(ArkCannonParams, 0x8);

/* ArkCannon (class name from RTTI): a cannon gadget with a model for each of its two types. As far
 * as the code shows (behaviour inferred), it waits until the nearest character comes within its
 * range, turns towards it, fires four shots, waits and starts again; attacks lower its health, and
 * when the health is used up it shows its break effect (the air type shows both break models) and
 * finishes. Method names marked "(name inferred)" are not original; all member names are
 * inferred. */
class ArkCannon : public Gadget {
  public:
    /* Parameter type values (names from s_paramInfo label "0:GRAND 1:AIR"; "GRAND" is the
     * original spelling for ground). */
    enum Type { TYPE_GROUND = 0, TYPE_AIR = 1, TYPE_COUNT = 2 };

    /* m_state values (names inferred from SetState and UpdateBody). */
    enum State { STATE_WAIT, STATE_TURN, STATE_FIRE, STATE_RELOAD, STATE_DESTROYED };

    /* m_attackFlags bits (names inferred). */
    enum AttackFlag {
        FLAG_DAMAGED,  /* set by every attack; nothing here reads it */
        FLAG_DESTROYED /* set when health is used up */
    };

    ArkCannon(Task *parent, SetAdapter *owner);
    virtual ~ArkCannon();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests ARKCANNON.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameters, turns the range into game units and
     * resets the health, the timers and the shot count (name inferred). */
    void InitFromOwner(SetAdapter *owner);
    /* Selects the model of the type and registers OnDamage with its attack object (name
     * inferred). */
    void SetupModel();
    /* Places the model at the character info's position and rotation, m_target at the position and
     * m_targets around it (name inferred). */
    void UpdateModelMatrix();
    /* True when the nearest character is closer than the range (name inferred). */
    bool IsTargetInRange();
    /* Turns the cannon towards the target by at most 45 degrees a second and returns whether the
     * angle left was smaller than this frame's turn (name inferred). */
    bool TurnToTarget(float dt, boost::shared_ptr<CharInfo> target);
    /* Fires shot number index at the target from the model frame that s_shotFrames gives (name
     * inferred). */
    void Fire(u32 index, boost::shared_ptr<CharInfo> target);
    /* Enters state and does its set-up (name inferred). */
    void SetState(State state);
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ ArkCannonParams m_params;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x48 */ boost::shared_ptr<Target> m_target;
    /* 0x50 */ std::vector<boost::shared_ptr<Target> > m_targets;
    /* 0x5C */ boost::weak_ptr<CharInfo> m_targetInfo; /* the character being aimed at */
    /* 0x64 */ State m_state;
    /* 0x68 */ BitSet32 m_attackFlags; /* AttackFlag bits */
    /* 0x6C */ float m_health;
    /* 0x70 */ float m_reloadTimer;
    /* 0x74 */ float m_shotTimer;
    /* 0x78 */ u32 m_shotCount;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(ArkCannon, 0x80);

#endif
