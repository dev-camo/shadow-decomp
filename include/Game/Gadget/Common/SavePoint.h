#ifndef GAME_GADGET_COMMON_SAVEPOINT_H
#define GAME_GADGET_COMMON_SAVEPOINT_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/Common/SavePointSelect.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SavePoint {

/* SavePoint::SavePoint (class name from RTTI; the gadget's descriptor is "SAVEPOINT"): a gadget
 * with the model of SAVEPOINT.BIN. The touch of a player saves the stage once (SaveStage). The
 * gadget then creates its second model, the entry with id 1 of the same file, which gets the first
 * model's matrix, and sets SetAdapter::FLAG_TYPE_SPECIFIC of the owner, which lets a later gadget
 * of the same owner start in STATE_SAVED.
 *
 * A UseCommand sent to the character info of a saved gadget asks for the menu of the save points.
 * The update after the next opens it when CanSave and SavePointSelect::HasCheckpointFile are true
 * and SavePoints::CountSaved is above 0: it creates a SavePointSelectTask under the Gadget root
 * (the callbacks are assigned without checking the allocation), binds OnSelect and OnCancel to it,
 * passes true to CurrentStage::SetStopped for g_gameState.currentStage and disables the pause menu.
 * The request is dropped when CanSave is false; while only one of the other two conditions is
 * missing it stays for the next update. The PauseWatch task that the constructor creates drops it
 * while the game is paused. Behaviour inferred; method and member names marked "(name inferred)"
 * are not original. */
class SavePoint : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0,
        STATE_WAITING = 1,   /* for the touch of a player */
        STATE_SAVED = 2,     /* the stage has been saved here */
        STATE_SELECTING = 3, /* a SavePointSelectTask is open, until one of its callbacks */
        STATE_UNUSED_4 = 4   /* nothing stores it */
    };

    /* Flag bits (names inferred). */
    enum Flag {
        FLAG_USED = 0,       /* a UseCommand came since the last update */
        FLAG_OPEN_SELECT = 1 /* the menu is to be opened; set by the update that clears FLAG_USED */
    };

    SavePoint(Task *parent, SetAdapter *owner);
    virtual ~SavePoint();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root; nothing is constructed when the allocation fails
     * (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SAVEPOINT.BIN and calls SavePointSelect::Initialize (name inferred). */
    static void Initialize();
    /* Calls SavePointSelect::Finalize (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info, copies its parameter block
     * into m_priority only when the owner's parameter size is 4 (SetAdapter::GetParams compares it
     * at 0x800C9DD4), returns to STATE_START and sets SetAdapter::FLAG_SAVED of the owner (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Starts from g_identityMatrix. When the first model pointer is not null, applies the character
     * info's position and its y, x and z rotations (in that order) and gives the matrix to the
     * first model. The second model, when it exists, then gets the same matrix (the unmodified one
     * when the first model pointer is null) (name inferred). */
    void UpdateModelMatrix();
    /* The first model's collision callback; acts only in STATE_WAITING (see the class comment; name
     * inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* The SavePointSelectTask's first callback. When the argument's word is not -1, it copies the
     * position of that save point for player 0 and, when the character info that
     * PlayerManager::GetPlayer returns for g_player1Id is alive, passes the vector and that info
     * cast to Player::Player (an empty pointer when the cast fails) to
     * WarpHole::ManagerTask::Create, which creates a task that moves that character to the vector.
     * The cast result is not checked: the call at 0x80117738 receives it as it is, and when the
     * task's allocation succeeds its constructor dereferences it (0x80129D28): when the cast has
     * failed, that dereferences an empty pointer. If that call returns (or is not made), it then
     * returns to STATE_SAVED and passes 10.0 to the first model's DisableCollisionCallbacks without
     * checking the model pointer (name inferred). */
    void OnSelect(SavePointSelect::Args &args);
    /* The SavePointSelectTask's second callback: returns to STATE_SAVED, passes false to
     * CurrentStage::SetStopped for g_gameState.currentStage unless the running stage action is
     * StageAction::Goal, and enables the pause menu again; the argument is not used (name
     * inferred). */
    void OnCancel(SavePointSelect::Args &args);
    /* The character info's command handler: a UseCommand sets FLAG_USED in STATE_SAVED; nothing
     * else happens (name inferred). */
    void OnCommand(CharCommand &command);
    /* Whether a save may start: false while g_gameState.isPaused is set, when
     * ResultManager::IsFinished is false for the singleton, or when the running stage action is
     * StageAction::Goal; otherwise whether SaveMessageManager::IsHidden is true, tested in that
     * order (name inferred). */
    bool CanSave();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_secondModel;
    /* 0x48 */ State m_state;
    /* 0x4C */ s32 m_priority;   /* the "priority" parameter */
    /* 0x50 */ BitSet32 m_flags; /* Flag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SavePoint, 0x58);

/* SavePoint::PauseWatch (class name from RTTI; the name it stores is "PauseWatch::PauseWatch"): a
 * task that the gadget's constructor creates as the gadget's child (nothing is constructed when the
 * allocation fails). Each update clears both flags of the gadget while g_gameState.isPaused is set
 * (behaviour inferred; the member name is inferred). */
class PauseWatch : public Task {
  public:
    /* Stores flags and keeps the task running while the others are paused. */
    PauseWatch(Task *parent, BitSet32 *flags);
    /* Clears m_gadgetFlags before Task's destructor runs. */
    virtual ~PauseWatch();
    /* Does nothing when m_gadgetFlags is null. */
    virtual void Update(float dt);

    static const char *s_name;

    /* 0x28 */ BitSet32 *m_gadgetFlags; /* the gadget's m_flags */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(PauseWatch, 0x30);

} // namespace SavePoint

#endif
