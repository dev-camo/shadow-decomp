#ifndef GAME_STAGE_ACTION_STAGEACTIONMANAGER_H
#define GAME_STAGE_ACTION_STAGEACTIONMANAGER_H

#include "Game/System/Singleton.h"
#include "Game/Stage/StageAction.h"
#include "Game/Stage/StageEndMode.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The stage action manager (it has no RTTI; the names are inferred, except where noted). While a
 * stage runs, one StageAction is running: the stage starts, is played, is paused, the player has
 * died and so on. Whoever wants another action requests it with ChangeEntry, and Update puts it in
 * place of the running one. Its constructor and member functions are in StageAction.cpp; the
 * implicit destructor, which destroys m_action, is emitted in the accessor's file (USA (GUPE8P)
 * 0x800744DC). */
class StageActionManager : public Sonicteam::System::Singleton<StageActionManager> {
  public:
    /* Requests StageAction::Reset, which removes the action, and applies the request at once. Like
     * every request without force it is ignored while the requests are locked. */
    void Clear();
    /* Applies the request, if there is one, and updates the action. */
    void Update();
    /* When an action other than the running one is requested, replaces that one by the new action
     * (StageAction::Reset only removes it) and clears the request. A number outside the enumeration
     * would keep the current action, but would still become the running one. */
    void ApplyRequest();
    /* Requests the action id. Without force the request is ignored while the requests are locked,
     * and StageAction::Goal, Save and End are always ignored once they have started (m_hasStarted).
     * The name follows the text "Change Entry -> %s" that the North American Xbox release prints
     * here (0x16DB80). id must be a member of the enumeration: it indexes m_hasStarted without a
     * range check. */
    void ChangeEntry(StageAction::ActionId id, bool force);
    /* Forgets which actions have started, unlocks the requests and requests StageAction::Init. */
    void Reset();
    /* Matching workaround: GetEndMode, SetEndMode and SetLocked are inferred inline members (names
     * inferred). The PS2 release (SLUS-21261) calls Instance() where they are used (see
     * Singleton.h), for example in StageManager::Update (0x2FBD38), TPauseManager::ConfirmQuit
     * (0x2CED28) and EndAction::Update (0x4CEC48). Revisit when a release with a copy turns up. */
    StageBase::EndMode::Id GetEndMode() const {
        return m_endMode;
    }
    void SetEndMode(StageBase::EndMode::Id mode) {
        m_endMode = mode;
    }
    void SetLocked(bool locked) {
        m_isLocked = locked;
    }
    /* What the running action's IsStageReset returns, and true when there is no action. */
    bool IsStageReset() {
        if (m_action) {
            return m_action->IsStageReset();
        }
        return true;
    }

    /* The running action. */
    /* 0x00 */ boost::shared_ptr<StageAction::IAction> m_action;
    /* The running action's number. */
    /* 0x08 */ StageAction::ActionId m_actionId;
    /* The number of the requested action; StageAction::None when there is no request (name from the
     * text "Change Entry"). */
    /* 0x0C */ StageAction::ActionId m_entry;
    /* How the stage ends: set by whoever requests StageAction::End or the save before it, and
     * returned by StageManager::Update when the stage has ended. */
    /* 0x10 */ StageBase::EndMode::Id m_endMode;
    /* While it is set, ChangeEntry takes only forced requests: the actions with which a stage ends
     * or starts over set it. */
    /* 0x14 */ bool m_isLocked;
    /* Cleared for StageAction::Reset, Init, Restart and Continue; nothing reads it. */
    /* 0x15 */ u8 field_0x15[2];
    /* One flag per action, set when StageAction::Goal, Save or End starts: ChangeEntry ignores an
     * action whose flag is set, so each of them runs only once in a stage. */
    /* 0x17 */ bool m_hasStarted[StageAction::End + 1];

  private:
    /* Only CreateStatic<StageActionManager>::Create() constructs the manager, once, in its
     * zero-filled static storage: the constructor sets only m_action, m_actionId and m_isLocked and
     * leaves m_entry, m_endMode, field_0x15 and m_hasStarted to that zero fill. */
    StageActionManager();
    friend class Sonicteam::System::CreateStatic<StageActionManager>;

    /* Safeguards: the original copy behaviour is not established. */
    StageActionManager(const StageActionManager &);
    StageActionManager &operator=(const StageActionManager &);
};
CHECK_SIZEOF_GC(StageActionManager, 0x28);

#endif
