#ifndef GAME_BOSS_EGGLASTMECH_EGGLASTMECHSLOTDISP2D_H
#define GAME_BOSS_EGGLASTMECH_EGGLASTMECHSLOTDISP2D_H

#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace EggLastMech {

/* Which of the three slot switches / 2D icon reels (enum and enumerator names inferred;
 * single-byte enumeration in the PS2 release (SLUS-21261): SlotManager::SelectSlot 0x610FC0,
 * GetFirstSpinningSlot 0x610E98, Update 0x610DDC, SlotManager ctor 0x6113D8,
 * EggLastMechSlotDisp2D::Impl::SetReelPosition 0x637FE4, SlotSwitch ctor 0x639BB8/0x639BBC, and
 * SlotSwitch::OnDamage 0x6390A0). */
enum SlotId { SLOT_0 = 0, SLOT_1 = 1, SLOT_2 = 2 };
enum SlotSide { SLOT_SIDE_PLAYER = 0, SLOT_SIDE_BOSS = 1 };
enum SlotMark {
    SLOT_MARK_NONE = -1,
    SLOT_MARK_PAWN = 0,
    SLOT_MARK_SHADOW = 1,
    SLOT_MARK_MISSILE = 2,
    SLOT_MARK_RING = 3,
    SLOT_MARK_BOMB = 4
};

/* EggLastMech::EggLastMechSlotDisp2D (class name from the RTTI name of its shared pointer's
 * counter, USA (GUPE8P) 0x8050EF18; EggLastMechSlotDisp2D.cpp): the slot machine's 2D
 * display, which SlotManager holds in a shared pointer. Its members forward to the implementation
 * (class name from the RTTI name of its draw callback's bind type, USA 0x8050EA84), defined in the
 * display's file, without testing m_impl: the constructor's allocation must have succeeded. Method
 * names are inferred from EggLastMechSlotDisp2D.cpp. */
class EggLastMechSlotDisp2D {
  public:
    class Impl;

    EggLastMechSlotDisp2D();
    ~EggLastMechSlotDisp2D();

    /* Returns a new EggLastMechSlotDisp2D in a shared pointer (when allocation fails it skips the
     * constructor and returns a shared pointer holding null, USA (GUPE8P) 0x8032D764). */
    static boost::shared_ptr<EggLastMechSlotDisp2D> Create();
    /* Loads and unloads the shared CsdFiles/EggBoss project (called by the gadget's Initialize and
     * Finalize hooks, and UnloadProject also by AIState::End). */
    static void LoadProject();
    static void UnloadProject();

    void Hide();
    void Open();
    void SetReelPosition(SlotId slot, float value);
    void ShowResult(SlotMark mark, SlotSide side);

    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(EggLastMechSlotDisp2D, 0x4);

} // namespace EggLastMech

#endif
