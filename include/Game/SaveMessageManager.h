#ifndef GAME_SAVEMESSAGEMANAGER_H
#define GAME_SAVEMESSAGEMANAGER_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class TMessageDisp;

/* The message that is shown and its state (class name inferred; constructor USA (GUPE8P)
 * 0x802E5B74); defined in Game/SaveMessageManager.cpp. */
class SaveMessageState;

/* What PollMessage reports: nothing yet, or the answer that the message's table gives for the
 * chosen option (enum and enumerator names inferred; one byte in the PS2 release (SLUS-21261),
 * 0x60AA10). */
enum SaveMessageAnswer { ANSWER_NONE, ANSWER_1, ANSWER_2, ANSWER_3 };

/* Singleton that shows the messages of the save system, one at a time (class, method and file
 * names inferred; singleton accessor USA (GUPE8P) 0x80117514 in Game/SavePoint.cpp). None of the
 * methods checks that m_state is set. A message is asked for by its id, an index into a table of
 * 0x4B entries that is not checked (the North American Xbox release asserts 0 <= id < 0x4B at
 * 0x2A5690), and has to be asked for in every frame in which it is to stay. All nine methods take
 * this in ecx in the North American Xbox release (0x2A5690..0x2A63F8). */
class SaveMessageManager {
  public:
    SaveMessageManager();
    ~SaveMessageManager();

    /* True while no message can be seen. */
    bool IsHidden();
    /* Takes the message away without a fade-out. NowLoading calls it when it shows the loading
     * screen. */
    void HideImmediate();
    /* Asks for a message. Ids 0x45 to 0x48 are always taken, others only as long as nothing has
     * asked for the message that is shown in this frame. pad is the pad state that answers the
     * message; with isDelayed set the message appears only after 0.5 seconds. */
    void RequestMessage(int id, int pad, int isDelayed);
    /* Asks for a message as RequestMessage does and returns its answer: ANSWER_NONE while no option
     * is chosen, and ANSWER_2 at once for a message without options. */
    SaveMessageAnswer PollMessage(int id, int pad, int isDelayed);
    /* Takes the text window for the messages away. */
    void ClearMessageDisp();
    /* Sets the text window for the messages. */
    void SetMessageDisp(boost::weak_ptr<TMessageDisp> message);
    /* Creates the task that shows the messages (SaveCycle::MessageDrawTask), unless it exists. */
    void CreateDrawTask();
    /* Steps input and fade for the active message (called by SaveCycle::MessageDrawTask). */
    void Update();
    /* Draws the window and active message text (called by SaveCycle::MessageDrawTask). */
    void Draw();

    /* 0x0 */ SaveMessageState *m_state;
};
CHECK_SIZEOF(SaveMessageManager, 0x4);

#endif
