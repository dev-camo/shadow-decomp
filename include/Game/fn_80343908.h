#ifndef GAME_FN_80343908_H
#define GAME_FN_80343908_H

#include <dolphin/types.h>
#include "Game/AdvRealStaffRoll.h"
#include "Game/UnkFileManager_800371D8.h"
#include "rw/rwcore.h"
#include "layout_check.h"

class UnkStaffRollFont_80342E00;

/* The text of the staff roll (placeholder name; member names inferred): loads
 * "stafroll/StafRoll.txd" and draws the lines of the current page with its font. */
class UnkStaffRollText_80343DA4 {
  public:
    UnkStaffRollText_80343DA4(const UnkStaffRollState_80342244 *roll);
    ~UnkStaffRollText_80343DA4();

    /* Creates the font once the texture dictionary has loaded; returns whether it has. */
    int fn_80343CA0(const UnkStaffRollState_80342244 *roll);
    void fn_80343C9C(const UnkStaffRollState_80342244 *roll);
    /* Draws the current page. */
    void fn_803439D0(const UnkStaffRollState_80342244 *roll);
    /* The load callback of m_request. */
    static void fn_80343908(UnkFileRequest_80045044 *request);

    /* 0x00 */ UnkStaffRollFont_80342E00 *m_font;
    /* 0x04 */ RwTexDictionary *m_dict;
    /* 0x08 */ s32 m_loaded;
    /* 0x0C */ UnkFileRequest_80045044 m_request;
};
CHECK_SIZEOF(UnkStaffRollText_80343DA4, 0x24);

#endif
