#ifndef GAME_EVENTCONTROL_H
#define GAME_EVENTCONTROL_H

#include "Game/Singleton.h"
#include "layout_check.h"

class Task;
class TPjsEventActionManager;

/* The object that holds the running event (placeholder name after its accessor, USA (GUPE8P)
 * 0x801723E0; the class has no RTTI). It is 0xC to 0x10 bytes: the static object at 0x80580208 is
 * followed by another file's .bss at 0x80580218. */
class UnkObject_801723E0 : public Sonicteam::System::Singleton<UnkObject_801723E0> {
  public:
    /* The manager of the running event, or null (name and const inferred). The only copy is in
     * StageActionShowAction.cpp (USA (GUPE8P) 0x80348F40, Japan (GUPJ8P) 0x8034951C, PAL (GUPP8P)
     * 0x80349D48); the other callers expand the function with its null test. */
    TPjsEventActionManager *GetManager() const {
        return field_0x0 != 0 ? field_0x0 : 0;
    }

    /* Formats a message into a local buffer and drops it (USA 0x80174250; name inferred). The North
     * American Xbox release passes the buffer to its debug output, an empty function there
     * (0x226AA0, 0xE53B0). */
    void LogMessage(const char *format, ...);
    /* Calls RequestSkip for the manager, if there is one (USA 0x801742E0; name inferred). */
    void RequestSkip();
    /* Creates the manager for event eventId under the folder task, if there is one, and if eventId
     * maps to a movie bit records it as watched (USA 0x8017430C; name inferred). */
    void StartEvent(int eventId);
    /* Does nothing; StageManager::stageFinalize calls it (USA 0x801743B8). */
    void fn_801743B8();
    /* Creates the folder task on the Scene root, clears field_0x0 and sets field_0x8 to true;
     * StageManager::stageInitialize calls it (USA 0x801743BC; name inferred; see
     * Game/TPjsEventFolder.h). */
    void Initialize();

    /* StartEvent stores the manager it creates here. */
    /* 0x00 */ TPjsEventActionManager *field_0x0;
    /* The parent task StartEvent creates the manager under; no manager is created while null. */
    /* 0x04 */ Task *field_0x4;
    /* StartEvent sets it when the event's movie had not been watched before (meaning inferred). */
    /* 0x08 */ bool field_0x8;
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkObject_801723E0, 0xC);

/* Whether eventId is below 1000 (meaning unknown; defined in Game/fn_80174234.cpp). */
extern "C" bool fn_80174234(int eventId);

#endif
