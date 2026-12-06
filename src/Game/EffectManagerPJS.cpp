/* Effect::PJS::EffectManagerPJS::CreateElement and the seven PJS effect element classes
 * (file name inferred from EffectManagerPJS). */
#include "Game/EffectManagerPJS.h"
#include "Game/EffectArrangerRW3.h"
#include "Game/EffectGlobalParamRW3.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/EffectLensFlareRW3.h"
#include "Game/EffectLocusRW3.h"
#include "Game/EffectObjectPJS.h"
#include "Game/EffectParticle3DPJS.h"
#include "Game/EffectParticleRW3.h"
#include "Game/EffectRayRW3.h"
#include "Game/EffectShimmerRW3.h"
#include "Game/UnkEffectFileData.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Class and base names come from RTTI. Only the virtual overrides and total object sizes observed
 * from EffectManagerPJS::CreateElement and the vtables are represented; derived members are not
 * mapped here. */
class EffectParticleUSA : public ::Effect::RW3::EffectParticleRW3 {
  public:
    EffectParticleUSA(::Effect::System::UnkEffectElementData2 *definition,
                      ::Effect::System::EffectLaunchInfo *info,
                      ::Effect::System::EffectManager *manager);
    virtual ~EffectParticleUSA();
    virtual void Update(float dt);

    /* 0x148 */ u8 field_0x148[0x14C - 0x148];
};
CHECK_SIZEOF(EffectParticleUSA, 0x14C);

class EffectArrangerUSA : public ::Effect::RW3::EffectArrangerRW3 {
  public:
    EffectArrangerUSA(::Effect::System::UnkEffectElementData3 *definition,
                      ::Effect::System::EffectLaunchInfo *info,
                      ::Effect::System::EffectManager *manager);
    virtual ~EffectArrangerUSA();
};
CHECK_SIZEOF(EffectArrangerUSA, 0x11C);

class EffectRayUSA : public ::Effect::RW3::EffectRayRW3 {
  public:
    EffectRayUSA(::Effect::System::UnkEffectElementData6 *definition,
                 ::Effect::System::EffectLaunchInfo *info,
                 ::Effect::System::EffectManager *manager);
    virtual ~EffectRayUSA();
    virtual void Update(float dt);

    /* 0x138 */ u8 field_0x138[0x13C - 0x138];
};
CHECK_SIZEOF(EffectRayUSA, 0x13C);

class EffectLocusUSA : public ::Effect::RW3::EffectLocusRW3 {
  public:
    EffectLocusUSA(::Effect::System::UnkEffectElementData7 *definition,
                   ::Effect::System::EffectLaunchInfo *info,
                   ::Effect::System::EffectManager *manager);
    virtual ~EffectLocusUSA() {}
    virtual void Update(float dt);

    /* 0x17C */ u8 field_0x17C[0x180 - 0x17C];
};
CHECK_SIZEOF(EffectLocusUSA, 0x180);

/* 0xC-byte record initialized by fn_8002893C in EffectGlobalParamUSA (placeholder name; original
 * type name unknown). */
struct UnkRecord_8002893C {
    /* 0x00 */ u8 field_0x0;
    /* 0x01 */ u8 field_0x1;
    /* 0x02 */ u8 field_0x2[2];
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u8 field_0x8;
    /* 0x09 */ u8 field_0x9;
    /* 0x0A */ u8 field_0xA;
    /* 0x0B */ u8 field_0xB;
};
CHECK_SIZEOF(UnkRecord_8002893C, 0xC);

class EffectGlobalParamUSA : public ::Effect::RW3::EffectGlobalParamRW3 {
  public:
    EffectGlobalParamUSA(::Effect::System::UnkEffectElementData8 *definition,
                         ::Effect::System::EffectLaunchInfo *info,
                         ::Effect::System::EffectManager *manager);
    virtual ~EffectGlobalParamUSA();
    virtual void Update(float dt);

    /* 0x1F4 */ UnkRecord_8002893C field_0x1F4;
    /* 0x200 */ UnkRecord_8002893C field_0x200;
};
CHECK_SIZEOF(EffectGlobalParamUSA, 0x20C);

class EffectShimmerUSA : public ::Effect::RW3::EffectShimmerRW3 {
  public:
    EffectShimmerUSA(::Effect::System::UnkEffectElementData10 *definition,
                     ::Effect::System::EffectLaunchInfo *info,
                     ::Effect::System::EffectManager *manager)
        : EffectShimmerRW3(definition, info, manager) {
        field_0x30 = 6;
    }
    virtual ~EffectShimmerUSA();
};
CHECK_SIZEOF(EffectShimmerUSA, 0x1D8);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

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
 * and its dynamic type must match its field_0x20 tag (UnkEffectElementData2 through
 * UnkEffectElementData10 for tags 2..10); each new expression returns 0 on allocation failure.
 * Other tags and non-EffectLaunchInfoUSA calls forward to EffectManagerUSA::CreateElement. */
System::EffectElement *EffectManagerPJS::CreateElement(System::UnkEffectElementData *definition,
                                                       System::EffectLaunchInfo *info) {
    SonicteamUSA::System::Effect::EffectLaunchInfoUSA *usaInfo =
        dynamic_cast<SonicteamUSA::System::Effect::EffectLaunchInfoUSA *>(info);
    if (usaInfo != 0) {
        switch (definition->field_0x20) {
        case 2:
            return new EffectParticlePJS(static_cast<System::UnkEffectElementData2 *>(definition),
                                         usaInfo, this);
        case 3:
            return new EffectArrangerPJS(static_cast<System::UnkEffectElementData3 *>(definition),
                                         usaInfo, this);
        case 4:
            return new EffectObjectPJS(static_cast<System::UnkEffectElementData4 *>(definition),
                                       usaInfo, this);
        case 5:
            return new EffectParticle3DPJS(static_cast<System::UnkEffectElementData5 *>(definition),
                                           usaInfo, this);
        case 6:
            return new EffectRayPJS(static_cast<System::UnkEffectElementData6 *>(definition),
                                    usaInfo, this);
        case 7:
            return new EffectLocusPJS(static_cast<System::UnkEffectElementData7 *>(definition),
                                      usaInfo, this);
        case 8:
            return new EffectGlobalParamPJS(
                static_cast<System::UnkEffectElementData8 *>(definition), usaInfo, this);
        case 9:
            return new EffectLensFlarePJS(static_cast<System::UnkEffectElementData9 *>(definition),
                                          usaInfo, this);
        case 10:
            return new EffectShimmerPJS(static_cast<System::UnkEffectElementData10 *>(definition),
                                        usaInfo, this);
        }
    }
    return SonicteamUSA::System::Effect::EffectManagerUSA::CreateElement(definition, info);
}

} // namespace PJS
} // namespace Effect
