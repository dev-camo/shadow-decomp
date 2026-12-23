/* The stage action manager (UnkManager_80074470, placeholder name): its constructor and the
 * functions that request, create and run the StageAction actions (class names from RTTI). File name
 * inferred from the namespace of the action classes. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). The boost::shared_ptr constructors,
 * counters and deleters for the fifteen action classes come from the boost headers. */
#include "Game/UnkManager_80074470.h"
#include "Game/StageActionResult2PAction.h"
#include "Game/StageActionShowAction.h"
#include <cstring>

using namespace StageAction;

UnkManager_80074470::UnkManager_80074470() : field_0x8(StageAction::None), field_0x14(false) {}

void UnkManager_80074470::fn_80175F18() {
    memset(field_0x17, 0, sizeof(field_0x17));
    field_0x14 = false;

    /* Matching workaround: the request keeps its tests of field_0x17[StageAction::Init] and
     * field_0x14 although both bytes were just cleared and the request is always made. Evidence:
     * the original loads and tests both bytes after the clear (USA (GUPE8P) 0x80175F44 and
     * 0x80175F50). Revisit if a shared request form (the test-and-store sequence that fn_80174504
     * also uses) is recovered. */
    if (!field_0x17[StageAction::Init] && !field_0x14) {
        m_entry = StageAction::Init;
    }
}

void UnkManager_80074470::fn_80175EEC(int id, bool flag) {
    if (!field_0x17[id] && (!field_0x14 || flag)) {
        m_entry = id;
    }
}

/* StageAction::Goal, StageAction::Save and StageAction::End set their byte in field_0x17 before the
 * current action is released. Every case that creates an action releases the current one before it
 * allocates the next. When the action's operator new returns null, the constructor is skipped and
 * the shared_ptr is built from a null pointer. Its counter block is a separate allocation: when
 * that one fails, the shared_count constructor deletes the action and calls boost::throw_exception
 * with a std::bad_alloc, which is an empty function in this game (USA (GUPE8P) 0x801EC2B4), so it
 * returns with a null count and m_action is still assigned the pointer of the deleted action (null
 * if the action allocation failed too). */
void UnkManager_80074470::fn_80174590() {
    if (m_entry != StageAction::None && m_entry != field_0x8) {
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
            field_0x17[m_entry] = true;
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
            field_0x17[m_entry] = true;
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
            field_0x17[m_entry] = true;
            m_action.reset();
            m_action = boost::shared_ptr<IAction>(new EndAction);
            break;
        }

        field_0x8 = m_entry;
        if (!field_0x17[StageAction::None]) {
            m_entry = StageAction::None;
        }
    }
}

void UnkManager_80074470::fn_80174544() {
    fn_80174590();

    if (m_action) {
        m_action->fn_8017458C();
    }
}

void UnkManager_80074470::fn_80174504() {
    if (!field_0x17[StageAction::Reset] && !field_0x14) {
        m_entry = StageAction::Reset;
    }

    fn_80174590();
}
