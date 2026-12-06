#include <dolphin/types.h>
#include <cstdio>
#include "layout_check.h"

/* Placeholder view of the 0xC-byte time record operated on by fn_801E45A4..fn_801E46E4 (original
 * type and member names unknown; layout and signedness come from the bodies). Definitions are in
 * reverse address order because MWCC with -inline deferred emits functions last-defined first. */
struct UnkGameTime_801E45A4 {
    /* 0x0 */ s32 m_minutes;
    /* 0x4 */ s8 m_seconds;
    /* 0x5 */ s8 m_centiseconds;
    /* 0x8 */ float m_totalSeconds;
};
CHECK_SIZEOF(UnkGameTime_801E45A4, 0xC);

extern "C" {

/* Formats the per-region build date and time strings into buffer and returns buffer. Requires
 * buffer to be non-null with room for at least 21 bytes (including NUL). */
char *fn_801E4700(char *buffer) {
#if defined(VERSION_GUPE8P)
    sprintf(buffer, "%s %s", "Oct 10 2005", "23:48:24");
#elif defined(VERSION_GUPJ8P)
    sprintf(buffer, "%s %s", "Oct 16 2005", "15:45:51");
#elif defined(VERSION_GUPP8P)
    sprintf(buffer, "%s %s", "Oct 20 2005", "11:17:41");
#endif
    return buffer;
}

/* Zeroes all fields of *time (requires non-null time). */
void fn_801E46E4(UnkGameTime_801E45A4 *time) {
    time->m_totalSeconds = 0.0f;
    time->m_minutes = 0;
    time->m_seconds = 0;
    time->m_centiseconds = 0;
}

/* Stores seconds in m_totalSeconds and splits it into minutes, seconds and centiseconds
 * (requires non-null time and finite seconds whose truncated value fits in s32; native fctiwz
 * conversion without a range check). */
void fn_801E4678(UnkGameTime_801E45A4 *time, float seconds) {
    s32 total = (s32)seconds;
    time->m_totalSeconds = seconds;
    time->m_centiseconds = (s8)(100.0f * (seconds - (float)total));
    time->m_minutes = total / 60;
    time->m_seconds = (s8)(total % 60);
}

/* Stores minutes, seconds and centiseconds and computes m_totalSeconds (requires non-null time). */
void fn_801E460C(UnkGameTime_801E45A4 *time, s8 minutes, s8 seconds, s8 centiseconds) {
    time->m_minutes = minutes;
    time->m_seconds = seconds;
    time->m_centiseconds = centiseconds;
    time->m_totalSeconds = (float)centiseconds / 100.0f + (float)(seconds + minutes * 60);
}

/* Splits seconds into minutes, seconds and centiseconds without updating m_totalSeconds
 * (requires non-null time and finite seconds whose truncated value fits in s32; native fctiwz
 * conversion without a range check). */
void fn_801E45A4(UnkGameTime_801E45A4 *time, float seconds) {
    s32 total = (s32)seconds;
    time->m_centiseconds = (s8)(100.0f * (seconds - (float)total));
    time->m_minutes = total / 60;
    time->m_seconds = (s8)(total % 60);
}

} // extern "C"
