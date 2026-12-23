#ifndef GAME_UNKSOUNDMANAGERUSER_H
#define GAME_UNKSOUNDMANAGERUSER_H

#include "Game/UnkSoundManager_80053164.h"
#include "layout_check.h"

/* Matching workaround: this class stands for an original header that is not identified. The .bss of
 * the files that include it (five bosses, DebugMissionClearCollision and, through
 * UnkEnemyBaseAIRecords.h, EggPawnAI, GunRobotAI and BkWingLarge) also holds the sound manager's
 * static object and the record of its destructor, and the record lies before the files' own
 * objects. The object that the linker keeps for the accessor (USA (GUPE8P) 0x80570B74) is in
 * Game/fn_80018F1C.cpp, which includes this header as well, but the linker removed the record
 * there. A file gets both when a member function defined in a class calls the manager's accessor,
 * even if that function is never used (Singleton.h says why the linker keeps these copies). Of
 * these files only BkWingLarge has a function that calls the accessor, so the call is in one of
 * their headers. The class and its method are inferred. Revisit when the header is found. */
class UnkSoundManagerUser {
  public:
    static UnkSoundManager_80053164 *GetSoundManager() {
        return UnkSoundManagerSingleton_80053164::Instance();
    }
};
CHECK_SIZEOF(UnkSoundManagerUser, 0x1);

#endif
