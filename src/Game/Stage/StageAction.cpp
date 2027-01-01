/* StageActionManager: its constructor and the functions that request, create and run the
 * StageAction actions (class names from RTTI). File name inferred from the namespace of the action
 * classes. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). The boost::shared_ptr constructors, counters and deleters for the fifteen action classes
 * come from the boost headers. */
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/Action/StageActionResult2PAction.h"
#include "Game/Stage/Action/StageActionShowAction.h"
#include <cstring>

using namespace StageAction;

StageActionManager::StageActionManager() : m_actionId(StageAction::None), m_isLocked(false) {}

void StageActionManager::Reset() {
    memset(m_hasStarted, 0, sizeof(m_hasStarted));
    m_isLocked = false;

    ChangeEntry(StageAction::Init, false);
}

void StageActionManager::ChangeEntry(StageAction::ActionId id, bool force) {
    if (!m_hasStarted[id] && (!m_isLocked || force)) {
        m_entry = id;
    }
}

/* StageAction::Goal, StageAction::Save and StageAction::End set their flag in m_hasStarted before
 * the current action is released. Every case that creates an action releases the current one before
 * it allocates the next. When the action's operator new returns null, the constructor is skipped
 * and the shared_ptr is built from a null pointer. Its counter block is a separate allocation: when
 * that one fails, the shared_count constructor deletes the action and calls boost::throw_exception
 * with a std::bad_alloc, which is an empty function in this game (USA (GUPE8P) 0x801EC2B4), so it
 * returns with a null count and m_action is still assigned the pointer of the deleted action (null
 * if the action allocation failed too). */
void StageActionManager::ApplyRequest() {
    if (m_entry != StageAction::None && m_entry != m_actionId) {
        switch (m_entry) {
        case StageAction::Reset:
            memset(field_0x15, 0, sizeof(field_0x15));
            m_action.reset();
            break;
        case StageAction::Init:
            memset(field_0x15, 0, sizeof(field_0x15));
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new InitAction);
            break;
        case StageAction::Play:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new PlayAction);
            break;
        case StageAction::Event:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new EventAction);
            break;
        case StageAction::Goal:
            m_hasStarted[m_entry] = true;
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new GoalAction);
            break;
        case StageAction::Pause:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new PauseAction);
            break;
        case StageAction::Restart:
            memset(field_0x15, 0, sizeof(field_0x15));
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new RestartAction);
            break;
        case StageAction::Continue:
            memset(field_0x15, 0, sizeof(field_0x15));
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new ContinueAction);
            break;
        case StageAction::Dead:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new DeadAction);
            break;
        case StageAction::Save:
            m_hasStarted[m_entry] = true;
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new SaveAction);
            break;
        case StageAction::TryAgain:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new TryAgainAction);
            break;
        case StageAction::Show:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new ShowAction);
            break;
        case StageAction::Flashback:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new FlashbackAction);
            break;
        case StageAction::Result2P:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new Result2PAction);
            break;
        case StageAction::Timeup:
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new TimeupAction);
            break;
        case StageAction::End:
            m_hasStarted[m_entry] = true;
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new EndAction);
            break;
        }

        m_actionId = m_entry;
        ChangeEntry(StageAction::None, true);
    }
}

void StageActionManager::Update() {
    ApplyRequest();

    if (m_action) {
        m_action->Update();
    }
}

void StageActionManager::Clear() {
    ChangeEntry(StageAction::Reset, false);

    ApplyRequest();
}
