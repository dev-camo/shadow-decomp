#ifndef GAME_UNKOBJECT_802BF214_H
#define GAME_UNKOBJECT_802BF214_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkMessageData_80049E1C;
namespace Chao {
namespace CSD {
class CNode;
template <class T> class RCPtr;
} // namespace CSD
} // namespace Chao

/* The constructor (0x802BF214) constructs the pointer; the word at 0x8 is not touched by it. */
class UnkObject_802BF214 {
  public:
    UnkObject_802BF214();
    /* Both return 1. AdvReal::MemoryCheck::Phase calls them one after the other when the
     * language at 0x58 of lbl_8057D6A0 changes. */
    int fn_802BEF78();
    int fn_802BEFB4();
    /* Sets the colour of the message object at 0x58 of field_0x0's object from entry colour of
     * lbl_805579E0 with alpha (in 0 to 1); returns 0 when there is no such object, otherwise 1
     * (behaviour inferred; colour is unchecked). */
    int fn_802BEC5C(float alpha, int colour);
    /* Draws text id at (x, y) through field_0x0's object (fn_80049BC0, with arg2 passed through
     * and 2 or 1 stored at its 0x70 by arg5); returns 0 when there is no object, otherwise 1
     * (behaviour inferred). */
    int fn_802BEEC8(int id, int arg2, float x, float y, bool arg5);
    /* Draws text id like fn_802BEEC8 at the translation of node (a scaled position); returns 0
     * when node is null or lbl_805EE11C, or when there is no object, otherwise 1 (behaviour
     * inferred from the body; arg2 is passed through to fn_80049BC0). */
    int fn_802BED7C(int id, int arg2, Chao::CSD::RCPtr<Chao::CSD::CNode> node, bool arg5);
    /* Returns fn_802BEF78() (AdvReal::AdvFolder's destructor calls it; behaviour from its body). */
    int fn_802BF184();
    /* Stores a float constant at 0x8 among other work (AdvReal::AdvFolder's constructor calls it;
     * no return value). */
    void fn_802BF1BC();

    /* 0x0 */ boost::shared_ptr<UnkMessageData_80049E1C> field_0x0;
    /* 0x8 */ u8 field_0x8[0xC - 0x8];
};
CHECK_SIZEOF(UnkObject_802BF214, 0xC);

#endif
