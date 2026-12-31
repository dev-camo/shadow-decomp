#ifndef GAME_EFFECT_EFFECTLAUNCHINFORW3_H
#define GAME_EFFECT_EFFECTLAUNCHINFORW3_H

#include "Game/Effect/EffectLaunchInfo.h"

struct RwTexDictionary;
struct RpClump;

namespace Effect {
namespace RW3 {

/* Class/base names come from RTTI; member names are inferred and pointer fields are borrowed. */
struct EffectLaunchInfoRW3 : public System::EffectLaunchInfo {
    EffectLaunchInfoRW3(System::EffectFileHeader *file, RwTexDictionary *dictionary, RpClump *clump,
                        unsigned int field10);
    virtual ~EffectLaunchInfoRW3() {}

    /* 0x08 */ RwTexDictionary *m_dictionary;
    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ unsigned int field_0x10; // Copied word; meaning is unresolved.
};
CHECK_SIZEOF(EffectLaunchInfoRW3, 0x14);

} // namespace RW3
} // namespace Effect

#endif
