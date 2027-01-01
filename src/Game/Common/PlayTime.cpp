/* The time class PlayTime and the constructor of BuildDate. File name inferred from the class: the
 * North American Xbox release links most files of this folder in alphabetical order, and there this
 * one (0x5B540) stands between PickupCharInfo.cpp and RenderStatic.cpp. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <dolphin/types.h>
#include <cstdio>
#include "Game/Common/PlayTime.h"
#include "Game/System/Singleton.h"

/* Matching workaround: the build-date singleton pointer precedes the startup file's .sbss
 * by eight bytes. Instantiating the template beside the constructor puts the four-byte
 * pointer here and leaves four bytes of linker alignment. Defining it in the startup file
 * shifts the guards there. Revisit if the original file boundary becomes known. */
template class Sonicteam::System::Singleton<BuildDate, Sonicteam::System::CreateStatic<BuildDate> >;

BuildDate::BuildDate() {
#if defined(VERSION_GUPE8P)
    sprintf(m_text, "%s %s", "Oct 10 2005", "23:48:24");
#elif defined(VERSION_GUPJ8P)
    sprintf(m_text, "%s %s", "Oct 16 2005", "15:45:51");
#elif defined(VERSION_GUPP8P)
    sprintf(m_text, "%s %s", "Oct 20 2005", "11:17:41");
#endif
}

PlayTime::PlayTime() {
    Clear();
}

/* Stores seconds in m_totalSeconds and splits it into minutes, seconds and centiseconds
 * (requires finite seconds whose truncated value fits in s32; native fctiwz
 * conversion without a range check). */
PlayTime::PlayTime(float seconds) {
    m_totalSeconds = seconds;
    Split(seconds);
}

/* Stores minutes, seconds and centiseconds and computes m_totalSeconds. */
PlayTime::PlayTime(s8 minutes, s8 seconds, s8 centiseconds) {
    m_minutes = minutes;
    m_seconds = seconds;
    m_centiseconds = centiseconds;
    m_totalSeconds = (float)centiseconds / 100.0f + (float)(seconds + minutes * 60);
}

/* Splits seconds into minutes, seconds and centiseconds without updating m_totalSeconds
 * (requires finite seconds whose truncated value fits in s32; native fctiwz
 * conversion without a range check). */
void PlayTime::Split(float seconds) {
    s32 total = (s32)seconds;
    m_centiseconds = (s8)(100.0f * (seconds - (float)total));
    m_minutes = total / 60;
    m_seconds = (s8)(total % 60);
}

/* Matching workaround: this function is inferred. The linked image has no copy of it, only its code
 * in the default constructor, and the same holds for the PS2 release (SLUS-21261) and the North
 * American Xbox release. Its zero is the first constant in .sdata2, before those of Split. The
 * compiler creates constants function by function, beginning with the last one of the file, so the
 * zero belongs to a function defined after Split. With the statements in the constructor it comes
 * after them. Revisit if a build with a copy turns up. */
void PlayTime::Clear() {
    m_totalSeconds = 0.0f;
    m_minutes = 0;
    m_seconds = 0;
    m_centiseconds = 0;
}
