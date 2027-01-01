#ifndef GAME_PLAYER_PLAYERMOTION_H
#define GAME_PLAYER_PLAYERMOTION_H

#include "Game/Player/ExternalMotion.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/System/MaterialParam.h"
#include "Game/Math/Geometry.h"
/* Ahead of boost/function.hpp: the compiler emits the members of class templates in the order in
 * which the templates are defined, and WeaponLockonBase.cpp needs those of std::vector first. */
#include <vector>
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct _stMtnPlayWork;
namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
class PlayerBase;
struct IKEventArgs;

/* A node of a character's model, for the code that places something at a hand, a foot or the head
 * (all names inferred). The derived motion task says which matrix belongs to it. */
struct PlayerMotionNode {
    /* Takes the position and the two directions from the matrix, and the movement from the change
     * of the position. Without a matrix the node stands at the origin and does not move. Does
     * nothing for a node that nobody has asked for. */
    void Update();

    /* 0x00 */ Matrix34 *matrix;
    /* 0x04 */ Vector3 position;
    /* 0x10 */ Vector3 forward;
    /* 0x1C */ Vector3 up;
    /* 0x28 */ Vector3 movement;
    /* Whether the matrix comes from the motion of the body. The others wait for the motions of the
     * hands (UpdateHandNodes). */
    /* 0x34 */ bool isBodyNode;
    /* Whether PlayerMotion::GetNode has given the node to anybody. */
    /* 0x35 */ bool isUsed;
};
CHECK_SIZEOF_GC(PlayerMotionNode, 0x38);

/* The motion of a character: the base of Shadow's motion task (Shadow::ShadowMotion) and of those
 * of the NPCs (Npc::NpcMotion). The behaviours ask for a state with SetMotion, and the derived
 * class plays the motions that its character has for it. The task is its owner's m_motion as long
 * as it lives. Class and base names from RTTI; the names of the functions, the members and the
 * enumerators are inferred. The bodies of seven virtual functions are empty here. Their out-of-line
 * copies at 0x8006C090-0x8006C0B0 in USA (GUPE8P) open the Player::Npc::Sonic::MotionImpl file,
 * after the preceding file's static initialiser at 0x8006C054. The slots at 0x24 and 0x28 of the
 * vtable are taken to be overloads of one name (SetIKTarget). MWCC emits the inline copies of
 * overloads in reverse declaration order, and the copy that takes the callback (0x8006C09C) comes
 * before the one that takes the matrix (0x8006C0A0). With two names the copies follow the
 * declarations. */
class PlayerMotion : public Task {
  public:
    /* What the character does. The names follow the behaviours that ask for the states. The PS2
     * release (SLUS-21261) keeps a state in one byte. */
    enum State {
        STATE_IDLE,
        STATE_RUN,
        STATE_PARALLEL_MOVE,
        STATE_FALL,
        STATE_LANDING,
        STATE_JUMP,
        STATE_JUMP_DASH,
        STATE_DIRECTIONAL_JUMP, /* to the side or backwards */
        STATE_SLIDING,
        STATE_BRAKE,
        STATE_BRAKE_2, /* for MODE_BRAKE_2 of Behavior::Ground, which nothing requests */
        STATE_OTTOTTO,
        STATE_SPIN, /* rolled up */
        STATE_EDGE_HANG,
        STATE_HANG,
        STATE_VERTICAL_HANG,
        STATE_WALL_JUMP,
        STATE_WALL_HANG_RIGHT, /* the wall is on the right */
        STATE_WALL_HANG_LEFT,
        STATE_WALL_RUN_RIGHT,
        STATE_WALL_RUN_LEFT,
        STATE_GRIND,
        STATE_RAIL_SWITCH,
        STATE_GRIND_THROW,
        STATE_THROW,
        STATE_PICKUP_OBJECT,
        STATE_PICKUP_WEAPON,
        STATE_CAST_WEAPON, /* drops the weapon (CastWeaponCommand) */
        STATE_TURN_OVER,
        STATE_HOMING_JUMP,
        STATE_GROUND_ATTACK,
        STATE_GROUND_ATTACK_STICK, /* with a weapon of the type Weapon::Type::Stick */
        STATE_GRIND_ATTACK,        /* with such a weapon on a rail */
        STATE_AIR_ATTACK,
        STATE_AIR_ATTACK_STICK,
        STATE_AIR_SHOT, /* with any other weapon */
        STATE_CHAOS_BLAST,
        STATE_CHAOS_CONTROL,
        STATE_LAUNCH,
        STATE_STREAM,
        STATE_STREAM_HANG,
        STATE_DAMAGE,
        STATE_DEAD,
        STATE_SUPER, /* Super Shadow's flight */
        STATE_SUPER_JUMP_DASH,
        STATE_SUPER_DAMAGE,
        STATE_FIRST_MEET,
        STATE_EXTERNAL, /* a motion that SetExternalMotion brought */
        STATE_MAX       /* also "no state yet" */
    };

