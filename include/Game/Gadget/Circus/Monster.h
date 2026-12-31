#ifndef GAME_GADGET_CIRCUS_MONSTER_H
#define GAME_GADGET_CIRCUS_MONSTER_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/Circus/MonsterCharInfo.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. ReadOwner converts all four from
 * metres to the game's units. */
struct MonsterParams {
    /* 0x0 */ float minSpeed; /* "MIN_SPPED m/sec" */
    /* 0x4 */ float maxSpeed; /* "MAX_SPPED m/sec" */
    /* 0x8 */ float accel;    /* "ACCEL m/sec^2" */
    /* 0xC */ float decel;    /* "DECEL m/sec^2" */
};
CHECK_SIZEOF(MonsterParams, 0x10);

/* Monster (class name from RTTI; the gadget's descriptor has the same name): the MONSTER.BIN model
 * on path 0x22. The MonsterControl gadgets pass it their kind (MonsterControlParams::Kind) through
 * its MonsterCharInfo. After KIND_START and its start motion it moves along the path. Its target
 * speed is the minimum speed while the distance of the character that PlayerManager::GetPlayer
 * returns along the monster's negative z axis, less the collision object's depth, is below
 * m_leadDistance, and the maximum speed otherwise. Each update that finds that character moves it
 * along the path by a step made from the length of its previous displacement: the step moves
 * towards the target speed multiplied by the current dt, by at most the acceleration (the
 * deceleration when the step shrinks) multiplied by dt squared. It passes its motion's
 * MOTION_EVENT_ATTRIBUTE to its particle control and MOTION_EVENT_SOUND_FRAME to the sound player.
 * The Chaos Blast of a player or NPC finishes it (behaviour inferred). Method names marked "(name
 * inferred)" are not original; all member names are inferred. */
class Monster : public Gadget {
  public:
    /* The values of m_state (names inferred, the last one from the motion). */
    enum State {
        STATE_WAITING = 0,  /* for KIND_START */
        STATE_STARTING = 1, /* until MOTION_START has ended */
        STATE_WALKING = 2   /* along the path */
    };

    /* The numbers of the motions of PR0300MONSTER.MTP, with their names in that file. */
    enum Motion { MOTION_START = 1, MOTION_WALK = 2 };

    Monster(Task *parent, SetAdapter *owner);
    virtual ~Monster();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    virtual bool IsFinished();

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests MONSTER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the parameters from the owner and scales them (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation (name inferred). */
    void UpdateModelMatrix();
    /* Acts on the kind of a MonsterControl gadget (name inferred): KIND_START starts a waiting
     * monster, KIND_MISS takes 75 units off m_leadDistance of a walking one and KIND_END finishes
     * it; each plays SE_Z4079_SCREAM when it acts. */
    void OnControl(MonsterControlParams::Kind kind);
    /* The callback of the collision object's attack object (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<MonsterCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ MonsterParams m_params;
    /* 0x50 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::PathCtrl> m_path;
    /* 0x60 */ State m_state;
    /* UpdateBody compares the character's distance along the monster's negative z axis, less the
     * collision object's depth, with this: below it the target speed is the minimum speed,
     * otherwise the maximum speed. The length of the previous displacement then moves towards the
     * target speed multiplied by dt, by at most the acceleration or deceleration multiplied by dt
     * squared, and gives the step along the path; 150 units at first. */
    /* 0x64 */ float m_leadDistance;
    /* 0x68 */ bool m_started; /* an update has run in STATE_STARTING */
    /* 0x6C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(Monster, 0x78);

#endif
