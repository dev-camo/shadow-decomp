#ifndef GAME_EVENT_EVENTCONTROL_H
#define GAME_EVENT_EVENTCONTROL_H

#include "Game/System/Singleton.h"
#include "layout_check.h"

class Task;
class TPjsEventActionManager;

/* Starts the events of the game and knows the one that runs (name inferred; the class has no RTTI).
 * The object is 0xC bytes: in the North American Xbox release its instance pointer (0x541F2C)
 * stands directly behind the static object (0x541F20). */
class EventControl : public Sonicteam::System::Singleton<EventControl> {
  public:
    /* The manager of the running event, or null (name and const inferred). The only copy is in
     * StageActionShowAction.cpp (USA (GUPE8P) 0x80348F40, Japan (GUPJ8P) 0x8034951C, PAL (GUPP8P)
     * 0x80349D48); the other callers expand the function with its null test. */
    TPjsEventActionManager *GetManager() const {
        return m_manager != 0 ? m_manager : 0;
    }
    /* Whether an event runs. Matching workaround: an inferred inline member (name inferred). The
     * PS2 release (SLUS-21261) calls Instance() where it is the whole condition of an if (see
     * Singleton.h), for example in StageAction::ShowAction::Update (0x65A5C0) and in EventAction's
     * constructor (0x4CF058). Revisit when a release with a copy turns up. */
    bool HasManager() const {
        return m_manager != 0;
    }

    /* Formats a message into a local buffer and drops it (USA 0x80174250; name inferred). The North
     * American Xbox release passes the buffer to its debug output, an empty function there
     * (0x226AA0, 0xE53B0). */
    void LogMessage(const char *format, ...);
    /* Asks the running event, if there is one, to end early (TPjsEventActionManager::RequestSkip;
     * USA 0x801742E0; name inferred). */
    void RequestSkip();
    /* Starts event eventId: creates its manager under m_folder, if there is one. When the save data
     * records whether the event has been seen (EventMovieManager::GetMovieBit), stores in
     * m_isFirstTime whether it had not, and records it as seen (USA 0x8017430C; name inferred). */
    void StartEvent(int eventId);
    /* Does nothing. StageManager::stageFinalize calls it, as stageInitialize calls Initialize (USA
     * 0x801743B8; name inferred). */
    void Finalize();
    /* Creates the folder task on the Scene root, clears m_manager and sets m_isFirstTime (USA
     * 0x801743BC; name inferred). */
    void Initialize();

    /* Set by StartEvent, cleared by the manager's destructor. */
    /* 0x00 */ TPjsEventActionManager *m_manager;
    /* The TPjsEventFolder under which the managers run. */
    /* 0x04 */ Task *m_folder;
    /* The player sees the event for the first time and cannot end it with START
     * (TPjsEventActionManager::Update). An event that the save data does not record leaves the
     * value of the one before it. */
    /* 0x08 */ bool m_isFirstTime;
};
CHECK_SIZEOF(EventControl, 0xC);

/* Whether event eventId is one of those that StageAction::Goal, Show and Result2P start: the scenes
 * at the goal of a stage, before a battle of two players and after it. Their numbers are below
 * 1000, and those of the story's events above (name inferred). */
bool IsStageEvent(int eventId);

#endif