    /* The nodes that GetNode gives. The PS2 release takes one byte for them. The names fit Shadow's
     * skeleton. An NPC can have other bones there: Tails has those of the left leg in the slots of
     * the right leg, and the other way round. */
    enum Node {
        NODE_EFFECT, /* m_effectMatrix */
        NODE_PLAYER, /* m_playerMatrix */
        NODE_HEAD,
        NODE_RIGHT_HAND,
        NODE_RIGHT_HAND_MODEL, /* a node of the hand's own model if it has one, else the hand */
        NODE_LEFT_HAND,
        NODE_LEFT_HAND_MODEL,
        NODE_RIGHT_TOE,
        NODE_RIGHT_FOOT,
        NODE_LEFT_TOE,
        NODE_LEFT_FOOT,
        NODE_BODY,
        NODE_EXTRA_1, /* what only this character has: a tail, a feather or the muzzle of a gun */
        NODE_EXTRA_2,
        NODE_MAX
    };

    /* The limbs that can reach for a target. The PS2 release takes one byte for them. */
    enum Limb {
        LIMB_RIGHT_ARM, /* holds an object */
        LIMB_LEFT_ARM,  /* holds a weapon */
        LIMB_RIGHT_LEG,
        LIMB_LEFT_LEG
    };

    /* Indexes into m_effects. Nothing uses the last one, 5. */
    enum EffectSlot {
        EFFECT_SLOT_JUMP = 0,
        EFFECT_SLOT_BARRIER = 1,
        EFFECT_SLOT_INVINCIBLE = 2,
        EFFECT_SLOT_BELT = 3,
        EFFECT_SLOT_AWAKE = 4,
        EFFECT_SLOT_MAX = 6
    };

    /* Bits of m_stateFlags. */
    enum Flag {
        FLAG_AIMING = 0,
        FLAG_LOOK_AT_TARGET = 1,
        FLAG_UPDATED = 2, /* the models stand where the motion put them in this frame */
        FLAG_HIDDEN = 3
    };

    /* What Update does in the derived classes. The PS2 release takes one byte for it. */
    enum Mode {
        MODE_SETUP, /* waits for the character's archive */
        MODE_RUN
    };

    PlayerMotion(Task *parent, const boost::shared_ptr<PlayerBase> &owner);
    virtual ~PlayerMotion();
    virtual void Update(float dt);

    /* Changes to state and blends into its motion during blendFrames. Does nothing when the
     * character is in that state already. Shadow ignores every call while the status bit Electric
     * is set. */
    virtual void SetMotion(State state, float blendFrames) = 0;

    /* Appends the clumps of the character's models to objects, if FLAG_UPDATED is set. */
    virtual void CollectClumps(std::vector<void *> &objects) = 0;

    /* Changes the models of the hands to another pair. */
    virtual void SelectHandPair(int pair) {}

    /* Plays a motion that is not one of the states' (STATE_EXTERNAL). */
    virtual void SetExternalMotion(const ExternalMotion &motion, float blendFrames) {}

    /* Let a limb reach for a target: for a fixed matrix, or for the position that callback gives in
     * each frame. The weight goes from 0 (the motion alone) to 1 (the target is reached). Only
     * Shadow can do this. The North American Xbox release passes callback by value (0x9BB50). */
    virtual void ClearIKTarget(Limb limb) {}
    virtual void SetIKTarget(Limb limb, const Matrix34 &target) {}
    virtual void SetIKTarget(Limb limb, boost::function1<void, IKEventArgs &> callback) {}
    virtual void SetIKWeight(Limb limb, float weight) {}
    virtual float GetIKWeight(Limb limb) {
        return 0.0f;
    }

