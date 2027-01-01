#ifndef GAME_GADGET_COMMON_TURNOVER_H
#define GAME_GADGET_COMMON_TURNOVER_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/LineTarget.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "rw/rwcore.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace TurnOver {

/* The gadget parameters in the order of the descriptors' table (names from the table's strings).
 * The constructor clears them before reading them from the owner. */
struct TurnOverParams {
    TurnOverParams() : model(0), blast(0) {}

    /* 0x0 */ s32 model; /* the model entry to show */
    /* 0x4 */ s32 blast; /* no code here reads it */
};
CHECK_SIZEOF(TurnOverParams, 0x8);

/* TurnOver::TurnOverTask (class name from RTTI): the gadget of the "TANK" and "TURNOVER"
 * descriptors. Their Create functions differ only in the model file (TANK.BIN or TURNOVER.BIN) and
 * in the resource key that the constructor passes with it to ResourceManager::GetData and
 * CreateGadgetModelInfo (the common or the stage's gadget file). The gadget shows the model entry
 * that the parameter "model" selects and keeps a LineTarget on the segment between the model's
 * frames 1000 and 1001. In STATE_IDLE, a ReadyCommand requests MOTION_ON of the entry
 * (GadgetModelInfo::RequestMotion) and enters STATE_LIFTING. In STATE_LIFTING, a UseCommand records
 * its user, requests MOTION_UP and enters STATE_TURNING, and a CancelCommand clears the user,
 * requests MOTION_OFF and enters STATE_CANCELLING, which returns to STATE_IDLE. After STATE_TURNING
 * the gadget waits in STATE_WAITING and STATE_FINISHING and then finishes (see UpdateBody).
 * ScoreCommands go on to the recorded user (see OnCommand). Behaviour inferred; method, member and
 * state names are not original, and the parameters' pointer, reference and const spellings are
 * inferred. */
class TurnOverTask : public Gadget {
  public:
    /* The values of m_state (names inferred from the commands and motions that lead to them). */
    enum State {
        STATE_RESET = 0,
        STATE_IDLE = 1,
        STATE_LIFTING = 2,
        STATE_CANCELLING = 3,
        STATE_TURNING = 4,
        STATE_WAITING = 5,
        STATE_FINISHING = 6
    };

    /* The bits of m_soundFlags (name inferred). Nothing uses bit 0. */
    enum SoundFlag {
        /* STATE_LIFTING has made its lift-up sound request, whether or not the lookup found a
         * sound; an accepted ReadyCommand clears it. */
        SOUND_FLAG_LIFTUP_REQUESTED = 1
    };

    /* The numbers of the motions of a model entry, named after the endings of their names in
     * TANK.MTP and in most of the turn-over models' files: "_on", "_up" and "_off". In three of the
     * files they end in "_up", "_flp" and "_dwn". */
    enum Motion { MOTION_ON = 1, MOTION_UP = 2, MOTION_OFF = 3 };

    /* What PlaySound plays, named after the suffixes in its code: "_liftup" and "_cancel". */
    enum Sound { SOUND_LIFTUP = 0, SOUND_CANCEL = 1 };

    /* modelKey goes to ResourceManager::GetData and CreateGadgetModelInfo together with fileName:
     * the common gadget file for "TANK", the stage's for "TURNOVER". After building the collision
     * object (CreateColli), the constructor passes -1 to the collision object's Disable when
     * m_charCollision is not null; the UseCommand later passes -1 to its Enable. */
    TurnOverTask(Task *parent, SetAdapter *owner, ResourceKey modelKey, const char *fileName);
    virtual ~TurnOverTask();
    /* Advances the model (unchecked), and the particle control and m_charCollision when they exist,
     * by dt, runs the state, then calls UpdatePositions. The timer tests are m_timer <= 0.0f (false
     * for NaN).
     * - STATE_RESET: when there is a model, creates the particle control (CreateGadgetParticleCtrl)
     *   and hands it to the model's parts (GadgetUtility::AddPartToParticleCtrl); passes 4 to its
     *   PlayRefExternal when there is one; enters STATE_IDLE.
     * - STATE_IDLE: nothing (it waits for a ReadyCommand).
     * - STATE_LIFTING: while SOUND_FLAG_LIFTUP_REQUESTED is clear, counts m_timer down by dt and,
     *   once it is <= 0, passes SOUND_LIFTUP to PlaySound and sets the bit, also when there is no
     *   such sound.
     * - STATE_CANCELLING: once the model's IsMotionEnd reports true for the entry, enters
     *   STATE_IDLE, passes 1 to the particle control's Play when there is one, passes 5 and the
     *   character info's position to GadgetUtility::StartVibrationWithPos and SOUND_CANCEL to
     *   PlaySound, whose lookup can fail as well.
     * - STATE_TURNING: when m_motion has expired, enters STATE_WAITING, passes -1 to the collision
     *   object's Disable when m_charCollision is not null and passes 8, 2.0 and the character
     *   info's position to GadgetUtility::StartTimedVibrationWithPos. Otherwise, when
     *   stMtnControlWorkFlag(motion, 0, 3, ST_MTN_FLAG_CTRL_READ) is nonzero, it enters
     *   STATE_WAITING and calls Disable(-1) the same way (without the
     *   GadgetUtility::StartTimedVibrationWithPos call); in either case of that test it then passes
     *   the sound id of MOTION_EVENT_SOUND_FRAME and the character info's position to
     *   AudioManager::Play (which returns without playing for the id 0xFFFF) and passes the value
     *   of MOTION_EVENT_ATTRIBUTE to the particle control's Play (when there is one), for each
     *   event that stMtnGetEventData reports.
     * - STATE_WAITING: counts m_timer down (from the 2 seconds that the UseCommand set); once it is
     *   <= 0, sets it to 1.5, passes -1.0 to the model's StartBlink and enters STATE_FINISHING.
     * - STATE_FINISHING: counts m_timer down; once it is <= 0, calls Gadget::Deactivate and
     *   finishes the task. */
    virtual void UpdateBody(float dt);
    /* Rereads the owner (ReadOwner). When the parameter "model" has changed, releases the particle
     * control and m_charCollision and calls the model's DisableAllCollisionSettings,
     * ReleaseAllMotions and DeleteAllModels; it then returns at once unless the model has an entry
     * with the new value (GadgetModelInfo::HasModel), and otherwise shows that entry and finds
     * frames 1000 and 1001 again. The collision object is not rebuilt. Then (also when the
     * parameter is unchanged) it queues a debug cross at each end of the line target's segment and
     * a debug line between them, calls UpdatePositions and UpdateLineTarget, the model's
     * UpdateMotion and DrawDebug, and m_charCollision's DrawDebug when m_charCollision is not
     * null. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Create the gadget under the Gadget root for the "TANK" and "TURNOVER" descriptors (names
     * inferred). */
    static void CreateTank(SetAdapter *owner);
    static void CreateTurnOver(SetAdapter *owner);
    /* Request TURNOVER.BIN and TANK.BIN (names inferred). */
    static void InitializeTurnOver();
    static void InitializeTank();
    /* The descriptors' unload hooks; do nothing (names inferred). */
    static void FinalizeTurnOver();
    static void FinalizeTank();

