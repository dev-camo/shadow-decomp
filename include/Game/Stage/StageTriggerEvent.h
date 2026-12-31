#ifndef GAME_STAGE_STAGETRIGGEREVENT_H
#define GAME_STAGE_STAGETRIGGEREVENT_H

#include "Game/Event/EventMovieKind.h"
#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* StageTriggerEvent starts the events that belong to a stage, the one in front of it and the one
 * behind its goal. The class has no RTTI; its name is inferred from that of its task,
 * StageTriggerEventTask, and the names of its functions from what they do. Only its first byte is
 * known. The static object has a slot of four bytes in StageManager.cpp's .sbss (USA (GUPE8P)
 * 0x805EF328). The next object there, the zero byte that shared_ptr<TMessageDisp> copies for its
 * deleter (0x805EF32C), has an alignment of 4, so the slot does not show how many of the four bytes
 * belong to the class. StartEvent and HasPreStageEvent are confirmed as member functions in the
 * North American Xbox release (0x173E40 takes this in ecx; 0x173E10 receives this in ecx at
 * 0x170935). */
class StageTriggerEvent : public Sonicteam::System::Singleton<StageTriggerEvent> {
  public:
    /* Returns whether EventMovieManager::GetNext finds a queued EVENT_MOVIE_PRE_STAGE entry without
     * popping it (USA 0x8025DD20; defined in StageTriggerEventTask.cpp). */
    bool HasPreStageEvent();
    /* Takes the event that EventMovieManager::GetNext finds for filter out of EventMovieManager and
     * returns false when it finds none. Otherwise it requests StageAction::Event, starts the event
     * with EventControl::StartEvent if its scene file ("event/event%04d_sceneA.one") exists,
     * creates a StageTriggerEventTask with m_isEventOnly unless filter is EVENT_MOVIE_POST_STAGE,
     * and returns true, also when the file is missing (USA 0x8025DBC0; behaviour from its body; PS2
     * SLUS-21261 masks filter to one byte at 0x526090 in 0x525FD0). */
    bool StartEvent(EventMovieKind filter);

    /* The m_isEventOnly of the running stage (name inferred): the constructor of StageManager
     * stores it here too. */
    /* 0x0 */ bool m_isEventOnly;
};
/* Checks the known part only. */
CHECK_SIZEOF(StageTriggerEvent, 0x1);

#endif
