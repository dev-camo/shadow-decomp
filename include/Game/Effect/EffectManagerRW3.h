#ifndef GAME_EFFECT_EFFECTMANAGERRW3_H
#define GAME_EFFECT_EFFECTMANAGERRW3_H

#include "Game/Effect/EffectManager.h"
#include "layout_check.h"
#include <cstddef>

struct RpClump;
struct RpAtomic;
struct RwRaster;
struct RwTexDictionary;
struct RwRGBA;

namespace Effect {
namespace RW3 {

struct GlareParam;
struct BlurParam;
struct ScreenColorParam;
struct FullScreenShimmerParam;
struct GlobalLensFlareParam;
struct GlobalLensFlareItem;
/* PTank cache list node (inferred name; original type name unknown). The North American Xbox
 * release calls an operator delete of the class (0x3125B0) for its nodes, and the PS2 release
 * (SLUS_212.61) fetches EffectSystem at 0x5C38EC and calls Allocate(0x10) at 0x5C3900 (size in
 * delay slot 0x5C3904) in ReleasePTank. */
struct PTankCacheNode {
    static void *operator new(size_t size) {
        return System::EffectSystem::GetInstance()->Allocate(size);
    }
    static void operator delete(void *block) {
        System::EffectSystem::GetInstance()->Free(block);
    }

    PTankCacheNode(RpAtomic *ptank, int particleCount)
        : next(0), ttl(2), atomic(ptank), count(particleCount) {}

    /* 0x00 */ PTankCacheNode *next;
    /* 0x04 */ int ttl;
    /* 0x08 */ RpAtomic *atomic;
    /* 0x0C */ int count;
};
CHECK_SIZEOF(PTankCacheNode, 0x10);
struct Glare;
struct Blur;
struct ScreenColor;
struct FullScreenShimmer;
struct VolumeShadow;
struct GlobalLensFlare;

/* Class and base names come from RTTI. Screen-effect group names (Glare, Blur, ScreenColor,
 * FullScreenShimmer, VolumeShadow, GlobalLensFlare) come from the E3 2005 prototype (G9SJ8P)
 * variable editor and EffectDraw*Task RTTI; method and member names below are inferred from use. */
class EffectManagerRW3 : public System::EffectManager {
  public:
    EffectManagerRW3();
    virtual ~EffectManagerRW3();
    virtual System::EffectElement *CreateElement(System::EffectElementDefinition *definition,
                                                 System::EffectLaunchInfo *info);
    virtual void DrawVolumeShadow(RpClump *clump, bool add, int overlapMax, const RwRGBA &color);
    /* The volume-shadow steps, called by the volume-shadow manager of EffectManagerUSA before its
     * first pass, between its two passes and after them. Each forwards to m_volumeShadow when it
     * exists: the first to BeginFrontFacePass, which saves the render state and clears the shadow
     * raster, the second to BeginBackFacePass, which switches to the back faces, the last to
     * EndPass, which composes the shadows with the colour (adding when add is true and subtracting
     * otherwise; parameter names add and overlapMax from E3 2005 prototype group
     * "VolumeShadow(General)"). Only the RC1 prototype (disc ID GUPP8P) keeps them (its 0x80434560,
     * 0x80434534 and 0x80434508); the retail builds strip them with their only caller, so they are
     * declared and not defined here. Names inferred from that call order. */
    void BeginVolumeShadows();
    void SwitchVolumeShadowPass();
    void EndVolumeShadows(bool add, int overlapMax, const RwRGBA &color);

