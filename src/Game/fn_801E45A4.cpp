#include <dolphin/types.h>
#include <cstdio>
#include "Game/UnkGameTime_801E45A4.h"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

/* Formats the per-region build date and time strings into buffer and returns buffer. Requires
 * buffer to be non-null with room for at least 21 bytes (including NUL). */
extern "C" char *fn_801E4700(char *buffer) {
#if defined(VERSION_GUPE8P)
    sprintf(buffer, "%s %s", "Oct 10 2005", "23:48:24");
#elif defined(VERSION_GUPJ8P)
    sprintf(buffer, "%s %s", "Oct 16 2005", "15:45:51");
#elif defined(VERSION_GUPP8P)
    sprintf(buffer, "%s %s", "Oct 20 2005", "11:17:41");
#endif
    return buffer;
}

/* Zeroes all members. */
UnkGameTime_801E45A4::UnkGameTime_801E45A4() {
    m_totalSeconds = 0.0f;
    m_minutes = 0;
    m_seconds = 0;
    m_centiseconds = 0;
}

/* Stores seconds in m_totalSeconds and splits it into minutes, seconds and centiseconds
 * (requires finite seconds whose truncated value fits in s32; native fctiwz
 * conversion without a range check). */
void UnkGameTime_801E45A4::fn_801E4678(float seconds) {
    s32 total = (s32)seconds;
    m_totalSeconds = seconds;
    m_centiseconds = (s8)(100.0f * (seconds - (float)total));
    m_minutes = total / 60;
    m_seconds = (s8)(total % 60);
}

/* Stores minutes, seconds and centiseconds and computes m_totalSeconds. */
UnkGameTime_801E45A4::UnkGameTime_801E45A4(s8 minutes, s8 seconds, s8 centiseconds) {
    m_minutes = minutes;
    m_seconds = seconds;
    m_centiseconds = centiseconds;
    m_totalSeconds = (float)centiseconds / 100.0f + (float)(seconds + minutes * 60);
}

/* Splits seconds into minutes, seconds and centiseconds without updating m_totalSeconds
 * (requires finite seconds whose truncated value fits in s32; native fctiwz
 * conversion without a range check). */
void UnkGameTime_801E45A4::fn_801E45A4(float seconds) {
    s32 total = (s32)seconds;
    m_centiseconds = (s8)(100.0f * (seconds - (float)total));
    m_minutes = total / 60;
    m_seconds = (s8)(total % 60);
}
