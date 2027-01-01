/* EventControl and IsStageEvent (USA (GUPE8P) 0x80174234-0x80174468). File name inferred from the
 * class.
 *
 * Why it is a file of its own: in the PS2 release (SLUS-21261) these functions stand in the same
 * order (0x37F460-0x37F69F), but in front of EventFolder.cpp (0x37F700), while
 * PjsEventActionManager.cpp starts behind that file (0x37F800). Initialize calls the folder's
 * constructor, which the compiler expands within one file, and the members of BitArray<256>, which
 * it writes at the end of a file's code, stand between the two files. The North American Xbox
 * release repeats the constant 0.0001f once per source file, in front of the data that the file's
 * code uses: one copy (0x46D9F4) stands in front of the text that StartEvent formats there, the
 * next one (0x46DA34) in front of the folder's vtable.
 *
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Event/EventControl.h"
#include "Game/Event/PjsEventActionManager.h"
#include "Game/Event/EventFolder.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/Common/SaveData.h"
#include "Game/Common/TaskManager.h"
#include <cstdarg>
#include <cstdio>

void EventControl::Initialize() {
    m_folder = new TPjsEventFolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene));
    m_manager = 0;
    m_isFirstTime = true;
}

void EventControl::Finalize() {}

void EventControl::StartEvent(int eventId) {
    if (m_folder) {
        m_manager = new TPjsEventActionManager(m_folder, eventId);
    }
    EventMovieBit bit = EventMovieManager::GetMovieBit(eventId);
    if (bit != EVENT_MOVIE_BIT_NONE) {
        SaveData *save = SaveData::Instance();
        if (save->m_current.game.watchedEvents.Test(bit)) {
            m_isFirstTime = false;
        } else {
            m_isFirstTime = true;
        }
        save->m_current.game.watchedEvents.Set(bit);
    }
}

void EventControl::RequestSkip() {
    if (m_manager != 0) {
        m_manager->RequestSkip();
    }
}

void EventControl::LogMessage(const char *format, ...) {
    char message[0x100];
    va_list args;
    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);
}

bool IsStageEvent(int eventId) {
    return eventId < 1000;
}
