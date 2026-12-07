#ifndef GAME_STAGEROUTEDISPLAY_H
#define GAME_STAGEROUTEDISPLAY_H

#include "Game/StageManager.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CProject;
} // namespace CSD
} // namespace Chao

class UnkLayer_8004DFB0;
struct RednerDrawArgs;

/* StageRouteDisplay (class name from RTTI, base StageBase::Base, vtable at USA 0x8055F560):
 * 0x1C-byte story route display session (constructor USA 0x80352448). */
class StageRouteDisplay : public StageBase::Base {
  public:
    /* Constructs a story route display for stageId. When stageId >= 700 (0x2BC) or
     * (stageId % 100) / 10 != 0, leaves m_project null so UnkSlot1() immediately returns 2.
     * Otherwise acquires render layer 21 (requires fn_80046178() and
     * fn_8004E24C(fn_80046178()->m_levels[21]) non-null), loads "CsdFiles/RouteDisplay" into a
     * new Chao::CSD::CProject (requires live CSD allocator and scenes "IconsBG", "Pics", "Arrows"
     * with their stage/line/cursor nodes), hides all 22 stage picture nodes, cursor, and 45 arrow
     * nodes, then unhides visited stages and arrows along fn_800BB74C()->field_0x0.field_0x30
     * (requires fn_800BB74C() non-null, field_0x0 <= 0x17, and each record index in 0..0x3A),
     * positions the cursor on the latest visited stage, calls fn_802BEB90(), and starts fade-in
     * via fn_80173834(0.0f, 1). */
    explicit StageRouteDisplay(s32 stageId);
    /* Deletes m_project if non-null and releases m_layer. The bound draw callback holds a raw
     * StageRouteDisplay * and must not outlive ~StageRouteDisplay(). */
    virtual ~StageRouteDisplay();
    /* Advances the route display (returns 1 while active, 2 when done):
     * - Returns 2 immediately if m_project is null.
     * - Updates m_project and accumulates lbl_8057D6A0.field_0x18 into m_elapsedTime.
     * - state 0: waits for fn_80044E10() == 0, then starts "IconsBG", "Pics", and "Arrows" at
     *   speed 1.0f, resets m_elapsedTime = 0.0f, and enters state 1.
     * - state 1: shows "cursor" in "Pics" once m_elapsedTime > 2.0f; once "Pics", "IconsBG", and
     *   "Arrows" are all paused (m_paused != 0), starts fade-out via fn_80173878(1.0f, 0, 1) and
     *   enters state 2.
     * - state 2: once fn_80044E10() == 1, deletes m_project, clears m_project = 0, and returns
     *   2. */
    virtual int UnkSlot1();

  private:
    void Draw(RednerDrawArgs &args);

    /* 0x08 */ boost::shared_ptr<UnkLayer_8004DFB0> m_layer; /* name inferred */
    /* 0x10 */ Chao::CSD::CProject *m_project;               /* name inferred */
    /* 0x14 */ float m_elapsedTime;                          /* name inferred */
    /* 0x18 */ s32 m_state;                                  /* name inferred */
};
CHECK_SIZEOF(StageRouteDisplay, 0x1C);

#endif
