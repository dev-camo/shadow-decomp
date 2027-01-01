#ifndef GAME_GADGET_GADGETCHARINFO_H
#define GAME_GADGET_GADGETCHARINFO_H

/* Nothing in this header uses GadgetTypeInfo.h. The include is inferred: ScatteringRing.cpp has no
 * gadget, but its .data has the RTTI records of GadgetTypeInfo.h, after those of CharaColliBase.h,
 * and ScatteringRing.h includes CharaColliBase.h and then this header. */
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/ItemKind.h"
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
CHECK_SIZEOF_GC(GadgetCharInfo, 0x6C);
CHECK_SIZEOF_PS2(GadgetCharInfo, 0x90);

/* These create the character info of a gadget (names inferred). All callers of the last two pass
 * CATEGORY_GADGET, which the constructor sets as well; name must not be null. Those two do not
 * notice an allocation that fails: they then write the category and the name through a null
 * pointer. */
boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id);
boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id,
                                                       CharInfo::Category category);
boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id, CharInfo::Category category,
                                                       const char *name);

/* Sends target a Player::GetItemCommand (name inferred). Always returns true; when the allocation
 * fails, target gets a null pointer. The North American Xbox release's function (0x179FE0) returns
 * a byte, so the result is a bool. Defined in GadgetList.cpp. */
bool SendGetItemCommand(boost::shared_ptr<CharInfo> target, ItemKind item, int count,
                        bool showIcon);

#endif
