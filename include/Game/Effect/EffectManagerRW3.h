#ifndef GAME_EFFECT_EFFECTMANAGERRW3_H
#define GAME_EFFECT_EFFECTMANAGERRW3_H

#include "Game/Effect/EffectManager.h"
#include "layout_check.h"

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
 * release calls an operator delete of the class (0x3125B0) for its nodes. */
struct PTankCacheNode {
    static void operator delete(void *block) {
        System::EffectSystem::GetInstance()->Free(block);
    }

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

    /* Inferred name. RC1 has this function at 0x8042CFD8 and calls it in the constructors of Glare
     * and VolumeShadow. */
    RwRaster *GetAuxRaster() const {
        return m_auxRaster;
    }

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
    /* 0x38 */ RwRaster *m_auxRaster;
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
/* Extent inferred from the final pointer at 0x50 and the derived manager's field at 0x54. */
CHECK_SIZEOF_GC(EffectManagerRW3, 0x54);

} // namespace RW3
} // namespace Effect

#endif
