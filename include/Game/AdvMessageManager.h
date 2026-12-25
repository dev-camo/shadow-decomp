#ifndef GAME_ADVMESSAGEMANAGER_H
#define GAME_ADVMESSAGEMANAGER_H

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

/* Singleton that owns the "Advertise" TMessageDisp and draws menu text (class, member, method and
 * file names inferred). The constructor (USA 0x802BF214) constructs the pointer; m_scale is not
 * touched by it. */
class AdvMessageManager {
  public:
    /* Text colours selected by SetColor (enum and enumerator names inferred from s_colours). */
    enum TextColor {
        COLOR_WHITE = 0,
        COLOR_BLACK = 1,
        COLOR_YELLOW = 2,
        COLOR_RED = 3,
        COLOR_GREEN = 4,
        COLOR_BLUE = 5
    };

    AdvMessageManager();
    /* Both return 1. AdvReal::MemoryCheck::Phase calls them one after the other when
     * g_gameState.languageSettings.language changes. Unload calls fn_801FAFFC on
     * UnkManager_80109D64 and releases m_message; Load replaces m_message with new "Advertise"
     * message data and passes a weak pointer to it to SaveMessageManager::SetMessageDisp (behaviour
     * from their bodies). */
    int Unload();
    int Load();
    /* Sets the brush at 0x58 of m_message's object to entry colour of s_colours (white, black,
     * yellow, red, green, blue), its red, green and blue scaled by alpha when alpha is below 1;
     * returns 0 when there is no object or brush, otherwise 1 (behaviour from its body). colour
     * must be in [COLOR_WHITE, COLOR_BLUE] (unchecked). */
    int SetColor(float alpha, TextColor colour);
    /* Draws text id through m_message's object with fn_80049BC0 at x / 512 and 1 - y / height,
     * the height being g_gameState.screenHeight (in Japan and PAL, 528 when fn_80305BE8 returns
     * nonzero; only PAL sets that flag). It first stores m_scale at the object's 0x64 and 2 or 1
     * at its 0x70 by arg5, and passes arg2 through. Returns 0 when there is no object, otherwise 1
     * (behaviour from its body). */
    int Draw(int id, int arg2, float x, float y, bool arg5);
    /* Draws text id like Draw at the translation of node; returns 0 when node equals lbl_805EE11C
     * (RCPtr's operator==) or when there is no object, otherwise 1 (behaviour from its body).
     * Otherwise node must hold a node (its translation is read unchecked). */
    int DrawAtNode(int id, int arg2, Chao::CSD::RCPtr<Chao::CSD::CNode> node, bool arg5);
    /* Calls SaveMessageManager::ClearMessageDisp and returns Unload() (AdvReal::AdvFolder's
     * destructor calls it; behaviour from its body). */
    int Finalize();
    /* Calls Load, passes a weak pointer to the new message data to fn_801FB0BC on
     * UnkManager_80109D64 and sets m_scale to 0.04 (AdvReal::AdvFolder's constructor calls it;
     * behaviour from its body). */
    void Initialize();
    /* Stores the text scale. Matching workaround: an inferred inline member (name inferred),
     * through which the select menu's DrawInfoPanel stores m_scale. The PS2 release (SLUS-21261)
     * expands this class's singleton getter in that function except in these two statements
     * (0x5A4708 and 0x5A4D24): its compiler leaves the calls inside a statement that is itself one
     * inline call. Revisit when a release with a copy turns up. */
    void SetScale(float scale) {
        m_scale = scale;
    }

    /* 0x0 */ boost::shared_ptr<TMessageDisp> m_message;
    /* The scale that Draw and DrawAtNode store at 0x64 of the message data (0.04 from Initialize;
     * name inferred). */
    /* 0x8 */ float m_scale;
};
CHECK_SIZEOF(AdvMessageManager, 0xC);

#endif
