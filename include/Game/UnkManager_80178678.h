#ifndef GAME_UNKMANAGER_80178678_H
#define GAME_UNKMANAGER_80178678_H

#include "Game/EventMovieKind.h"
#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The object through which stage events are started (placeholder name after its accessor, USA
 * (GUPE8P) 0x80178678; the class has no RTTI). Only its first byte is known. The static object has
 * a slot of four bytes in Game/StageManager.cpp's .sbss (0x805EF328). The next object there, the
 * zero byte that shared_ptr<TMessageDisp> copies for its deleter (0x805EF32C), has an alignment of
 * 4, so the slot does not show how many of the four bytes belong to the class. */
class UnkManager_80178678 : public Sonicteam::System::Singleton<UnkManager_80178678> {
  public:
    /* The StageManager constructor stores its bool argument here, as it does in field_0x29, and
     * fn_8025DBC0 passes it to the StageTriggerEventTask it creates (meaning unknown). */
    /* 0x0 */ bool field_0x0;
};
/* Checks the known part only. */
CHECK_SIZEOF(UnkManager_80178678, 0x1);

extern "C" {
/* Takes the event that EventMovieManager::GetNext finds for filter out of EventMovieManager and
 * returns false when it finds none. Otherwise it requests StageAction::Event, starts the event
 * with fn_8017430C if its scene file ("event/event%04d_sceneA.one") exists, creates a
 * StageTriggerEventTask with field_0x0 of the manager unless filter is EVENT_MOVIE_POST_STAGE,
 * and returns true, also when the file is missing. The manager must not be null unless filter is
 * EVENT_MOVIE_POST_STAGE (USA 0x8025DBC0; behaviour from its body; PS2 SLUS-21261 masks filter to
 * one byte at 0x526090 in 0x525FD0). */
bool fn_8025DBC0(UnkManager_80178678 *manager, EventMovieKind filter);
}

#endif