    GlareParam GetGlareParam();
    void SetGlareParam(const GlareParam &parameters);
    void PostGlare();
    void PreGlare();
    void DestroyGlare();
    void CreateGlare(const GlareParam *parameters);
    BlurParam GetBlurParam();
    void SetBlurParam(const BlurParam &parameters);
    void SetBlurParam(const BlurParam *parameters);
    void SaveScreen();
    void DrawBlur();
    void DestroyBlur();
    void CreateBlur(const BlurParam *parameters);
    ScreenColorParam GetScreenColorParam();
    void SetScreenColorParam(const ScreenColorParam &parameters);
    void DrawScreenColor();
    void DestroyScreenColor();
    void CreateScreenColor(const ScreenColorParam *parameters);
    FullScreenShimmerParam GetFullScreenShimmerParam();
    void SetFullScreenShimmerParam(const FullScreenShimmerParam &parameters);
    void DrawFullScreenShimmer();
    void UpdateFullScreenShimmer(float deltaTime);
    void DestroyFullScreenShimmer();
    void CreateFullScreenShimmer(const FullScreenShimmerParam *parameters);

    /* Inferred name. The RC1 prototype (disc ID GUPP8P) has this function at 0x8042B130 and calls
     * it in Blur::SaveScreen, in EffectShimmerRW3::Render and in the constructors of Glare,
     * ScreenColor, FullScreenShimmer and VolumeShadow. */
    RwRaster *GetRaster() const {
        return m_screenRaster;
    }

#ifndef PLATFORM_PS2
    /* Inferred name. RC1 has this function at 0x8042CFD8 and calls it in the constructors of Glare
     * and VolumeShadow. The PS2 release has only m_screenRaster (SLUS_212.61 0x5C3A50, 0x5C3A90,
     * 0x5C3EB0). */
    RwRaster *GetAuxRaster() const {
        return m_auxRaster;
    }
#endif

    void SetGlobalLensFlareItems(RwTexDictionary *dictionary, GlobalLensFlareItem *items,
                                 int count);
    GlobalLensFlareParam GetGlobalLensFlareParam();
    void SetGlobalLensFlareParam(const GlobalLensFlareParam &parameters);
    void DrawGlobalLensFlare(bool glare);
    void UpdateGlobalLensFlare();
    void DestroyGlobalLensFlare();
    void CreateGlobalLensFlare(const GlobalLensFlareParam *parameters);

    void ClearPTankCache();
    void UpdatePTankCache();
    void ReleasePTank(RpAtomic *atomic, int count);
    RpAtomic *AcquirePTank(int count);
    void DestroyScreenRasters();
    void CreateScreenRasters();

    /* 0x2C */ PTankCacheNode *m_ptankCache;
    /* 0x30 */ int m_ptankCacheCount;
    /* 0x34 */ RwRaster *m_screenRaster;
#ifndef PLATFORM_PS2
    /* 0x38 */ RwRaster *m_auxRaster;
#endif
    /* 0x3C */ Glare *m_glare;
    /* 0x40 */ Blur *m_blur;
    /* 0x44 */ ScreenColor *m_screenColor;
    /* 0x48 */ FullScreenShimmer *m_fullScreenShimmer;
    /* 0x4C */ VolumeShadow *m_volumeShadow;
    /* 0x50 */ GlobalLensFlare *m_globalLensFlare;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered and memberwise copying would alias the owned raster and cache list. */
    EffectManagerRW3(const EffectManagerRW3 &);
    EffectManagerRW3 &operator=(const EffectManagerRW3 &);
};
/* Extent inferred from the final pointer at 0x50 and the derived manager's field at 0x54. In the
 * PS2 release (SLUS_212.61), m_glare is at 0x34 (0x5C678C), m_blur at 0x38 (0x5C4B1C),
 * m_screenColor at 0x3C (0x5CFBFC), m_fullScreenShimmer at 0x40 (0x5CEB0C), m_volumeShadow at
 * 0x44 (0x5C8E78), m_globalLensFlare at 0x48 (0x5CB98C), and EffectManagerUSA::m_volumeShadows
 * follows at 0x4C (0x4839D8). */
CHECK_SIZEOF_GC(EffectManagerRW3, 0x54);
CHECK_OFFSETOF_PS2(EffectManagerRW3, m_blur, 0x38);
CHECK_SIZEOF_PS2(EffectManagerRW3, 0x4C);

} // namespace RW3
} // namespace Effect

#endif
