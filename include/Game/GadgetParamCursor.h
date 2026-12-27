#ifndef GAME_GADGETPARAMCURSOR_H
#define GAME_GADGETPARAMCURSOR_H

#include "Game/GadgetTypeInfo.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* What the label callback of a parameter table's entry receives (name inferred): the table, the
 * index of the entry and the parameter's value. GetParamName returns the name of the entry; a
 * callback that names values, such as CircusBall's for "type", returns a label for m_value
 * (behaviour inferred). */
class GadgetParamCursor {
  public:
    /* 0x0 */ const GadgetParamInfo *m_params;
    /* 0x4 */ s32 m_index;
    /* 0x8 */ s32 m_value;
    /* The label callbacks of the E_P_COLI and BK_TANK_COLI gadgets read this float when m_index
     * is 4, their fifth entry (USA (GUPE8P) 0x8025E860 and 0x80321320), and return a "no timer"
     * label unless it is above 0: the value of a PARAM_SINGLE entry, which both of them are (name
     * and meaning inferred from those two reads). */
    /* 0xC */ float m_floatValue;
};
/* The size covers the members that the reconstructed callbacks read. Nothing reconstructed creates
 * a cursor, so the full extent is unknown. */
CHECK_SIZEOF(GadgetParamCursor, 0x10);

#endif
