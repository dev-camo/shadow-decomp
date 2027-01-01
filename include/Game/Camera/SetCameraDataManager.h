#ifndef GAME_CAMERA_SETCAMERADATAMANAGER_H
#define GAME_CAMERA_SETCAMERADATAMANAGER_H

#include "Game/Camera/SetCameraData.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

namespace PJSCamera {

/* Loads the set cameras of a stage and keeps them. The names of the class and of RequestFileLoad
 * stand in a text of the game (USA (GUPE8P) 0x804CF0C0). The namespace is inferred from the classes
 * around it, and so are the other names. */
class SetCameraDataManager {
  public:
    /* An enumeration: the PS2 release (SLUS-21261) keeps m_state in one byte (0x436C10), the size
     * of a small enumeration there. No function stores 1, and none reads the state. */
    enum State { STATE_EMPTY, STATE_LOADED = 2 };

    SetCameraDataManager(int stageNumber);
    ~SetCameraDataManager();

    /* Loads and parses the stage's file. A stage without a file has no set cameras. */
    void RequestFileLoad();
    bool ParseData(const void *data);
    void Clear();

    /* The first entry, the end and the number of entries of m_data. The stage camera manager is
     * their first caller: the linked copies (USA 0x801C9CF0, 0x801C9CCC and 0x801C9D14) follow its
     * trigger builder (0x801C9B00). */
    std::vector<SetCameraData *>::iterator GetDataBegin() {
        return m_data.begin();
    }
    std::vector<SetCameraData *>::iterator GetDataEnd() {
        return m_data.end();
    }
    size_t GetDataCount() {
        return m_data.size();
    }

    /* 0x00 */ int m_stageNumber;
    /* 0x04 */ State m_state;
    /* 0x08 */ char m_path[0x20];
    /* 0x28 */ std::vector<SetCameraData *> m_data;
};
CHECK_SIZEOF(SetCameraDataManager, 0x34);
CHECK_OFFSETOF_GC(SetCameraDataManager, m_path, 0x08);
CHECK_OFFSETOF(SetCameraDataManager, m_data, 0x28);

} // namespace PJSCamera

#endif
