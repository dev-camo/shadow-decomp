#ifndef GAME_GADGET_COMMON_WARPHOLE_H
#define GAME_GADGET_COMMON_WARPHOLE_H

#include "Game/Common/CharCommand.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Player/Player.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class SetAdapter;

namespace WarpHole {

/* WarpHole::ManagerTask (class name from RTTI, with Task as its only base): the task that moves a
 * character to a position (behaviour inferred). The constructor sends the character a
 * ClrVelocityCommand and a Player::StartExternalControlCommand; Update then advances through the
 * states and, while the character still exists, places it with WarpCharacter and finally sends it a
 * Player::EndExternalControlCommand. Member names and the names of the static methods are
 * inferred. */
class ManagerTask : public Task {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0,
        STATE_FADING_OUT = 1, /* until the screen is covered */
        STATE_WARPED = 2,     /* the character is there; lasts two updates */
        STATE_LOADING = 3,    /* waits for the block manager */
        STATE_ARRIVED = 5
    };

    /* Bits of m_warpFlags (names inferred). */
    enum WarpFlag {
        FLAG_HAS_COM_ID = 0, /* the task has made the table entry of m_comId busy */
        FLAG_ARRIVED = 1     /* set when STATE_ARRIVED begins */
    };

    /* Stores the position, the user and the com id and, for a com id of 0 or more, makes its table
     * entry busy and sets FLAG_HAS_COM_ID. Sends the user the two commands, passes true to
     * CurrentStage::SetStopped, disables the pause menu and clears FLAG_ARRIVED. It calls through
     * user without testing it. */
    ManagerTask(Task *parent, const Vector3 &position,
                const boost::shared_ptr<Player::Player> &user, int comId);
    /* Makes the table entry idle when FLAG_HAS_COM_ID is set; unless the running stage action is
     * StageAction::Goal, passes false to CurrentStage::SetStopped when SaveMessageManager::IsHidden
     * is true (USA versions) or when PjsError::PadStatusChecker::GetState does not return 1 (the
     * others); then enables the pause menu. */
    virtual ~ManagerTask();
    /* Each update first enables the pause menu when SaveMessageManager::IsHidden is false. Then, by
     * state:
     * - STATE_START fades out with the logo (FadeManager::FadeOut) and plays SE_SY20_WARPIN.
     * - STATE_FADING_OUT, once the screen is covered: if the user still exists, places it at
     *   m_position with its own rotation through WarpCharacter (which has its own conditions) and,
     *   when there is a block manager, stores 2 in its m_waitFrames; then enters STATE_WARPED and
     *   clears m_counter (whether or not the user exists).
     * - STATE_WARPED, on the update that finds m_counter at 1 (the second in this state): when
     *   there is a block manager, calls its ForceUpdate and stores 2 in its m_waitFrames, then
     *   enters STATE_LOADING either way.
     * - STATE_LOADING, when there is a block manager and both its m_waitFrames and its m_loading
     *   are 0: sends the user, if it still exists, a Player::EndExternalControlCommand, fades in
     *   (FadeManager::FadeIn), plays SE_SY21_WARPOUT, enters STATE_ARRIVED and sets FLAG_ARRIVED.
     *   Otherwise it places the user again through WarpCharacter, if it still exists; without a
     *   block manager the task stays in this state.
     * - STATE_ARRIVED finishes a task without FLAG_HAS_COM_ID.
     * After the switch, in the same update, a task with both flags finishes when the user has not
     * expired and stands on the ground (IsPlayerOnGround). Update finishes a task with
     * FLAG_HAS_COM_ID only here (behaviour inferred). */
    virtual void Update(float dt);

    /* Create a ManagerTask under the Gadget root (names inferred). The save point's OnSelect
     * (0x80117668) calls the first, which passes -1 as the com id, so that the task uses no entry
     * of the table. The position and the user are taken by reference (inferred: the bytes pass
     * addresses). */
    static void Create(const Vector3 &position, const boost::shared_ptr<Player::Player> &user);
    static void Create(const Vector3 &position, const boost::shared_ptr<Player::Player> &user,
                       int comId);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position; /* where the character is placed */
    /* 0x34 */ boost::weak_ptr<Player::Player> m_user;
    /* The com id whose table entry the task sets when it is 0 or more. */
    /* 0x3C */ s32 m_comId;
    /* Counts the updates in STATE_WARPED; the constructor leaves it unset. */
    /* 0x40 */ s32 m_counter;
    /* 0x44 */ State m_state;
    /* 0x48 */ BitSet32 m_warpFlags; /* WarpFlag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(WarpHole::ManagerTask, 0x50);
CHECK_SIZEOF_PS2(WarpHole::ManagerTask, 0x60);

/* The search that the warp hole's command handler passes to FindPartner (name inferred). The
 * handler fills m_self and m_owner; FindPartner fills the rest when it finds the partner. Nothing
 * in this file reads m_self. */
struct PartnerSearch {
    PartnerSearch() : m_owner(0), m_found(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_self; /* the warp hole's character info */
    /* 0x08 */ SetAdapter *m_owner;                    /* the warp hole's owner */
    /* 0x0C */ Vector3 m_position;                     /* the partner's position */
    /* 0x18 */ boost::weak_ptr<CharInfo> m_user;       /* the character that used the hole */
    /* 0x20 */ bool m_found;
};
CHECK_SIZEOF_GC(WarpHole::PartnerSearch, 0x24);

/* WarpHole::SetWarpHole (class name from RTTI; the gadget's descriptor is "WARP_HOLE"): a warp hole
 * with COMMON_EFFECT_WARP and a collision sphere of radius 20 (in a GadgetCharCollision) at the
 * owner's position. On a UseCommand in STATE_ACTIVE, when its user still exists, it looks for
 * another owner of kind 0x1F with the same com id and, when it finds one and the user's character
 * info casts (dynamic_cast) to Player::Player, creates a ManagerTask that moves the user to that
 * owner's position (behaviour inferred). Member names and the names of the non-virtual methods are
 * inferred. */
class SetWarpHole : public Gadget {
  public:
    /* The values of m_state (names inferred). Nothing stores the last two. */
    enum State {
        STATE_START = 0,
        STATE_ACTIVE = 3,  /* the hole can be used */
        STATE_WAITING = 4, /* until no warp with the hole's com id is under way */
        STATE_FINISHED = 5
    };

    SetWarpHole(Task *parent, SetAdapter *owner);
    virtual ~SetWarpHole();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Calls Initialize of the WarpStateTable (name inferred). */
    static void Initialize();
    /* Calls Finalize of the WarpStateTable (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and com id, returns to STATE_START and passes
     * field_0x4C to Vector3::Clear (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Passes the character info's position to the effect while the effect exists (name
     * inferred). */
    void UpdateEffect();
    /* Clears the effect's active flag while the effect exists (name inferred). */
    void StopEffect();
    /* The character info's command handler (name inferred; see the class comment). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;  /* of the sphere */
    /* 0x40 */ boost::weak_ptr<Effect::System::EffectElement> m_effect; /* COMMON_EFFECT_WARP */
    /* 0x48 */ State m_state;
    /* 0x4C */ Vector3 field_0x4C; /* ReadOwner passes it to Vector3::Clear; not read here */
    /* 0x58 */ boost::weak_ptr<CharInfo> field_0x58; /* constructed and destroyed only */
    /* 0x60 */ s32 m_comId;                          /* the owner's com id (SetAdapter::GetComId) */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(WarpHole::SetWarpHole, 0x68);
CHECK_SIZEOF_PS2(WarpHole::SetWarpHole, 0x70);

} // namespace WarpHole

#endif
