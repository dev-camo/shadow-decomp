#ifndef GAME_SETCAMERADATAMANAGER_H
#define GAME_SETCAMERADATAMANAGER_H

#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

struct UnkSetCameraData_801C7D58;

/* SetCameraDataManager (class and RequestFileLoad method name from the warning string at USA
 * 0x804CF0C0): loads a stage's stgXXXX/stgXXXX_cam.dat camera set-data file and owns the parsed
 * list of UnkSetCameraData_801C7D58 entries. Other method and member names are inferred. */
class SetCameraDataManager {
  public:
    SetCameraDataManager(int stageNumber);
    ~SetCameraDataManager();

    void RequestFileLoad();
    bool ParseData(const void *data);
    void Clear();

    /* The first entry, the end and the number of entries of m_data (names inferred). The stage
     * camera manager is their first caller: the linked copies (USA 0x801C9CF0, 0x801C9CCC and
     * 0x801C9D14) follow its trigger builder (0x801C9B00). */
    std::vector<UnkSetCameraData_801C7D58 *>::iterator GetDataBegin() {
        return m_data.begin();
    }
    std::vector<UnkSetCameraData_801C7D58 *>::iterator GetDataEnd() {
        return m_data.end();
    }
    size_t GetDataCount() {
        return m_data.size();
    }

    /* 0x00 */ int m_stageNumber;
    /* 0x04 */ int m_state;
    /* 0x08 */ char m_path[0x20];
    /* 0x28 */ std::vector<UnkSetCameraData_801C7D58 *> m_data;
};
CHECK_SIZEOF(SetCameraDataManager, 0x34);
CHECK_OFFSETOF(SetCameraDataManager, m_path, 0x08);
CHECK_OFFSETOF(SetCameraDataManager, m_data, 0x28);

#endif
