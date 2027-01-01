/* Effect::PJS::EffectManagerPJS::CreateElement and the seven PJS effect element classes
 * (file name inferred from EffectManagerPJS). */
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Effect/EffectArrangerUSA.h"
#include "Game/Effect/EffectGlobalParamUSA.h"
#include "Game/Effect/EffectLaunchInfoUSA.h"
#include "Game/Effect/EffectLensFlareRW3.h"
#include "Game/Effect/EffectLocusRW3.h"
#include "Game/Effect/EffectLocusUSA.h"
#include "Game/Effect/EffectObjectPJS.h"
#include "Game/Effect/EffectParticle3DPJS.h"
#include "Game/Effect/EffectParticleRW3.h"
#include "Game/Effect/EffectParticleUSA.h"
#include "Game/Effect/EffectRayRW3.h"
#include "Game/Effect/EffectRayUSA.h"
#include "Game/Effect/EffectShimmerUSA.h"
#include "Game/Effect/EffectFileData.h"
#include "layout_check.h"

namespace Effect {
namespace PJS {

class EffectParticlePJS : public SonicteamUSA::System::Effect::EffectParticleUSA {
  public:
    EffectParticlePJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                      System::EffectManager *manager)
        : EffectParticleUSA(definition, info, manager) {}
    virtual ~EffectParticlePJS() {}
};
CHECK_SIZEOF_GC(EffectParticlePJS, 0x14C);

class EffectArrangerPJS : public SonicteamUSA::System::Effect::EffectArrangerUSA {
  public:
    EffectArrangerPJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                      System::EffectManager *manager)
        : EffectArrangerUSA(definition, info, manager) {}
    virtual ~EffectArrangerPJS() {}
};
CHECK_SIZEOF_GC(EffectArrangerPJS, 0x11C);

class EffectRayPJS : public SonicteamUSA::System::Effect::EffectRayUSA {
  public:
    EffectRayPJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                 System::EffectManager *manager)
        : EffectRayUSA(definition, info, manager) {}
    virtual ~EffectRayPJS() {}
};
CHECK_SIZEOF_GC(EffectRayPJS, 0x13C);

class EffectLocusPJS : public SonicteamUSA::System::Effect::EffectLocusUSA {
  public:
    EffectLocusPJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                   System::EffectManager *manager)
        : EffectLocusUSA(definition, info, manager) {}
    virtual ~EffectLocusPJS() {}
};
CHECK_SIZEOF_GC(EffectLocusPJS, 0x180);

class EffectGlobalParamPJS : public SonicteamUSA::System::Effect::EffectGlobalParamUSA {
  public:
    EffectGlobalParamPJS(System::EffectElementDefinition *definition,
                         System::EffectLaunchInfo *info, System::EffectManager *manager)
        : EffectGlobalParamUSA(definition, info, manager) {}
    virtual ~EffectGlobalParamPJS() {}
};
CHECK_SIZEOF_GC(EffectGlobalParamPJS, 0x20C);

class EffectLensFlarePJS : public RW3::EffectLensFlareRW3 {
  public:
    EffectLensFlarePJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                       System::EffectManager *manager)
        : EffectLensFlareRW3(definition, info, manager) {}
    virtual ~EffectLensFlarePJS() {}
};
CHECK_SIZEOF_GC(EffectLensFlarePJS, 0x128);

class EffectShimmerPJS : public SonicteamUSA::System::Effect::EffectShimmerUSA {
  public:
    EffectShimmerPJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                     System::EffectManager *manager)
        : EffectShimmerUSA(definition, info, manager) {}
    virtual ~EffectShimmerPJS() {}
};
CHECK_SIZEOF_GC(EffectShimmerPJS, 0x1D8);

/* Original preconditions: when info casts to EffectLaunchInfoUSA *, definition must be non-null
 * and its dynamic type must match its type tag (EffectParticleDefinition through
 * EffectShimmerDefinition for EFFECT_ELEMENT_PARTICLE through EFFECT_ELEMENT_SHIMMER); each new
 * expression returns 0 on allocation failure. Other tags and non-EffectLaunchInfoUSA calls forward
 * to EffectManagerUSA::CreateElement. */
System::EffectElement *EffectManagerPJS::CreateElement(System::EffectElementDefinition *definition,
                                                       System::EffectLaunchInfo *info) {
    SonicteamUSA::System::Effect::EffectLaunchInfoUSA *usaInfo =
        dynamic_cast<SonicteamUSA::System::Effect::EffectLaunchInfoUSA *>(info);
    if (usaInfo) {
        switch (definition->type) {
        case System::EFFECT_ELEMENT_PARTICLE:
            return new EffectParticlePJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_ARRANGER:
            return new EffectArrangerPJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_OBJECT:
            return new EffectObjectPJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_PARTICLE_3D:
            return new EffectParticle3DPJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_RAY:
            return new EffectRayPJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_LOCUS:
            return new EffectLocusPJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_GLOBAL_PARAM:
            return new EffectGlobalParamPJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_LENS_FLARE:
            return new EffectLensFlarePJS(definition, usaInfo, this);
        case System::EFFECT_ELEMENT_SHIMMER:
            return new EffectShimmerPJS(definition, usaInfo, this);
        }
    }
    return SonicteamUSA::System::Effect::EffectManagerUSA::CreateElement(definition, info);
}

} // namespace PJS
} // namespace Effect
