#ifndef GAME_GADGETCHARINFO_H
#define GAME_GADGETCHARINFO_H

#include "Game/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommandUnit;

/* GadgetCharInfo (class name from RTTI, with CharInfo as its only base): the 0x6C-byte character
 * info of a gadget. */
class GadgetCharInfo : public CharInfo {
  public:
    /* Passes arg0 to the CharInfo constructor, default-constructs m_commandUnit, then stores 2 at
     * 0x30 and 4 at 0x5C (0x8015D1C8). */
    GadgetCharInfo(int arg0);
    virtual ~GadgetCharInfo();
    /* The override at 0x8015D0E0: passes the command on (SendCommand) when there is a command unit,
     * otherwise deletes it (behaviour inferred from its body). */
    virtual void ReceiveCommand(CharCommand *command);

    /* Creates m_commandUnit when there is none; ReceiveCommand needs it to pass a command on. The
     * North American Xbox release names the function in its check (0x177890). */
    void PrepareReceiveCommand();

    /* Created by PrepareReceiveCommand or, in Spring, by the gadget's constructor. */
    /* 0x64 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
};
CHECK_SIZEOF(GadgetCharInfo, 0x6C);

/* Builds the character info of a gadget named name (behaviour inferred; arguments unknown).
 * Requires successful allocation (unconditionally writes 0x5C) and a non-null name (passed to
 * CharInfo::fn_801DC984). */
extern "C" boost::shared_ptr<GadgetCharInfo> fn_8015CB88(int arg0, int arg1, const char *name);

/* Builds a character info without a name (behaviour inferred; arguments unknown): arg0 is passed to
 * the GadgetCharInfo constructor and arg1 is stored at 0x5C of the new object, as fn_8015CB88 does
 * with its arg1. Requires successful allocation (unconditionally writes 0x5C). */
extern "C" boost::shared_ptr<GadgetCharInfo> fn_8015CD90(int arg0, int arg1);

/* Builds a character info without a name (behaviour inferred; argument unknown): the body is
 * fn_8015CD90's without its store at 0x5C, so arg0 is passed to the GadgetCharInfo constructor and
 * the shared pointer is returned without a post-allocation dereference. */
extern "C" boost::shared_ptr<GadgetCharInfo> fn_8015CE20(int arg0);

/* Passes target a new Player::GetItemCommand (class name from RTTI) built from arg0, arg1, arg2 and
 * 4, or a null command when the allocation fails (the call is made either way), and returns 1
 * (behaviour inferred; the meaning of the arguments is unknown). The EnergyCore gadget passes an
 * item id, a full gauge (g_gaugeMax as an integer) and 0. The command (id 0x11B, constructor at
 * 0x8015F760) goes to the character info's ReceiveCommand and keeps arg0 and arg1 as words and arg2
 * as a byte; the shooting game table passes 0, an amount that depends on the entry's count and can
 * be negative (meaning unknown), and 0. */
extern "C" int fn_8015F6EC(boost::shared_ptr<CharInfo> target, int arg0, int arg1, int arg2);

#endif
