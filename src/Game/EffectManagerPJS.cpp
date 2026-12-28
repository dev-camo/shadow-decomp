/* Effect::PJS::EffectManagerPJS::CreateElement and the seven PJS effect element classes
 * (file name inferred from EffectManagerPJS). */
#include "Game/EffectManagerPJS.h"
#include "Game/EffectArrangerUSA.h"
#include "Game/EffectGlobalParamUSA.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/EffectLensFlareRW3.h"
#include "Game/EffectLocusRW3.h"
#include "Game/EffectLocusUSA.h"
#include "Game/EffectObjectPJS.h"
#include "Game/EffectParticle3DPJS.h"
#include "Game/EffectParticleRW3.h"
#include "Game/EffectParticleUSA.h"
#include "Game/EffectRayRW3.h"
#include "Game/EffectRayUSA.h"
#include "Game/EffectShimmerUSA.h"
#include "Game/UnkEffectFileData.h"
#include "layout_check.h"

namespace Effect {
namespace PJS {

class EffectParticlePJS : public SonicteamUSA::System::Effect::EffectParticleUSA {
  public:
    EffectParticlePJS(System::UnkEffectElementData2 *definition, System::EffectLaunchInfo *info,
                      System::EffectManager *manager)
        : EffectParticleUSA(definition, info, manager) {}
    virtual ~EffectParticlePJS() {}
};
CHECK_SIZEOF(EffectParticlePJS, 0x14C);

class EffectArrangerPJS : public SonicteamUSA::System::Effect::EffectArrangerUSA {
  public:
    EffectArrangerPJS(System::UnkEffectElementData3 *definition, System::EffectLaunchInfo *info,
                      System::EffectManager *manager)
        : EffectArrangerUSA(definition, info, manager) {}
    virtual ~EffectArrangerPJS() {}
};
CHECK_SIZEOF(EffectArrangerPJS, 0x11C);

class EffectRayPJS : public SonicteamUSA::System::Effect::EffectRayUSA {
  public:
    EffectRayPJS(System::UnkEffectElementData6 *definition, System::EffectLaunchInfo *info,
                 System::EffectManager *manager)
        : EffectRayUSA(definition, info, manager) {}
    virtual ~EffectRayPJS() {}
};
CHECK_SIZEOF(EffectRayPJS, 0x13C);

class EffectLocusPJS : public SonicteamUSA::System::Effect::EffectLocusUSA {
  public:
    EffectLocusPJS(System::UnkEffectElementData7 *definition, System::EffectLaunchInfo *info,
                   System::EffectManager *manager)
        : EffectLocusUSA(definition, info, manager) {}
    virtual ~EffectLocusPJS() {}
};
CHECK_SIZEOF(EffectLocusPJS, 0x180);

class EffectGlobalParamPJS : public SonicteamUSA::System::Effect::EffectGlobalParamUSA {
  public:
    EffectGlobalParamPJS(System::UnkEffectElementData8 *definition, System::EffectLaunchInfo *info,
                         System::EffectManager *manager)
        : EffectGlobalParamUSA(definition, info, manager) {}
    virtual ~EffectGlobalParamPJS() {}
};
CHECK_SIZEOF(EffectGlobalParamPJS, 0x20C);

class EffectLensFlarePJS : public RW3::EffectLensFlareRW3 {
  public:
    EffectLensFlarePJS(System::UnkEffectElementData9 *definition, System::EffectLaunchInfo *info,
                       System::EffectManager *manager)
        : EffectLensFlareRW3(definition, info, manager) {}
    virtual ~EffectLensFlarePJS() {}
};
CHECK_SIZEOF(EffectLensFlarePJS, 0x128);

class EffectShimmerPJS : public SonicteamUSA::System::Effect::EffectShimmerUSA {
  public:
    EffectShimmerPJS(System::UnkEffectElementData10 *definition, System::EffectLaunchInfo *info,
                     System::EffectManager *manager)
        : EffectShimmerUSA(definition, info, manager) {}
    virtual ~EffectShimmerPJS() {}
};
CHECK_SIZEOF(EffectShimmerPJS, 0x1D8);

/* Original preconditions: when info casts to EffectLaunchInfoUSA *, definition must be non-null
 * and its dynamic type must match its type tag (UnkEffectElementData2 through
 * UnkEffectElementData10 for EFFECT_ELEMENT_PARTICLE through EFFECT_ELEMENT_SHIMMER); each new
 * expression returns 0 on allocation failure. Other tags and non-EffectLaunchInfoUSA calls forward
 * to EffectManagerUSA::CreateElement. */
System::EffectElement *EffectManagerPJS::CreateElement(System::UnkEffectElementData *definition,
                                                       System::EffectLaunchInfo *info) {
    SonicteamUSA::System::Effect::EffectLaunchInfoUSA *usaInfo =
        dynamic_cast<SonicteamUSA::System::Effect::EffectLaunchInfoUSA *>(info);
    if (usaInfo != 0) {
        switch (definition->type) {
        case System::EFFECT_ELEMENT_PARTICLE:
            return new EffectParticlePJS(static_cast<System::UnkEffectElementData2 *>(definition),
                                         usaInfo, this);
        case System::EFFECT_ELEMENT_ARRANGER:
            return new EffectArrangerPJS(static_cast<System::UnkEffectElementData3 *>(definition),
                                         usaInfo, this);
        case System::EFFECT_ELEMENT_OBJECT:
            return new EffectObjectPJS(static_cast<System::UnkEffectElementData4 *>(definition),
                                       usaInfo, this);
        case System::EFFECT_ELEMENT_PARTICLE_3D:
            return new EffectParticle3DPJS(static_cast<System::UnkEffectElementData5 *>(definition),
                                           usaInfo, this);
        case System::EFFECT_ELEMENT_RAY:
            return new EffectRayPJS(static_cast<System::UnkEffectElementData6 *>(definition),
                                    usaInfo, this);
        case System::EFFECT_ELEMENT_LOCUS:
            return new EffectLocusPJS(static_cast<System::UnkEffectElementData7 *>(definition),
                                      usaInfo, this);
        case System::EFFECT_ELEMENT_GLOBAL_PARAM:
            return new EffectGlobalParamPJS(
                static_cast<System::UnkEffectElementData8 *>(definition), usaInfo, this);
        case System::EFFECT_ELEMENT_LENS_FLARE:
            return new EffectLensFlarePJS(static_cast<System::UnkEffectElementData9 *>(definition),
                                          usaInfo, this);
        case System::EFFECT_ELEMENT_SHIMMER:
            return new EffectShimmerPJS(static_cast<System::UnkEffectElementData10 *>(definition),
                                        usaInfo, this);
        }
    }
    return SonicteamUSA::System::Effect::EffectManagerUSA::CreateElement(definition, info);
}

} // namespace PJS
} // namespace Effect
