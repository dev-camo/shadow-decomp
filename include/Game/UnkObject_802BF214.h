#ifndef GAME_UNKOBJECT_802BF214_H
#define GAME_UNKOBJECT_802BF214_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class TMessageDisp;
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
    /* Both return 1. AdvReal::MemoryCheck::Phase calls them one after the other when
     * g_gameState.languageSettings.language changes. fn_802BEF78 calls fn_801FAFFC on
     * UnkManager_80109D64 and releases field_0x0; fn_802BEFB4 replaces field_0x0 with new
     * "Advertise" message data and passes a weak pointer to it to fn_802E597C (behaviour from their
     * bodies). */
    int fn_802BEF78();
    int fn_802BEFB4();
    /* Sets the brush at 0x58 of field_0x0's object to entry colour of a table of six colours
     * (white, black, yellow, red, green, blue), its red, green and blue scaled by alpha when alpha
     * is below 1; returns 0 when there is no object or brush, otherwise 1 (behaviour from its
     * body). colour must be 0 to 5 (unchecked). */
    int fn_802BEC5C(float alpha, int colour);
    /* Draws text id through field_0x0's object with fn_80049BC0 at x / 512 and 1 - y / height,
     * the height being g_gameState.screenHeight (in Japan and PAL, 528 when fn_80305BE8 returns
     * nonzero; only PAL sets that flag). It first stores field_0x8 at the object's 0x64 and 2 or 1
     * at its 0x70 by arg5, and passes arg2 through. Returns 0 when there is no object, otherwise 1
     * (behaviour from its body). */
    int fn_802BEEC8(int id, int arg2, float x, float y, bool arg5);
    /* Draws text id like fn_802BEEC8 at the translation of node; returns 0 when node equals
     * lbl_805EE11C (RCPtr's operator==) or when there is no object, otherwise 1 (behaviour from
     * its body). Otherwise node must hold a node (its translation is read unchecked). */
    int fn_802BED7C(int id, int arg2, Chao::CSD::RCPtr<Chao::CSD::CNode> node, bool arg5);
    /* Returns fn_802BEF78() (AdvReal::AdvFolder's destructor calls it; behaviour from its body). */
    int fn_802BF184();
    /* Calls fn_802BEFB4, passes a weak pointer to the new message data to fn_801FB0BC on
     * UnkManager_80109D64 and sets field_0x8 to 0.04 (AdvReal::AdvFolder's constructor calls it;
     * behaviour from its body). */
    void fn_802BF1BC();
    /* Stores the text scale. Matching workaround: an inferred inline member (name inferred),
     * through which the select menu's fn_802C485C stores field_0x8. The PS2 release (SLUS-21261)
     * expands this class's singleton getter in that function except in these two statements
     * (0x5A4708 and 0x5A4D24): its compiler leaves the calls inside a statement that is itself one
     * inline call. Revisit when a release with a copy turns up. */
    void SetScale(float scale) {
        field_0x8 = scale;
    }

    /* 0x0 */ boost::shared_ptr<TMessageDisp> field_0x0;
    /* The scale that the draw functions store at 0x64 of the message data (0.04 from
     * fn_802BF1BC; meaning unknown). */
    /* 0x8 */ float field_0x8;
};
CHECK_SIZEOF(UnkObject_802BF214, 0xC);

#endif