    /* Gives the motion controls of the hands. This version, for a character without them, sets both
     * to null. Shadow's leaves both as they are until his resources are loaded, because the task of
     * the hands does not exist before. */
    virtual void GetHandPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right);

    /* Returns the frame that the eyelids show, 0 for a character whose eyelids do not move. */
    virtual int GetEyelidFrame();

    /* Show or hide the character's models. */
    virtual void Show() = 0;
    virtual void Hide() = 0;

    /* Continues the motion from this frame in the next update. */
    void SetRequestedFrame(float frame);

    /* Sets a number that the motion of some states depends on, for example the speed of a run or
     * the side to which the character changes rails. */
    void SetMotionParameter(float parameter);

    State GetMotionState();

    /* Returns a node. From then on each update keeps it up to date. */
    PlayerMotionNode *GetNode(Node node);

    _stMtnPlayWork *GetPlayWork();

    /* Lets the head turn to the position that the player looks at
     * (PlayerTargetBase::GetLookAtPosition), or stops that. */
    void SetLookAtTarget(bool enabled);

    /* Raise the weapon or lower it again. IsAimed returns true once it is all the way up. */
    void SetAiming(bool enabled);
    bool IsAimed();

    /* SetLight chooses the light for the models. UpdateLight passes it on, or light 3 while the
     * weapon fires (Player::WeaponBase::HasFired). */
    void SetLight(int lightNum);
    void UpdateLight();

    void SetAlpha(float alpha);
    MaterialParam *GetMaterialParam();

    /* For the updates of the derived classes: */

    /* Starts the requested motions unless they are playing already. */
    void ApplyRequestedMotions();

    /* Starts both requested motions at once, without blending into them. */
    void StartMotionPair();

    /* Passes the events of the current frame on: to the player's handler, and as sounds, effects
     * and attacks. Then copies the flags of the motion control to the player's
     * m_motionWorkFlags. */
    void DispatchMotionEvents();

    /* The current frame as a part of the motion, 0 at its start and 1 at its end. */
    float GetMotionProgress();
    void SetMotionProgress(float progress);

    /* Returns by how many frames the motion advances in this update. When two motions are blended,
     * it is the speed at which the second one keeps step with the first. */
    float CalcFrameSpeed();

    /* Update the nodes on the body after its motion, and the others after those of the hands. */
    void UpdateBodyNodes();
    void UpdateHandNodes();

    /* 0x028 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effects[EFFECT_SLOT_MAX];
    /* 0x058 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x060 */ BitSet32 m_stateFlags;
    /* Nothing uses it. The type is inferred from the PS2 release (SLUS-21261), where a vector takes
     * 16 aligned bytes: only with one here m_nodes stands at 0x100 there (0x3ABE88). */
    /* 0x064 */ Vector3 field_0x64;
    /* The position and the rotation of the player. The first matrix is 0.12 m higher and 0.16 m
     * further ahead, where the middle of a rolled-up player is. */
    /* 0x070 */ Matrix34 m_effectMatrix;
    /* 0x0A0 */ Matrix34 m_playerMatrix;
    /* 0x0D0 */ PlayerMotionNode m_nodes[NODE_MAX];
    /* The id of the character's first motion. The derived classes number the motions from 1. */
    /* 0x3E0 */ unsigned int m_firstMotionId;
    /* The same for Super Shadow. No constructor sets it. Shadow::Super::Impl::WaitForResources does
     * once the motions are loaded (USA (GUPE8P) 0x8027EE90), and nothing shows that this always
     * comes before ShadowMotion's first use of it. */
    /* 0x3E4 */ int m_firstSuperMotionId;
    /* 0x3E8 */ _stMtnPlayWork *m_playWork;
    /* Counts the updates of a player with the status bit InvincibleForTime, who is hidden at odd
     * counts. No constructor sets it, so nothing says where it starts. */
    /* 0x3EC */ unsigned int m_blinkCount;
    /* 0x3F0 */ int m_lightNum;
    /* 0x3F4 */ MaterialParam m_materialParam;
    /* The ids of the motions: the second one is blended over the first, or -1. */
    /* 0x420 */ int m_requestedMotions[2];
    /* 0x428 */ State m_previousMotionState;
    /* 0x42C */ State m_motionState;
    /* 0x430 */ float m_blendFrames;
    /* 0x434 */ float m_requestedFrame; /* -1 for none */
    /* 0x438 */ float m_motionParameter;
    /* 0x43C */ float m_speedFactor; /* 1 for the speed at which the motion was made */
    /* 0x440 */ int m_currentMotions[2];
    /* 0x448 */ float m_blendRatio; /* the part of the second motion, 0 to 1 */
    /* 0x44C */ float m_frameSpeed;
    /* 0x450 */ int m_phase; /* how far the current state has got, from 0 */
    /* Nothing uses it (type inferred). The PS2 release has it too: the members of the derived
     * classes begin at 0x6C0 there (0x48BFB4), and without it they would begin at 0x6B0. */
    /* 0x454 */ u32 field_0x454;

  private:
    /* Declared and not defined; the executable has no copy of either. */
    PlayerMotion(const PlayerMotion &);
    PlayerMotion &operator=(const PlayerMotion &);
};
CHECK_SIZEOF_GC(PlayerMotion, 0x458);
CHECK_OFFSETOF(PlayerMotion, m_owner, 0x58);
CHECK_OFFSETOF_GC(PlayerMotion, m_effectMatrix, 0x70);
CHECK_OFFSETOF_GC(PlayerMotion, m_playerMatrix, 0xA0);
CHECK_OFFSETOF_GC(PlayerMotion, m_nodes, 0xD0);
CHECK_OFFSETOF_GC(PlayerMotion, m_playWork, 0x3E8);
CHECK_OFFSETOF_GC(PlayerMotion, m_materialParam, 0x3F4);
CHECK_OFFSETOF_GC(PlayerMotion, m_requestedMotions, 0x420);
CHECK_OFFSETOF_GC(PlayerMotion, m_phase, 0x450);

/* Returns true when the player's motion has reached its end, as of the last DispatchMotionEvents
 * (name inferred). The behaviours wait for this before they change. */
bool IsMotionEnd(const boost::shared_ptr<PlayerBase> &player);

} // namespace Player

#endif
