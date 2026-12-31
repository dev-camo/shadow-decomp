#ifndef GAME_EFFECT_EFFECTSCREENPARAMSRW3_H
#define GAME_EFFECT_EFFECTSCREENPARAMSRW3_H

#include "rw/rwcore.h"
#include "layout_check.h"

namespace Effect {
namespace RW3 {

/* Parameter records for the RW3 screen effects (Glare, Blur, ScreenColor, FullScreenShimmer and
 * GlobalLensFlare). The effect group names, labeled parameter names and bool vs unsigned char
 * types come from the E3 2005 prototype (G9SJ8P) variable editor (VariableBool for Enable,
 * Inverse, etc.; VariableBasic<unsigned char> for Alpha, Halation and colours); the C++ struct
 * names and unlabeled members are inferred from use. Unread fields keep offset placeholder
 * names. */

/* Glare (E3 variable-editor group "Glare"): two-stage downsampled additive bloom.
 * m_enable is inferred from PreGlare/PostGlare and EffectGlobalParamRW3; the remaining fields match
 * the E3 labels (Enable 2, Enable 4, Write Back to Base, Get Raster from Base, Alpha2, Alpha4,
 * Shift2, Shift4, X/Y Repeat2, X/Y Repeat4). */
struct GlareParam {
    GlareParam(bool enable = false, bool enable2 = false, bool enable4 = false,
               bool writeBackToBase = false, bool getRasterFromBase = false,
               unsigned char alpha2 = 0, unsigned char alpha4 = 0, float shift2 = 0.0f,
               float shift4 = 0.0f, int xRepeat2 = 0, int yRepeat2 = 0, int xRepeat4 = 0,
               int yRepeat4 = 0)
        : m_enable(enable), m_enable2(enable2), m_enable4(enable4),
          m_writeBackToBase(writeBackToBase), m_getRasterFromBase(getRasterFromBase),
          m_alpha2(alpha2), m_alpha4(alpha4), m_shift2(shift2), m_shift4(shift4),
          m_xRepeat2(xRepeat2), m_yRepeat2(yRepeat2), m_xRepeat4(xRepeat4), m_yRepeat4(yRepeat4) {}

    /* 0x00 */ bool m_enable;
    /* 0x01 */ bool m_enable2;
    /* 0x02 */ bool m_enable4;
    /* 0x03 */ bool m_writeBackToBase;
    /* 0x04 */ bool m_getRasterFromBase;
    /* 0x05 */ unsigned char m_alpha2;
    /* 0x06 */ unsigned char m_alpha4;
    /* 0x08 */ float m_shift2;
    /* 0x0C */ float m_shift4;
    /* 0x10 */ int m_xRepeat2;
    /* 0x14 */ int m_yRepeat2;
    /* 0x18 */ int m_xRepeat4;
    /* 0x1C */ int m_yRepeat4;
};
CHECK_SIZEOF(GlareParam, 0x20);

/* Blur (E3 variable-editor group "Blur": Enable, Alpha, Scale). */
struct BlurParam {
    //! @bug The original constructor leaves field_0x8[0..1] uninitialized, yet callers copy all 16
    //! bytes through GetBlurParam/SetBlurParam and EffectGlobalParamRW3::Update blends
    //! m_initialBlur.field_0x8[0..1] (undefined read; EffectBlurRW3 never reads field_0x8, so
    //! nothing rendered depends on those values). Builds without SHADOW_MATCHING zero both floats.
    BlurParam(bool enable = false, unsigned char alpha = 0, float scale = 1.0f)
        : m_enable(enable), m_alpha(alpha), m_scale(scale) {
#ifndef SHADOW_MATCHING
        field_0x8[0] = 0.0f;
        field_0x8[1] = 0.0f;
#endif
    }

    /* 0x00 */ bool m_enable;
    /* 0x01 */ unsigned char m_alpha;
    /* 0x04 */ float m_scale;
    /* All six blur records on the disc (90, 91, 285 and 286 of common/CommonEffect.one, 202 and
     * 203 of common/SShadowEffect.one) store 0.5f in both slots, the point about which Blur::Draw
     * scales the picture; no platform's Blur::Draw reads them, so the placeholder name stays. */
    /* 0x08 */ float field_0x8[2];
};
CHECK_SIZEOF(BlurParam, 0x10);

/* ScreenColor (E3 variable-editor group "ScreenColor": Enable, Inverse, VTX R/G/B/A,
 * BG R/G/B/A). */
struct ScreenColorParam {
    ScreenColorParam(bool enable = false, bool inverse = false, bool field2 = false)
        : m_enable(enable), m_inverse(inverse), field_0x2(field2) {
        RwRGBA white = {0xFF, 0xFF, 0xFF, 0xFF};
        m_vertexColor = white;
        RwRGBA black = {0, 0, 0, 0};
        m_bgColor = black;
    }

