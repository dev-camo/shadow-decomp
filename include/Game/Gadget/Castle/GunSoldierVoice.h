#ifndef GAME_GADGET_CASTLE_GUNSOLDIERVOICE_H
#define GAME_GADGET_CASTLE_GUNSOLDIERVOICE_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace GunSoldier {

/* Each soldier can request a voice once per slot. The matching entries in the nine stages'
 * message tables have voices and no text. Names are inferred from the calls and tables. */
class Voice {
  public:
    /* UpdateDisplay selects the first two by wait type and the last three when the target
     * enters the soldier's boundary. PS2 SLUS-21261 masks the slot to a byte at 0x601284. The
     * GameCube and North American Xbox releases pass it in a full word. */
    enum Slot {
        SLOT_RADIO_CONTACT,
        SLOT_ATTACK,
        SLOT_TARGET_ENTERED,
        SLOT_HINSHI,
        SLOT_RECOVERED,
        SLOT_COUNT
    };

    Voice();
    ~Voice();

    /* The first attempt uses up the slot even if the stage has no table or MessageManager
     * rejects the request. */
    void RequestOnce(Slot slot);

    /* 0x0 */ u32 m_requested; /* One bit per slot. */
};
CHECK_SIZEOF(Voice, 0x4);

} // namespace GunSoldier

#endif
