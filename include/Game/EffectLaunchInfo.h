#ifndef GAME_EFFECTLAUNCHINFO_H
#define GAME_EFFECTLAUNCHINFO_H

#include "layout_check.h"

namespace Effect {
namespace System {

struct UnkEffectFileData;

/* Class name from RTTI; member name inferred. The file data is borrowed. */
class EffectLaunchInfo {
  public:
    EffectLaunchInfo(UnkEffectFileData *file) : m_file(file) {}
    virtual ~EffectLaunchInfo() {}

    /* 0x04 */ UnkEffectFileData *m_file;
};
CHECK_SIZEOF(EffectLaunchInfo, 0x8);

} // namespace System
} // namespace Effect

#endif
