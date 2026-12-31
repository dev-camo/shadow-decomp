#ifndef GAME_EFFECT_EFFECTLAUNCHINFO_H
#define GAME_EFFECT_EFFECTLAUNCHINFO_H

#include "layout_check.h"

namespace Effect {
namespace System {

struct EffectFileHeader;

/* Class name from RTTI; member name inferred. The file data is borrowed. */
struct EffectLaunchInfo {
    EffectLaunchInfo(EffectFileHeader *file) : m_file(file) {}
    virtual ~EffectLaunchInfo() {}

    /* 0x04 */ EffectFileHeader *m_file;
};
CHECK_SIZEOF(EffectLaunchInfo, 0x8);

} // namespace System
} // namespace Effect

#endif
