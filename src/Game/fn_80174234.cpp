/* The object that holds the running event (UnkObject_801723E0, a placeholder name) and a test of
 * the event number: USA (GUPE8P) 0x80174234-0x80174468. The original file name is unknown.
 *
 * Why it is a file of its own: in the PS2 release (SLUS-21261) these functions stand in the same
 * order (0x37F460-0x37F69F), but in front of TPjsEventFolder.cpp (0x37F700), while
 * TPjsEventActionManager.cpp starts behind that file (0x37F800). Initialize calls the folder's
 * constructor, which the compiler expands within one file, and the members of BitArray<256>, which
 * it writes at the end of a file's code, stand between the two files. The North American Xbox
 * release repeats the constant 0.0001f once per source file, in front of the data that the file's
 * code uses: one copy (0x46D9F4) stands in front of the text that StartEvent formats there, the
 * next one (0x46DA34) in front of the folder's vtable.
 *
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EventControl.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TPjsEventFolder.h"
#include "Game/EventMovieManager.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/TaskManager.h"
#include <cstdarg>
#include <cstdio>

void UnkObject_801723E0::Initialize() {
    field_0x4 = new TPjsEventFolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene));
    field_0x0 = 0;
    field_0x8 = true;
}

void UnkObject_801723E0::fn_801743B8() {}

void UnkObject_801723E0::StartEvent(int eventId) {
    if (field_0x4 != 0) {
        field_0x0 = new TPjsEventActionManager(field_0x4, eventId);
    }
    int bit = EventMovieManager::GetMovieBit(eventId);
    if (bit != -1) {
        UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
        if (save->field_0x0.field_0x30.field_0x1724.Test(bit)) {
            field_0x8 = false;
        } else {
            field_0x8 = true;
        }
        save->field_0x0.field_0x30.field_0x1724.Set(bit);
    }
}

void UnkObject_801723E0::RequestSkip() {
    if (field_0x0 != 0) {
        field_0x0->RequestSkip();
    }
}

void UnkObject_801723E0::LogMessage(const char *format, ...) {
    char message[0x100];
    va_list args;
    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);
}

/* Whether eventId is below 1000 (meaning unknown). */
extern "C" bool fn_80174234(int eventId) {
    return eventId < 1000;
}
