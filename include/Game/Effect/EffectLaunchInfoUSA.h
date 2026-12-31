#ifndef GAME_EFFECT_EFFECTLAUNCHINFOUSA_H
#define GAME_EFFECT_EFFECTLAUNCHINFOUSA_H

#include "Game/Effect/EffectLaunchInfo.h"
#include <dolphin/types.h>
#include "layout_check.h"

class ResourceOneFile;

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Class and base names come from RTTI; member name inferred. The constructor passes its first
 * argument to EffectLaunchInfo and stores the second, a ResourceOneFile (0x80304F60, USA (GUPE8P)),
 * in m_resource.
 * The constructor and destructor are inline (inferred): the PJS launcher's file has the RTTI
 * records of EffectLaunchInfo and EffectLaunchInfoUSA (names at 0x8050B684 and 0x8050B6A8, USA
 * (GUPE8P)) before those of the shared pointer's counter, which a unit gives when it emits weak
 * copies of these members and of the vtable; with the members declared out of line they come after
 * Launcher's (measured). Both call an inline member of EffectLaunchInfo, and at the game's inline
 * depth of 1 an inline function that calls another inline function is not expanded at its call
 * sites, so they stay out of line; 0x8002759C and 0x800275C0 are the copies the linker kept. */
struct EffectLaunchInfoUSA : public ::Effect::System::EffectLaunchInfo {
    EffectLaunchInfoUSA(::Effect::System::EffectFileHeader *file, ResourceOneFile *resource)
        : EffectLaunchInfo(file), m_resource(resource) {}
    virtual ~EffectLaunchInfoUSA() {}

    /* 0x08 */ ResourceOneFile *m_resource;
};
CHECK_SIZEOF(EffectLaunchInfoUSA, 0xC);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
