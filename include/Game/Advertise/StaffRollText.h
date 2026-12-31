#ifndef GAME_ADVERTISE_STAFFROLLTEXT_H
#define GAME_ADVERTISE_STAFFROLLTEXT_H

#include <dolphin/types.h>
#include "Game/Advertise/AdvRealStaffRoll.h"
#include "Game/System/FileManager.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace AdvReal {
namespace StaffRoll {

class StaffRollFont;

/* The text of the staff roll (class, file and member names inferred): loads
 * "stafroll/StafRoll.txd" and draws the lines of the current page with its font. */
class StaffRollText {
  public:
    StaffRollText(const StaffRollState *roll);
    ~StaffRollText();

    /* Creates the font once the texture dictionary has loaded; returns whether it has. */
    int PrepareFont(const StaffRollState *roll);
    void Update(const StaffRollState *roll);
    /* Draws the current page. */
    void Draw(const StaffRollState *roll);
    /* The load callback of m_request. */
    static void OnLoadComplete(FileRequest *request);

    /* 0x00 */ StaffRollFont *m_font;
    /* 0x04 */ RwTexDictionary *m_dict;
    /* 0x08 */ s32 m_loaded;
    /* 0x0C */ FileRequest m_request;
};
CHECK_SIZEOF(StaffRollText, 0x24);

} // namespace StaffRoll
} // namespace AdvReal

#endif
