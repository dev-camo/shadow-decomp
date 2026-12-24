#ifndef GAME_UNKMANAGER_80117514_H
#define GAME_UNKMANAGER_80117514_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class TMessageDisp;

/* The message that is shown and its state (placeholder name after its constructor at USA (GUPE8P)
 * 0x802E5B74); defined in Game/UnkManager_80117514.cpp. */
class UnkObject_802E5B74;

/* Shows the messages of the save system, one at a time (placeholder name after the address of its
 * singleton accessor, USA (GUPE8P) 0x80117514 in Game/SavePoint.cpp; the original class is
 * unknown). */
class UnkManager_80117514 {
  public:
    UnkManager_80117514();
    ~UnkManager_80117514();

    /* 0x0 */ UnkObject_802E5B74 *m_state;
};
CHECK_SIZEOF(UnkManager_80117514, 0x4);

/* The manager's functions (meanings inferred from their bodies). None checks that m_state is set.
 * A message is asked for by its id, an index into a table of 0x4B entries that is not checked, and
 * has to be asked for in every frame in which it is to stay. */
extern "C" {
/* True while no message can be seen. */
bool fn_802E5810(UnkManager_80117514 *manager);
/* Takes the message away without a fade-out. NowLoading calls it when it shows the loading
 * screen. */
void fn_802E582C(UnkManager_80117514 *manager);
/* Asks for a message. Ids 0x45 to 0x48 are always taken, others only as long as nothing has asked
 * for the message that is shown in this frame. pad is the pad state that answers the message; with
 * isDelayed set the message appears only after 0.5 seconds. */
void fn_802E585C(UnkManager_80117514 *manager, int id, int pad, int isDelayed);
/* Asks for a message as fn_802E585C does and returns its answer: the result of the chosen option,
 * 0 while there is none, and 2 for a message without options. */
int fn_802E58B4(UnkManager_80117514 *manager, int id, int pad, int isDelayed);
/* Takes the text window for the messages away. */
void fn_802E5958(UnkManager_80117514 *manager);
/* Sets the text window for the messages. */
void fn_802E597C(UnkManager_80117514 *manager, const boost::weak_ptr<TMessageDisp> &message);
/* Creates the task that shows the messages (SaveCycle::MessageDrawTask), unless it exists. */
void fn_802E59A0(UnkManager_80117514 *manager);
}

#if !defined(VERSION_GUPE8P)
/* Japan and PAL only (0x80342284 in Japan, 0x80342AB0 in PAL; the USA build has no copy): returns
 * the word at 0x2C of each of two objects that two static pointers hold, or 0 for a null pointer,
 * combined with a bitwise or (behaviour inferred from its body; meaning unknown). */
extern "C" int fn_80342284(void);
#endif

#endif
