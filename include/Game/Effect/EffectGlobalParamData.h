#ifndef GAME_EFFECT_EFFECTGLOBALPARAMDATA_H
#define GAME_EFFECT_EFFECTGLOBALPARAMDATA_H

#include "layout_check.h"
#include "rw/rwcore.h"

namespace Effect {
namespace System {

/* Serialized global-parameter record kind (type and enumerator names inferred from the
 * EffectGlobalParamRW3 and EffectGlobalParamUSA switch cases). */
enum EffectGlobalParamType {
    EFFECT_GLOBAL_PARAM_GLARE = 0,
    EFFECT_GLOBAL_PARAM_BLUR = 1,
    EFFECT_GLOBAL_PARAM_SCREEN_COLOR = 2,
    EFFECT_GLOBAL_PARAM_FULL_SCREEN_SHIMMER = 3,
    EFFECT_GLOBAL_PARAM_VOLUME_SHADOW = 4
};

/* Common accessed prefix of the serialized parameter records (type name inferred). */
struct EffectGlobalParamData {
    /* 0x00 */ int type; /* an EffectGlobalParamType */
    /* 0x04 */ unsigned int flags;
};
CHECK_SIZEOF(EffectGlobalParamData, 0x8);

/* Accessed prefixes only; complete serialized record extents are unknown. Record and named
 * field names are inferred from the EffectGlobalParamRW3 and EffectGlobalParamUSA copies. */
struct EffectGlareParamData : EffectGlobalParamData {
    /* Bits of EffectGlobalParamData::flags (names inferred from EffectGlobalParamRW3 and the
     * corresponding GlareParam fields). */
    enum Flag {
        FLAG_ENABLE_2 = 1 << 0,
        FLAG_ENABLE_4 = 1 << 1,
        FLAG_WRITE_BACK_TO_BASE = 1 << 2,
        FLAG_GET_RASTER_FROM_BASE = 1 << 3
    };

    /* 0x08 */ unsigned char alpha2;
    /* 0x09 */ unsigned char alpha4;
    /* 0x0C */ float shift2;
    /* 0x10 */ float shift4;
    /* 0x14 */ int xRepeat2;
    /* 0x18 */ int yRepeat2;
    /* 0x1C */ int xRepeat4;
    /* 0x20 */ int yRepeat4;
};
CHECK_SIZEOF(EffectGlareParamData, 0x24);

struct EffectBlurParamData : EffectGlobalParamData {
    /* 0x08 */ unsigned char alpha;
    /* 0x0C */ float scale;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(EffectBlurParamData, 0x18);

struct EffectScreenColorParamData : EffectGlobalParamData {
    /* Bit of EffectGlobalParamData::flags copied to ScreenColorParam::m_inverse (name inferred
     * from EffectGlobalParamRW3). Bit 0x20 is copied to ScreenColorParam::field_0x2, which has no
     * reader in retail code. */
    enum Flag { FLAG_INVERSE = 1 << 4 };

    /* 0x08 */ RwRGBA vertexColor;
    /* 0x0C */ RwRGBA bgColor;
};
CHECK_SIZEOF(EffectScreenColorParamData, 0x10);

struct EffectFullScreenShimmerParamData : EffectGlobalParamData {
    /* These serialized bytes have no identified reader or recovered type. */
    /* 0x08 */ unsigned char field_0x8[4];
    /* 0x0C */ int widthDivisions;
    /* 0x10 */ int heightDivisions;
    /* 0x14 */ float widthRangeMin;
    /* 0x18 */ float heightRangeMin;
    /* 0x1C */ float widthRangeMax;
    /* 0x20 */ float heightRangeMax;
    /* 0x24 */ float widthAmplitude;
    /* 0x28 */ float heightAmplitude;
    /* 0x2C */ float widthCycle;
    /* 0x30 */ float heightCycle;
    /* 0x34 */ float widthWaveLength;
    /* 0x38 */ float heightWaveLength;
};
CHECK_SIZEOF(EffectFullScreenShimmerParamData, 0x3C);

struct EffectVolumeShadowParamData : EffectGlobalParamData {
    /* 0x08 */ int overlapMax;
    /* Only red, green and blue are read. */
    /* 0x0C */ RwRGBA color;
};
CHECK_SIZEOF(EffectVolumeShadowParamData, 0x10);

} // namespace System
} // namespace Effect

#endif
