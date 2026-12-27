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
    /* Sets m_rotateOrder to 2 and the category to CATEGORY_GADGET (0x8015D1C8). */
    GadgetCharInfo(Id id);
    virtual ~GadgetCharInfo();
    /* The override at 0x8015D0E0: passes the command on (SendCommand) when there is a command unit,
     * otherwise deletes it (behaviour inferred from its body). */
    virtual void ReceiveCommand(CharCommand *command);

    /* Creates m_commandUnit when there is none; ReceiveCommand needs it to pass a command on. The
     * North American Xbox release names the function in its check (0x177890). */
    void PrepareReceiveCommand();

    /* Stores the matrix of the gadget's position and rotation, in its rotate order. Does nothing
     * when matrix is null. The name is inferred; the North American Xbox release passes the object
     * in ecx (0x177630), so it is a member. */
    void GetMatrix(Matrix34 *matrix) const;

    /* Created by PrepareReceiveCommand or, in Spring, by the gadget's constructor. */
    /* 0x64 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
};
CHECK_SIZEOF(GadgetCharInfo, 0x6C);

/* These create the character info of a gadget (names inferred). All callers of the last two pass
 * CATEGORY_GADGET, which the constructor sets as well; name must not be null. Those two do not
 * notice an allocation that fails: they then write the category and the name through a null
 * pointer. */
boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id);
boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id,
                                                       CharInfo::Category category);
boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id, CharInfo::Category category,
                                                       const char *name);

/* Passes target a new Player::GetItemCommand (class name from RTTI) built from arg0, arg1, arg2 and
 * 4, or a null command when the allocation fails (the call is made either way), and returns 1
 * (behaviour inferred; the meaning of the arguments is unknown). The EnergyCore gadget passes an
 * item id, a full gauge (g_gaugeMax as an integer) and 0. The command (id 0x11B, constructor at
 * 0x8015F760) goes to the character info's ReceiveCommand and keeps arg0 and arg1 as words and arg2
 * as a byte; the shooting game table passes 0, an amount that depends on the entry's count and can
 * be negative (meaning unknown), and 0. */
extern "C" int fn_8015F6EC(boost::shared_ptr<CharInfo> target, int arg0, int arg1, int arg2);

#endif