    /* 0x00 */ bool m_enable;
    /* 0x01 */ bool m_inverse;
    /* 0x02 */ bool field_0x2;
    /* 0x03 */ RwRGBA m_vertexColor;
    /* 0x07 */ RwRGBA m_bgColor;
};
CHECK_SIZEOF(ScreenColorParam, 0xB);

/* One axis of FullScreenShimmerParam; the original copy operations preserve two equal groups of six
 * words. m_amplitude, m_cycle and m_waveLength match the E3 labels (Amplitude/Cycle/WaveLength W
 * and H); m_divisions, m_rangeMin and m_rangeMax are inferred from grid allocation and layout. */
struct FullScreenShimmerAxisParam {
    FullScreenShimmerAxisParam(int divisions, float amplitude, float cycle, float waveLength,
                               float rangeMin, float rangeMax)
        : m_divisions(divisions), m_amplitude(amplitude), m_cycle(cycle), m_waveLength(waveLength),
          m_rangeMin(rangeMin), m_rangeMax(rangeMax) {}

    /* 0x00 */ s32 m_divisions;
    /* 0x04 */ float m_amplitude;
    /* 0x08 */ float m_cycle;
    /* 0x0C */ float m_waveLength;
    /* 0x10 */ float m_rangeMin;
    /* 0x14 */ float m_rangeMax;
};
CHECK_SIZEOF(FullScreenShimmerAxisParam, 0x18);

/* FullScreenShimmer (E3 variable-editor group "FullScreenShimmer": Enable, W and H wave groups).
 * m_alpha is inferred from FullScreenShimmer::Draw, which writes it to vertex alpha. */
struct FullScreenShimmerParam {
    FullScreenShimmerParam(bool enable = false, unsigned char alpha = 0xFF, int widthDivisions = 0,
                           float widthAmplitude = 0.0f, float widthCycle = 0.0f,
                           float widthWaveLength = 0.0f, float widthRangeMin = 0.0f,
                           float widthRangeMax = 1.0f, int heightDivisions = 0,
                           float heightAmplitude = 0.0f, float heightCycle = 0.0f,
                           float heightWaveLength = 0.0f, float heightRangeMin = 0.0f,
                           float heightRangeMax = 1.0f)
        : m_enable(enable), m_alpha(alpha), m_width(widthDivisions, widthAmplitude, widthCycle,
                                                    widthWaveLength, widthRangeMin, widthRangeMax),
          m_height(heightDivisions, heightAmplitude, heightCycle, heightWaveLength, heightRangeMin,
                   heightRangeMax) {}

    /* 0x00 */ bool m_enable;
    /* 0x01 */ unsigned char m_alpha;
    /* 0x02 */ unsigned char field_0x2[3];
    /* 0x08 */ FullScreenShimmerAxisParam m_width;
    /* 0x20 */ FullScreenShimmerAxisParam m_height;
};
CHECK_SIZEOF(FullScreenShimmerParam, 0x38);

/* GlobalLensFlare (E3 variable-editor group "GlobalLensFlare": Enable, Alpha, Halation,
 * PosX/PosY/PosZ). */
struct GlobalLensFlareParam {
    GlobalLensFlareParam(bool enable = false, unsigned char alpha = 0, unsigned char halation = 0)
        : m_enable(enable), m_alpha(alpha), m_halation(halation) {
        RwV3d position = {0.0f, 0.0f, 0.0f};
        m_position = position;
    }

    /* 0x00 */ bool m_enable;
    /* 0x01 */ unsigned char m_alpha;
    /* 0x02 */ unsigned char m_halation;
    /* 0x04 */ RwV3d m_position;
};
CHECK_SIZEOF(GlobalLensFlareParam, 0x10);

} // namespace RW3
} // namespace Effect

#endif
