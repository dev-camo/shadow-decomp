/* EffectManagerRW3 methods; class identity comes from RTTI, original filename unknown. */
#include "Game/EffectManagerRW3.h"
#include "Game/EffectArrangerRW3.h"
#include "Game/EffectGlobalParamRW3.h"
#include "Game/EffectLaunchInfoRW3.h"
#include "Game/EffectLensFlareRW3.h"
#include "Game/EffectObjectRW3.h"
#include "Game/EffectParticle3DRW3.h"
#include "Game/EffectParticleRW3.h"
#include "Game/EffectRayRW3.h"
#include "Game/EffectShimmerRW3.h"
#include "Game/EffectSystemRW3.h"
#include "Game/UnkEffectFileData.h"
#include "rw/rpptank.h"

namespace Effect {
namespace RW3 {

EffectManagerRW3::EffectManagerRW3() : m_ptankCache(0), m_ptankCacheCount(0), m_screenRaster(0) {}

EffectManagerRW3::~EffectManagerRW3() {
    if (m_screenRaster != 0) {
        RwRasterDestroy(m_screenRaster);
        m_screenRaster = 0;
    }
}

System::EffectElement *EffectManagerRW3::CreateElement(System::UnkEffectElementData *definition,
                                                       System::EffectLaunchInfo *info) {
    EffectLaunchInfoRW3 *rwInfo = dynamic_cast<EffectLaunchInfoRW3 *>(info);
    if (rwInfo != 0) {
        switch (definition->type) {
        case System::EFFECT_ELEMENT_PARTICLE:
            return new EffectParticleRW3(static_cast<System::UnkEffectElementData2 *>(definition),
                                         rwInfo, this);
        case System::EFFECT_ELEMENT_ARRANGER:
            return new EffectArrangerRW3(static_cast<System::UnkEffectElementData3 *>(definition),
                                         rwInfo, this);
        case System::EFFECT_ELEMENT_OBJECT:
            return new EffectObjectRW3(static_cast<System::UnkEffectElementData4 *>(definition),
                                       rwInfo, this);
        case System::EFFECT_ELEMENT_PARTICLE_3D:
            return new EffectParticle3DRW3(static_cast<System::UnkEffectElementData5 *>(definition),
                                           rwInfo, this);
        case System::EFFECT_ELEMENT_RAY:
            return new EffectRayRW3(static_cast<System::UnkEffectElementData6 *>(definition),
                                    rwInfo, this);
        case System::EFFECT_ELEMENT_GLOBAL_PARAM:
            return new EffectGlobalParamRW3(
                static_cast<System::UnkEffectElementData8 *>(definition), rwInfo, this);
        case System::EFFECT_ELEMENT_LENS_FLARE:
            return new EffectLensFlareRW3(static_cast<System::UnkEffectElementData9 *>(definition),
                                          rwInfo, this);
        case System::EFFECT_ELEMENT_SHIMMER:
            return new EffectShimmerRW3(static_cast<System::UnkEffectElementData10 *>(definition),
                                        rwInfo, this);
        }
    }
    return System::EffectManager::CreateElement(definition, info);
}

void EffectManagerRW3::CreateScreenRasters() {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (system != 0) {
        RwCamera *camera = system->GetCamera();
        if (camera != 0) {
            int width = camera->frameBuffer->width;
            int height = camera->frameBuffer->height;
            RwRect rect = {0, 0, width, height};
            m_screenRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
            RwRasterSubRaster(
                m_screenRaster,
                RwRasterCreate(width, height, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
                &rect);
            m_auxRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
            RwRasterSubRaster(
                m_auxRaster,
                RwRasterCreate(width, height, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
                &rect);
        }
    }
}

void EffectManagerRW3::DestroyScreenRasters() {
    if (m_screenRaster != 0) {
        RwRasterDestroy(m_screenRaster->parent);
        RwRasterDestroy(m_screenRaster);
        m_screenRaster = 0;
    }
    if (m_auxRaster != 0) {
        RwRasterDestroy(m_auxRaster->parent);
        RwRasterDestroy(m_auxRaster);
        m_auxRaster = 0;
    }
}

RpAtomic *EffectManagerRW3::AcquirePTank(int count) {
    if (m_ptankCache == 0) {
        return 0;
    }
    PTankCacheNode *previous = 0;
    PTankCacheNode *node = m_ptankCache;
    while (node != 0) {
        if (node->count == count) {
            RpAtomic *atomic = node->atomic;
            if (previous != 0) {
                previous->next = node->next;
            } else {
                m_ptankCache = node->next;
            }
            System::EffectSystem::GetInstance()->Free(node);
            --m_ptankCacheCount;
            return atomic;
        }
        previous = node;
        node = node->next;
    }
    return 0;
}

void EffectManagerRW3::ReleasePTank(RpAtomic *atomic, int count) {
    RpPTankAtomicDestroy(atomic);
}

void EffectManagerRW3::UpdatePTankCache() {
    PTankCacheNode *node = m_ptankCache;
    PTankCacheNode *next;
    PTankCacheNode *previous = 0;
    for (; node != 0; node = next) {
        next = node->next;
        if (node->ttl == 0) {
            if (node->atomic != 0) {
                RpPTankAtomicDestroy(node->atomic);
            }
            if (previous != 0) {
                previous->next = next;
            } else {
                m_ptankCache = next;
            }
            --m_ptankCacheCount;
            System::EffectSystem::GetInstance()->Free(node);
        } else {
            --node->ttl;
            previous = node;
        }
    }
}

void EffectManagerRW3::ClearPTankCache() {
    PTankCacheNode *node = m_ptankCache;
    while (node != 0) {
        PTankCacheNode *next = node->next;
        if (node->atomic != 0) {
            RpPTankAtomicDestroy(node->atomic);
        }
        --m_ptankCacheCount;
        System::EffectSystem::GetInstance()->Free(node);
        node = next;
    }
    m_ptankCache = 0;
}

} // namespace RW3
} // namespace Effect
