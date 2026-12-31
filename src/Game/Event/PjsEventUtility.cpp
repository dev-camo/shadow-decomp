/* The number of a cut in the file names of the event scenes (USA (GUPE8P) 0x80329524..0x803295F4).
 * The original file name is unknown. The North American Xbox release links the files of an event
 * scene's parts in alphabetical order, and there the function stands behind those of the players
 * (0x22D000) and the tag behind the players' data (0x51B0D0). */
#include "Game/Event/PjsEventUtility.h"
#include "Game/System/AllocateMemory.h"
#include <cstring>

const char *g_eventCutTag = "_CT";

int GetEventCutNumber(const char *fileName) {
    int number = 0;
    char *copy = CopyNameWithoutExtension(fileName);
    char *found = strstr(copy, g_eventCutTag);
    if (found) {
        found += strlen(g_eventCutTag);
        number = (found[0] - '0') * 10 + found[1] - '0';
    }
    FreeMemory(copy);
    return number;
}
