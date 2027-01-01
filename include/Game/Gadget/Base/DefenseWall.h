#ifndef GAME_GADGET_BASE_DEFENSEWALL_H
#define GAME_GADGET_BASE_DEFENSEWALL_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace DefenseWall {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * The constructor stores the table's default values. */
struct SetDefenseWallParams {
    SetDefenseWallParams() : width(40.0f), height(40.0f), depth(40.0f), speed(4.0f) {}

    /* 0x0 */ float width; /* the box's sizes, passed in this order to CreateBox and SetSize */
    /* 0x4 */ float height;
    /* 0x8 */ float depth;
    /* 0xC */ float speed; /* m_offset shrinks by speed times dt at each update while lowering */
};
CHECK_SIZEOF(SetDefenseWallParams, 0x10);

/* DefenseWall::SetDefenseWall (class name from RTTI; the gadget's descriptor is "DEFENSE WALL"): a
 * CONCRETEDOOR.BIN model on a character info that starts s_startOffset above the gadget's position.
 * When its collision box reports a collision, the wall moves down to the position by "speed" times
 * dt at each update. From the first update on, attacks subtract their damage from a health of 4,
 * and after one above 0.9 the wall ignores attacks until m_recoveryTime has counted 0.2 down by dt;
 * when the health runs out, the wall shows its crash effect and finishes (behaviour inferred).
 * Member names and the names of the non-virtual methods are inferred from the code. */
class SetDefenseWall : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody, ReadOwner, OnDamage and OnCollision). */
    enum State {
        STATE_START,    /* after construction or a reset */
        STATE_WAIT,     /* waiting for a collision */
        STATE_LOWERING, /* moving down towards m_position */
        STATE_LOWERED,  /* reached m_position */
        STATE_BROKEN,   /* set by OnDamage; next UpdateBody runs StartCrashEffect and Deactivate */
        STATE_FINISHED  /* next UpdateBody calls Finish */
    };

    SetDefenseWall(Task *parent, SetAdapter *owner);
    virtual ~SetDefenseWall();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests CONCRETEDOOR.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation and parameters from the owner, resets the state, health,
     * recovery time and offset, places the character info s_startOffset above the position and
     * copies the position and rotation for the collision object (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's matrix (name inferred). */
    void UpdateModelMatrix();
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Creates the collision box from m_colliPosition, m_colliRotation and the sizes, and wraps it
     * in m_charCollision with OnCollision as its collision callback (name inferred). */
    void SetupColli();
    /* Starts the crash effect (SetEffectCrash3D_R) with the clump of the crash part, at the wall's
     * position plus the part's (name inferred). */
    void StartCrashEffect();
    /* The collision callback: starts the lowering once the gadget waits (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    /* True in the states in which attacks count: STATE_WAIT, STATE_LOWERING and STATE_LOWERED
     * (name inferred). */
    bool IsDamageable() const {
        return m_state == STATE_WAIT || m_state == STATE_LOWERING || m_state == STATE_LOWERED;
    }

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x48 */ SetDefenseWallParams m_params;
    /* 0x58 */ State m_state;
    /* 0x5C */ float m_health;
    /* 0x60 */ float m_recoveryTime; /* attacks are ignored while it is above 0 */
    /* 0x64 */ Vector3 m_position;
    /* 0x70 */ float m_offset; /* the height of the character info above m_position */
    /* 0x74 */ Vector3 m_colliPosition;
    /* 0x80 */ Angle3 m_colliRotation;
};
CHECK_SIZEOF_GC(SetDefenseWall, 0x90);
CHECK_SIZEOF_PS2(SetDefenseWall, 0xB0);

} // namespace DefenseWall

#endif
