/* RW3 particle methods; class identities come from RTTI (file name inferred from
 * EffectParticleRW3). */
#include "Game/Effect/EffectParticleRW3.h"
#include "Game/Effect/EffectParticle3DRW3.h"
#include "Game/Effect/EffectCommandExec.h"
#include "Game/Effect/EffectLaunchInfoRW3.h"
#include "Game/Effect/EffectManagerRW3.h"
#include "Game/Effect/EffectFileData.h"
#include "Game/Math/SharedConstants.h"
#include "rw/rpptank.h"
/* Matching workaround: <cmath> is included as in EffectRayRW3.cpp. The constructor of
 * EffectParticle3DRW3 addresses each of its .rodata constants separately. */
#include <cmath>
#include <cstdint>

namespace Effect {
namespace RW3 {

EffectParticleRW3::EffectParticleRW3(System::EffectElementDefinition *definition,
                                     System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectParticle(definition, info, manager), m_atomic(0), m_frame(0), m_world(0) {
    m_size -= sizeof(System::EffectParticle);
    m_size += sizeof(EffectParticleRW3);
    if (!IsActive()) {
        return;
    }
    RwUInt32 dataFlags = rpPTANKDFLAGPOSITION | rpPTANKDFLAGCOLOR | rpPTANKDFLAGSIZE |
                         rpPTANKDFLAG2DROTATE | rpPTANKDFLAGVTX2TEXCOORDS;
#ifdef PLATFORM_PS2
    /* Platform flag 2 enables double-buffered PTank frames on PlayStation 2
     * (SLUS_212.61 0x5C7D44). */
    RwUInt32 platformFlags = 2;
#else
    RwUInt32 platformFlags = 0;
#endif
    m_atomic = static_cast<EffectManagerRW3 *>(m_manager)->AcquirePTank(m_maxCount);
    if (!m_atomic) {
        m_atomic = RpPTankAtomicCreate(m_maxCount, dataFlags, platformFlags);
    }
    if (!m_atomic) {
        Deactivate();
        return;
    }
    m_frame = RwFrameCreate();
    if (!m_frame) {
        Deactivate();
        return;
    }
    RpAtomicSetFrame(m_atomic, m_frame);
    RpPTankAtomicSetActiveParticlesCount(m_atomic, 0);
    const System::EffectParticleDefinition *data =
        static_cast<const System::EffectParticleDefinition *>(definition);
    RpPTankAtomicSetVertexAlpha(m_atomic, TRUE);
    switch (data->blendMode) {
    case System::EFFECT_BLEND_NORMAL:
        if ((m_definitionFlags & System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            RpPTankAtomicSetBlendModes(m_atomic, rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
        } else {
            RpPTankAtomicSetBlendModes(m_atomic, rwBLENDONE, rwBLENDZERO);
        }
        break;
    case System::EFFECT_BLEND_ADD:
        if ((m_definitionFlags & System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            RpPTankAtomicSetBlendModes(m_atomic, rwBLENDSRCALPHA, rwBLENDONE);
        } else {
            RpPTankAtomicSetBlendModes(m_atomic, rwBLENDONE, rwBLENDONE);
        }
        break;
    case System::EFFECT_BLEND_SUB:
#ifdef PLATFORM_PS2
        /* Store GS ALPHA_2 value 0x81 in the tank's platform data for alpha-weighted subtract
         * blending: (Cd - Cs) * As + 0 (SLUS_212.61 0x5C7F80..0x5C7F84). */
        RpPTankAtomicSkyRenderStateSet(m_atomic, 1, reinterpret_cast<void *>(std::uintptr_t(0x81)));
#else
        /* The tank keeps its blend modes (EffectParticleUSA picks RENDER_GROUP_SUB for it). */
#endif
        break;
    case System::EFFECT_BLEND_MULTIPLY:
        RpPTankAtomicSetBlendModes(m_atomic, rwBLENDDESTCOLOR, rwBLENDZERO);
        break;
    }
    if ((m_definitionFlags & System::EFFECT_DEF_USE_TEXTURE) != 0 && data->texture) {
        EffectLaunchInfoRW3 *rwInfo = dynamic_cast<EffectLaunchInfoRW3 *>(info);
        if (rwInfo && rwInfo->m_dictionary) {
            RwTexture *texture =
                RwTexDictionaryFindNamedTexture(rwInfo->m_dictionary, data->texture->name);
            if (texture) {
                RpPTankAtomicSetTexture(m_atomic, texture);
            }
        }
    }
    RpPTankLockStruct position;
    RpPTankLockStruct color;
    RpPTankLockStruct size;
    RpPTankLockStruct rotation;
    RpPTankLockStruct texCoords;
    RpPTankAtomicLock(m_atomic, &position, rpPTANKDFLAGPOSITION, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &color, rpPTANKDFLAGCOLOR, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &size, rpPTANKDFLAGSIZE, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &rotation, rpPTANKDFLAG2DROTATE, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &texCoords, rpPTANKDFLAGVTX2TEXCOORDS, rpPTANKLOCKWRITE);
    if (!position.data || !color.data || !size.data || !rotation.data || !texCoords.data) {
        Deactivate();
    }
    RpPTankAtomicUnlock(m_atomic);
}

EffectParticleRW3::~EffectParticleRW3() {
    if (m_atomic) {
        RpWorld *world = RpAtomicGetWorld(m_atomic);
        if (world) {
            RpWorldRemoveAtomic(world, m_atomic);
        }
        RpAtomicSetFrame(m_atomic, 0);
        RpPTankAtomicSetActiveParticlesCount(m_atomic, 0);
        RpPTankAtomicSetTexture(m_atomic, 0);
        static_cast<EffectManagerRW3 *>(m_manager)->ReleasePTank(m_atomic, m_maxCount);
    }
    if (m_frame) {
        RwFrameDestroy(m_frame);
    }
}

void EffectParticleRW3::Update(float deltaTime) {
    System::EffectParticle::Update(deltaTime);
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if (m_count == 0) {
        return;
    }
    if (m_frame) {
        RwMatrix *matrix = &m_frame->modelling;
        matrix->right.x = m_baseTransform.m00;
        matrix->right.y = m_baseTransform.m10;
        matrix->right.z = m_baseTransform.m20;
        matrix->up.x = m_baseTransform.m01;
        matrix->up.y = m_baseTransform.m11;
        matrix->up.z = m_baseTransform.m21;
        matrix->at.x = m_baseTransform.m02;
        matrix->at.y = m_baseTransform.m12;
        matrix->at.z = m_baseTransform.m22;
        matrix->pos.x = m_baseTransform.m03;
        matrix->pos.y = m_baseTransform.m13;
        matrix->pos.z = m_baseTransform.m23;
        RwFrameUpdateObjects(m_frame);
    }
}

void EffectParticleRW3::Render() {
    if (!IsActive()) {
        return;
    }
    if (IsHidden()) {
        return;
    }
    if (m_count == 0) {
        return;
    }
#ifdef PLATFORM_PS2
    /* Swap to the next double-buffered PTank frame and wait for it (SLUS_212.61 0x5C7710). */
    RpPTankAtomicSkySwapFrames(m_atomic);
    while (!RpPTankAtomicSkyIsFrameAvailable(m_atomic)) {
    }
#endif
    RpPTankLockStruct position;
    RpPTankLockStruct color;
    RpPTankLockStruct size;
    RpPTankLockStruct rotation;
    RpPTankLockStruct texCoords;
    RpPTankAtomicLock(m_atomic, &position, rpPTANKDFLAGPOSITION, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &color, rpPTANKDFLAGCOLOR, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &size, rpPTANKDFLAGSIZE, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &rotation, rpPTANKDFLAG2DROTATE, rpPTANKLOCKWRITE);
    RpPTankAtomicLock(m_atomic, &texCoords, rpPTANKDFLAGVTX2TEXCOORDS, rpPTANKLOCKWRITE);

    RwV3d *outputPosition;
    System::EffectParticleExecUnit *particle = m_head;
    if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) != 0) {
        Vector3 transformed;
        while (particle) {
            transformed = m_transform * particle->m_position;
            outputPosition = reinterpret_cast<RwV3d *>(position.data);
            position.data += position.stride;
            outputPosition->x = transformed.x;
            outputPosition->y = transformed.y;
            outputPosition->z = transformed.z;
            particle = particle->m_next;
        }
    } else {
        while (particle) {
            outputPosition = reinterpret_cast<RwV3d *>(position.data);
            position.data += position.stride;
            outputPosition->x = particle->m_position.x;
            outputPosition->y = particle->m_position.y;
            outputPosition->z = particle->m_position.z;
            particle = particle->m_next;
        }
    }
    particle = m_head;
    while (particle) {
        RwRGBA *outputColor = reinterpret_cast<RwRGBA *>(color.data);
        color.data += color.stride;
        outputColor->red = (particle->m_color[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF;
        outputColor->green = (particle->m_color[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF;
        outputColor->blue = (particle->m_color[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF;
        outputColor->alpha = (particle->m_color[3] >> System::MATERIAL_FRACTION_BITS) & 0xFF;
        RwV2d *outputSize = reinterpret_cast<RwV2d *>(size.data);
        size.data += size.stride;
        outputSize->x = particle->m_scale.x;
        outputSize->y = particle->m_scale.y;
        float *outputRotation = reinterpret_cast<float *>(rotation.data);
        rotation.data += rotation.stride;
        while (particle->m_rotation.z > g_pi || particle->m_rotation.z < -g_pi) {
            if (particle->m_rotation.z < 0.0f) {
                particle->m_rotation.z += 2.0f * g_pi;
            } else {
                particle->m_rotation.z -= 2.0f * g_pi;
            }
        }
        *outputRotation = particle->m_rotation.z;
        RwTexCoords *outputTexCoords = reinterpret_cast<RwTexCoords *>(texCoords.data);
        texCoords.data += texCoords.stride;
        outputTexCoords[0].u = particle->m_uvLower.x;
        outputTexCoords[0].v = particle->m_uvLower.y;
        outputTexCoords[1].u = particle->m_uvUpper.x;
        outputTexCoords[1].v = particle->m_uvUpper.y;
        particle = particle->m_next;
    }
    RpPTankAtomicUnlock(m_atomic);
    RpPTankAtomicSetActiveParticlesCount(m_atomic, m_count);
    if (!m_world) {
        RwBool fog;
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
        if ((m_definitionFlags & System::EFFECT_DEF_DISABLE_FOG) != 0) {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        } else {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        }
        m_atomic->renderCallBack(m_atomic);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
    }
}

EffectParticle3DRW3::EffectParticle3DRW3(System::EffectElementDefinition *definition,
                                         System::EffectLaunchInfo *info,
                                         System::EffectManager *manager)
    : System::EffectParticle(definition, info, manager), m_particles(0), m_clump(0), m_texture(0),
      m_world(0) {
    m_size -= sizeof(System::EffectParticle);
    m_size += sizeof(EffectParticle3DRW3);
    if (!IsActive()) {
        return;
    }
    m_particles = new EffectParticle3DRW3Data[m_maxCount];
    if (!m_particles) {
        Deactivate();
        return;
    }
    for (int i = 0; i < m_maxCount; i++) {
        m_particles[i].clump = 0;
        m_particles[i].inWorld = false;
    }
    m_corners[0] = Vector3(-0.5f, -0.5f, 0.0f);
    m_corners[1] = Vector3(-0.5f, 0.5f, 0.0f);
    m_corners[2] = Vector3(0.5f, -0.5f, 0.0f);
    m_corners[3] = Vector3(0.5f, 0.5f, 0.0f);
    m_size += sizeof(EffectParticle3DRW3Data) * m_maxCount;
}

EffectParticle3DRW3::~EffectParticle3DRW3() {
    if (m_particles) {
        for (int i = 0; i < m_maxCount; i++) {
            if (m_particles[i].clump) {
                RpWorld *world = RpClumpGetWorld(m_particles[i].clump);
                if (world) {
                    RpWorldRemoveClump(world, m_particles[i].clump);
                }
                RpClumpDestroy(m_particles[i].clump);
            }
        }
        delete[] m_particles;
        m_particles = 0;
    }
}

void EffectParticle3DRW3::Update(float deltaTime) {
    System::EffectParticle::Update(deltaTime);
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if (m_clump) {
        System::EffectParticleExecUnit *particle = m_head;
        for (int i = 0; i < m_maxCount; i++) {
            if (!particle) {
                break;
            }
            if (!m_particles[i].clump) {
                m_particles[i].clump = RpClumpClone(m_clump);
            }
            Matrix34 transform(g_identityMatrix);
            transform.Translate(particle->m_position);
            transform.RotateZ(particle->m_rotation.z);
            transform.RotateY(particle->m_rotation.y);
            transform.RotateX(particle->m_rotation.x);
            transform.Scale(particle->m_scale);
            if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) != 0) {
                transform = m_transform * transform;
            }
            RwFrame *frame = static_cast<RwFrame *>(m_particles[i].clump->object.parent);
            RwMatrix *matrix = &frame->modelling;
            matrix->right.x = transform.m00;
            matrix->right.y = transform.m10;
            matrix->right.z = transform.m20;
            matrix->up.x = transform.m01;
            matrix->up.y = transform.m11;
            matrix->up.z = transform.m21;
            matrix->at.x = transform.m02;
            matrix->at.y = transform.m12;
            matrix->at.z = transform.m22;
            matrix->pos.x = transform.m03;
            matrix->pos.y = transform.m13;
            matrix->pos.z = transform.m23;
            matrix->flags &= ~(rwMATRIXTYPEORTHONORMAL | rwMATRIXINTERNALIDENTITY);
            RwFrameUpdateObjects(frame);
            particle = particle->m_next;
        }
    } else {
        System::EffectParticleExecUnit *particle = m_head;
        for (int i = 0; i < m_maxCount; i++) {
            if (!particle) {
                break;
            }
            Matrix34 transform(g_identityMatrix);
            transform.Translate(particle->m_position);
            transform.RotateZ(particle->m_rotation.z);
            transform.RotateY(particle->m_rotation.y);
            transform.RotateX(particle->m_rotation.x);
            transform.Scale(particle->m_scale);
            if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) != 0) {
                transform = m_transform * transform;
            }
            Vector3 position;
            for (int corner = 0; corner < 4; corner++) {
                position = transform * m_corners[corner];
                RwIm3DVertexSetPos(&m_particles[i].vertices[corner], position.x, position.y,
                                   position.z);
                RwIm3DVertexSetRGBA(&m_particles[i].vertices[corner],
                                    (particle->m_color[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF,
                                    (particle->m_color[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF,
                                    (particle->m_color[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF,
                                    (particle->m_color[3] >> System::MATERIAL_FRACTION_BITS) &
                                        0xFF);
                m_particles[i].vertices[corner].u =
                    corner / 2 != 0 ? particle->m_uvLower.x : particle->m_uvUpper.x;
                m_particles[i].vertices[corner].v =
                    corner % 2 != 0 ? particle->m_uvLower.y : particle->m_uvUpper.y;
            }
            particle = particle->m_next;
        }
    }
}

void EffectParticle3DRW3::Render() {
    if (!IsActive() || IsHidden()) {
        if (m_world) {
            for (int i = 0; i < m_maxCount; i++) {
                if (m_particles[i].clump && m_particles[i].inWorld) {
                    RpWorld *world = RpClumpGetWorld(m_particles[i].clump);
                    if (world) {
                        RpWorldRemoveClump(world, m_particles[i].clump);
                    }
                    m_particles[i].inWorld = false;
                }
            }
        }
        return;
    }
    if (m_clump) {
        System::EffectParticleExecUnit *particle = m_head;
        for (int i = 0; i < m_maxCount; i++) {
            if (particle) {
                if (m_world) {
                    if (!m_particles[i].inWorld) {
                        RpWorldAddClump(m_world, m_particles[i].clump);
                        m_particles[i].inWorld = true;
                    }
                } else {
                    RpClumpRender(m_particles[i].clump);
                }
                particle = particle->m_next;
            } else if (m_particles[i].inWorld) {
                RpWorld *world = RpClumpGetWorld(m_particles[i].clump);
                if (world) {
                    RpWorldRemoveClump(world, m_particles[i].clump);
                }
                m_particles[i].inWorld = false;
            }
        }
    } else {
        RwInt32 cullMode;
        RwBool vertexAlpha;
        RwBool fog;
        RwRaster *raster;
        RwInt32 filter;
        RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
        RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
        RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);
        RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERLINEAR)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        if ((m_definitionFlags & System::EFFECT_DEF_DISABLE_FOG) != 0) {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        } else {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        }
        if (m_texture) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_texture->raster);
        } else {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
        }
        System::EffectParticleExecUnit *particle = m_head;
        for (int i = 0; i < m_maxCount; i++) {
            if (!particle) {
                break;
            }
            if (RwIm3DTransform(m_particles[i].vertices, 4, 0,
                                rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
                RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
            }
            particle = particle->m_next;
        }
        RwIm3DEnd();
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
        RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(filter)));
    }
}

} // namespace RW3
} // namespace Effect
