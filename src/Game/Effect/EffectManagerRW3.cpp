/* EffectManagerRW3 methods; class identity comes from RTTI, original filename unknown. */
#include "Game/Effect/EffectManagerRW3.h"
#include "Game/Effect/EffectArrangerRW3.h"
#include "Game/Effect/EffectGlobalParamRW3.h"
#include "Game/Effect/EffectLaunchInfoRW3.h"
#include "Game/Effect/EffectLensFlareRW3.h"
#include "Game/Effect/EffectObjectRW3.h"
#include "Game/Effect/EffectParticle3DRW3.h"
#include "Game/Effect/EffectParticleRW3.h"
#include "Game/Effect/EffectRayRW3.h"
#include "Game/Effect/EffectShimmerRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#include "Game/Effect/EffectFileData.h"
#include "rw/rpptank.h"

namespace Effect {
namespace RW3 {

EffectManagerRW3::EffectManagerRW3() : m_ptankCache(0), m_ptankCacheCount(0), m_screenRaster(0) {}

EffectManagerRW3::~EffectManagerRW3() {
    if (m_screenRaster) {
        RwRasterDestroy(m_screenRaster);
        m_screenRaster = 0;
    }
}

System::EffectElement *EffectManagerRW3::CreateElement(System::EffectElementDefinition *definition,
                                                       System::EffectLaunchInfo *info) {
    EffectLaunchInfoRW3 *rwInfo = dynamic_cast<EffectLaunchInfoRW3 *>(info);
    if (rwInfo) {
        switch (definition->type) {
        case System::EFFECT_ELEMENT_PARTICLE:
            return new EffectParticleRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_ARRANGER:
            return new EffectArrangerRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_OBJECT:
            return new EffectObjectRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_PARTICLE_3D:
            return new EffectParticle3DRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_RAY:
            return new EffectRayRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_GLOBAL_PARAM:
            return new EffectGlobalParamRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_LENS_FLARE:
            return new EffectLensFlareRW3(definition, rwInfo, this);
        case System::EFFECT_ELEMENT_SHIMMER:
            return new EffectShimmerRW3(definition, rwInfo, this);
        }
    }
    return System::EffectManager::CreateElement(definition, info);
}

void EffectManagerRW3::CreateScreenRasters() {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    int width = camera->frameBuffer->width;
    int height = camera->frameBuffer->height;
    RwRect rect = {0, 0, width, height};
    m_screenRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
    RwRasterSubRaster(
        m_screenRaster,
        RwRasterCreate(width, height, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888), &rect);
#ifndef PLATFORM_PS2
    m_auxRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
    RwRasterSubRaster(
        m_auxRaster,
        RwRasterCreate(width, height, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888), &rect);
#endif
}

void EffectManagerRW3::DestroyScreenRasters() {
    if (m_screenRaster) {
        RwRasterDestroy(m_screenRaster->parent);
        RwRasterDestroy(m_screenRaster);
        m_screenRaster = 0;
    }
#ifndef PLATFORM_PS2
    if (m_auxRaster) {
        RwRasterDestroy(m_auxRaster->parent);
        RwRasterDestroy(m_auxRaster);
        m_auxRaster = 0;
    }
#endif
}

RpAtomic *EffectManagerRW3::AcquirePTank(int count) {
    if (!m_ptankCache) {
        return 0;
    }
    PTankCacheNode *node = m_ptankCache;
    PTankCacheNode *previous = 0;
    while (node) {
        if (node->count == count) {
            RpAtomic *atomic = node->atomic;
            if (previous) {
                previous->next = node->next;
            } else {
                m_ptankCache = node->next;
            }
            delete node;
            --m_ptankCacheCount;
            return atomic;
        }
        previous = node;
        node = node->next;
    }
    return 0;
}

void EffectManagerRW3::ReleasePTank(RpAtomic *atomic, int count) {
#ifdef PLATFORM_PS2
    PTankCacheNode *node = new PTankCacheNode(atomic, count);
    ++m_ptankCacheCount;
    PTankCacheNode *tail = m_ptankCache;
    if (tail) {
        while (tail->next) {
            tail = tail->next;
        }
        tail->next = node;
    } else {
        m_ptankCache = node;
    }
#else
    RpPTankAtomicDestroy(atomic);
#endif
}

void EffectManagerRW3::UpdatePTankCache() {
    PTankCacheNode *node = m_ptankCache;
    PTankCacheNode *next;
    PTankCacheNode *previous = 0;
    while (node) {
        next = node->next;
        if (node->ttl == 0) {
            if (node->atomic) {
                RpPTankAtomicDestroy(node->atomic);
            }
            if (previous) {
                previous->next = next;
            } else {
                m_ptankCache = next;
            }
            --m_ptankCacheCount;
            delete node;
        } else {
            --node->ttl;
            previous = node;
        }
        node = next;
    }
}

void EffectManagerRW3::ClearPTankCache() {
    PTankCacheNode *node = m_ptankCache;
    while (node) {
        PTankCacheNode *next = node->next;
        if (node->atomic) {
            RpPTankAtomicDestroy(node->atomic);
        }
        --m_ptankCacheCount;
        delete node;
        node = next;
    }
    m_ptankCache = 0;
}

} // namespace RW3
} // namespace Effect
