#ifndef GAME_FILENAME_H
#define GAME_FILENAME_H

#include <cstring>

/* The namespace has its name from an unstripped PS2 binary of Sonic Heroes, whose
 * nFileName::CheckFileExt has the same instructions as the copy at 0x3DDF60 in the PS2 release of
 * this game (SLUS-21261). The name of this header is inferred. */
namespace nFileName {

/* Whether name contains a '.' and the four characters from the first one on are the first four of
 * extension. Two files that are compiled without inlining, Game/fn_80171B38.cpp and
 * Game/EventLightLoader.cpp, call it (USA (GUPE8P) 0x80171E74, Japan (GUPJ8P) 0x8017221C, PAL
 * (GUPP8P) 0x80172258), also in the PS2 release; the others expand it. */
inline bool CheckFileExt(const char *name, const char *extension) {
    const char *dot = strchr(name, '.');
    if (dot != NULL && strncmp(dot, extension, 4) == 0) {
        return true;
    }
    return false;
}

} // namespace nFileName

#endif