    /* Reads the position and rotation from the owner, copies the owner's parameter block into
     * m_params only when its size is 8 (SetAdapter::GetParams flags the owner otherwise) and
     * returns to STATE_RESET (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info, turned about the y axis by the character info's
     * rotation, then gives the line target the segment from frame 1000 to frame 1001 of the
     * model, both raised by 1 (name inferred). Neither the model nor the line target is checked. */
    void UpdatePositions();
    /* When there is a line target, sets its range to s_lineTargetRange and passes the z axis,
     * turned about the y axis by the character info's rotation, to SetDirection (name inferred). */
    void UpdateLineTarget();
    /* The character info's command handler (name inferred; see the class comment). Each accepted
     * ReadyCommand, UseCommand or CancelCommand calls UpdatePositions after it requests the motion.
     * - ReadyCommand, only in STATE_IDLE: sets m_timer to 0.2, clears SOUND_FLAG_LIFTUP_REQUESTED
     *   and passes 1 to the particle control's Play when there is one.
     * - UseCommand, only in STATE_LIFTING: sets m_timer to 2, keeps the motion control of the entry
     *   (GadgetModelInfo::GetMotionPlayWork) in m_motion, passes 2 to the particle control's Play
     *   when there is one and -1 to the collision object's Enable when m_charCollision is not null.
     * - CancelCommand, only in STATE_LIFTING: clears m_user.
     * - ScoreCommand, in any state: while m_user still locks, passes it a new ScoreCommand with the
     *   received one's numbers (a null pointer when the allocation fails). */
    void OnCommand(CharCommand &command);
    /* The attack's callback before a hit: sets param.m_isCancelled when the attack object of
     * param's m_defender and its owner still exist and the owner's category is CATEGORY_PLAYER. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit; it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Builds the collision object of the model entry from its collision file
     * (GadgetModelInfo::GetCollisionData) and its motion control
     * (GadgetModelInfo::GetMotionPlayWork) with CreateGeneralBone, only when the file is not null
     * and the motion control still locks; when the collision object's attack object exists, gives
     * it the two callbacks above with the strength 3, the damage 999 and the kinds of bullets,
     * sticks, lasers, explosions and homing bullets (SetAttack); then wraps the collision object in
     * m_charCollision (name inferred). */
    void CreateColli();
    /* Releases m_charCollision (name inferred). */
    void ReleaseColli();
    /* Plays the sound with the name of the model and the suffix that sound selects behind it, when
     * there is one (name inferred). */
    void PlaySound(Sound sound);

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<LineTarget> m_lineTarget;
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x50 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* The motion control of the model entry, kept by the UseCommand. */
    /* 0x58 */ boost::weak_ptr<_stMtnPlayWork> m_motion;
    /* The user of the last accepted UseCommand; an accepted CancelCommand clears it; resets do not
     * touch it. */
    /* 0x60 */ boost::weak_ptr<CharInfo> m_user;
    /* 0x68 */ State m_state;
    /* The model's frames with the ids 1000 and 1001 (null when not found), searched by the
     * constructor and by a reset that changes the model entry; nothing checks them for null. */
    /* 0x6C */ RwFrame *m_frame1000;
    /* 0x70 */ RwFrame *m_frame1001;
    /* Seconds left in STATE_LIFTING (before the lift-up sound), STATE_WAITING and STATE_FINISHING.
     * A UseCommand or CancelCommand that arrives before STATE_LIFTING's timer is <= 0 leaves that
     * state without the lift-up sound (the UseCommand sets the timer to 2, which STATE_WAITING
     * later counts down). */
    /* 0x74 */ float m_timer;
    /* 0x78 */ s32 m_modelIndex; /* the entry identifier passed to the model lookups */
    /* 0x7C */ TurnOverParams m_params;
    /* 0x84 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* SoundFlag bits. The constructor starts them clear; ReadOwner and ResetFromOwner do not touch
     * them. */
    /* 0x88 */ BitSet32 m_soundFlags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(TurnOverTask, 0x90);

} // namespace TurnOver

#endif
