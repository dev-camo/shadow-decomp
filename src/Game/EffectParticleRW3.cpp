/* RW3 particle methods; class identities come from RTTI (file name inferred from
 * EffectParticleRW3). */
#include "Game/EffectParticleRW3.h"
#include "Game/EffectParticle3DRW3.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectLaunchInfoRW3.h"
#include "Game/EffectManagerRW3.h"
#include "Game/EffectFileData.h"
#include "Game/SharedConstants.h"
#include "rw/rpptank.h"
/* Matching workaround: <cmath> is included as in EffectRayRW3.cpp. The constructor of
 * EffectParticle3DRW3 addresses each of its .rodata constants separately. */
#include <cmath>
#include <cstdint>

namespace Effect {
namespace RW3 {

EffectParticleRW3::EffectParticleRW3(System::EffectParticleDefinition *definition,
                                     System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectParticle(definition, info, manager), m_atomic(0), m_frame(0), field_0x144(0) {
    m_size -= sizeof(System::EffectParticle);
    m_size += sizeof(EffectParticleRW3);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    m_atomic = static_cast<EffectManagerRW3 *>(m_manager)->AcquirePTank(m_maxCount);
    if (m_atomic == 0) {
        m_atomic = RpPTankAtomicCreate(m_maxCount,
                                       rpPTANKDFLAGPOSITION | rpPTANKDFLAGCOLOR | rpPTANKDFLAGSIZE |
                                           rpPTANKDFLAG2DROTATE | rpPTANKDFLAGVTX2TEXCOORDS,
                                       0);
    }
    if (m_atomic == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    m_frame = RwFrameCreate();
    if (m_frame == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    RpAtomicSetFrame(m_atomic, m_frame);
    PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGACTPCOUNT;
    PTANKEXT(m_atomic)->actPCount = 0;
    PTANKEXT(m_atomic)->publicData.vertexAlphaBlend = TRUE;
    switch (definition->blendMode) {
    case System::EFFECT_BLEND_NORMAL:
        if ((m_definitionFlags & System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            PTANKEXT(m_atomic)->publicData.srcBlend = rwBLENDSRCALPHA;
            PTANKEXT(m_atomic)->publicData.dstBlend = rwBLENDINVSRCALPHA;
            PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGBLENDSTATE;
        } else {
            PTANKEXT(m_atomic)->publicData.srcBlend = rwBLENDONE;
            PTANKEXT(m_atomic)->publicData.dstBlend = rwBLENDZERO;
            PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGBLENDSTATE;
        }
        break;
    case System::EFFECT_BLEND_ADD:
        if ((m_definitionFlags & System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            PTANKEXT(m_atomic)->publicData.srcBlend = rwBLENDSRCALPHA;
            PTANKEXT(m_atomic)->publicData.dstBlend = rwBLENDONE;
            PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGBLENDSTATE;
        } else {
            PTANKEXT(m_atomic)->publicData.srcBlend = rwBLENDONE;
            PTANKEXT(m_atomic)->publicData.dstBlend = rwBLENDONE;
            PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGBLENDSTATE;
        }
        break;
    case System::EFFECT_BLEND_SUB:
        /* EFFECT_BLEND_SUB sets no PTank blend state here (EffectParticleUSA sets
         * m_renderGroup = RENDER_GROUP_SUB). */
        break;
    case System::EFFECT_BLEND_MULTIPLY:
        PTANKEXT(m_atomic)->publicData.srcBlend = rwBLENDDESTCOLOR;
        PTANKEXT(m_atomic)->publicData.dstBlend = rwBLENDZERO;
        PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGBLENDSTATE;
        break;
    }
    if ((m_definitionFlags & System::EFFECT_DEF_USE_TEXTURE) != 0 && definition->texture != 0) {
        EffectLaunchInfoRW3 *rwInfo = dynamic_cast<EffectLaunchInfoRW3 *>(info);
        if (rwInfo != 0 && rwInfo->m_dictionary != 0) {
            RwTexture *texture =
                RwTexDictionaryFindNamedTexture(rwInfo->m_dictionary, definition->texture->name);
            if (texture != 0) {
                RpMaterialSetTexture(m_atomic->geometry->matList.materials[0], texture);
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
    if (position.data == 0 || color.data == 0 || size.data == 0 || rotation.data == 0 ||
        texCoords.data == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
    }
    RpPTankAtomicUnlock(m_atomic);
}

EffectParticleRW3::~EffectParticleRW3() {
    if (m_atomic != 0) {
        RpWorld *world = RpAtomicGetWorld(m_atomic);
        if (world != 0) {
            RpWorldRemoveAtomic(world, m_atomic);
        }
        RpAtomicSetFrame(m_atomic, 0);
        PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGACTPCOUNT;
        PTANKEXT(m_atomic)->actPCount = 0;
        RpMaterialSetTexture(m_atomic->geometry->matList.materials[0], 0);
        static_cast<EffectManagerRW3 *>(m_manager)->ReleasePTank(m_atomic, m_maxCount);
    }
    if (m_frame != 0) {
        RwFrameDestroy(m_frame);
    }
}

void EffectParticleRW3::Update(float deltaTime) {
    System::EffectParticle::Update(deltaTime);
    if ((m_flags & System::ELEMENT_ACTIVE) != 0 && (m_flags & System::ELEMENT_PAUSED) == 0 &&
        m_count != 0) {
        if (m_frame != 0) {
            RwMatrix *matrix = &m_frame->modelling;
            matrix->right.x = m_baseTransform.values[0][0];
            matrix->right.y = m_baseTransform.values[1][0];
            matrix->right.z = m_baseTransform.values[2][0];
            matrix->up.x = m_baseTransform.values[0][1];
            matrix->up.y = m_baseTransform.values[1][1];
            matrix->up.z = m_baseTransform.values[2][1];
            matrix->at.x = m_baseTransform.values[0][2];
            matrix->at.y = m_baseTransform.values[1][2];
            matrix->at.z = m_baseTransform.values[2][2];
            matrix->pos.x = m_baseTransform.values[0][3];
            matrix->pos.y = m_baseTransform.values[1][3];
            matrix->pos.z = m_baseTransform.values[2][3];
            RwFrameUpdateObjects(m_frame);
        }
    }
}

void EffectParticleRW3::Render() {
    if ((m_flags & System::ELEMENT_ACTIVE) != 0 && (m_flags & System::ELEMENT_HIDDEN) == 0 &&
        m_count != 0) {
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

        System::EffectParticleExecUnit *particle = m_head;
        if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) != 0) {
            for (; particle != 0; particle = particle->m_next) {
                Vector3 transformed;
                transformed = m_transform * particle->m_position;
                RwV3d *output = reinterpret_cast<RwV3d *>(position.data);
                position.data += position.stride;
                output->x = transformed.x;
                output->y = transformed.y;
                output->z = transformed.z;
            }
        } else {
            for (; particle != 0; particle = particle->m_next) {
                RwV3d *output = reinterpret_cast<RwV3d *>(position.data);
                position.data += position.stride;
                output->x = particle->m_position.x;
                output->y = particle->m_position.y;
                output->z = particle->m_position.z;
            }
        }
        for (particle = m_head; particle != 0; particle = particle->m_next) {
            RwRGBA *outputColor = reinterpret_cast<RwRGBA *>(color.data);
            color.data += color.stride;
            outputColor->red =
                static_cast<unsigned int>(particle->m_color[0]) >> System::MATERIAL_FRACTION_BITS;
            outputColor->green =
                static_cast<unsigned int>(particle->m_color[1]) >> System::MATERIAL_FRACTION_BITS;
            outputColor->blue =
                static_cast<unsigned int>(particle->m_color[2]) >> System::MATERIAL_FRACTION_BITS;
            outputColor->alpha =
                static_cast<unsigned int>(particle->m_color[3]) >> System::MATERIAL_FRACTION_BITS;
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
        }
        RpPTankAtomicUnlock(m_atomic);
        PTANKEXT(m_atomic)->instFlags |= rpPTANKIFLAGACTPCOUNT;
        PTANKEXT(m_atomic)->actPCount = m_count;
        if (field_0x144 == 0) {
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
}

EffectParticle3DRW3::EffectParticle3DRW3(System::EffectParticle3DDefinition *definition,
                                         System::EffectLaunchInfo *info,
                                         System::EffectManager *manager)
    : System::EffectParticle(definition, info, manager), m_particles(0), m_clump(0), m_texture(0),
      m_world(0) {
    m_size -= sizeof(System::EffectParticle);
    m_size += sizeof(EffectParticle3DRW3);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    m_particles = new EffectParticle3DRW3Data[m_maxCount];
    if (m_particles == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    for (int i = 0; i < m_maxCount; i++) {
        m_particles[i].clump = 0;
        m_particles[i].inWorld = 0;
    }
    m_corners[0] = Vector3(-0.5f, -0.5f, 0.0f);
    m_corners[1] = Vector3(-0.5f, 0.5f, 0.0f);
    m_corners[2] = Vector3(0.5f, -0.5f, 0.0f);
    m_corners[3] = Vector3(0.5f, 0.5f, 0.0f);
    m_size += sizeof(EffectParticle3DRW3Data) * m_maxCount;
}

EffectParticle3DRW3::~EffectParticle3DRW3() {
    if (m_particles != 0) {
        for (int i = 0; i < m_maxCount; i++) {
            if (m_particles[i].clump != 0) {
                RpWorld *world = RpClumpGetWorld(m_particles[i].clump);
                if (world != 0) {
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
    if ((m_flags & System::ELEMENT_ACTIVE) != 0 && (m_flags & System::ELEMENT_PAUSED) == 0) {
        if (m_clump != 0) {
            System::EffectParticleExecUnit *particle = m_head;
            for (int i = 0; i < m_maxCount; i++) {
                if (particle == 0) {
                    return;
                }
                if (m_particles[i].clump == 0) {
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
                matrix->right.x = transform.values[0][0];
                matrix->right.y = transform.values[1][0];
                matrix->right.z = transform.values[2][0];
                matrix->up.x = transform.values[0][1];
                matrix->up.y = transform.values[1][1];
                matrix->up.z = transform.values[2][1];
                matrix->at.x = transform.values[0][2];
                matrix->at.y = transform.values[1][2];
                matrix->at.z = transform.values[2][2];
                matrix->pos.x = transform.values[0][3];
                matrix->pos.y = transform.values[1][3];
                matrix->pos.z = transform.values[2][3];
                matrix->flags &= ~(rwMATRIXTYPEORTHONORMAL | rwMATRIXINTERNALIDENTITY);
                RwFrameUpdateObjects(frame);
                particle = particle->m_next;
            }
        } else {
            System::EffectParticleExecUnit *particle = m_head;
            for (int i = 0; i < m_maxCount; i++) {
                if (particle == 0) {
                    return;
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
                for (int corner = 0; corner < 4; corner++) {
                    Vector3 position;
                    position = transform * m_corners[corner];
                    RwIm3DVertexSetPos(&m_particles[i].vertices[corner], position.x, position.y,
                                       position.z);
                    RwIm3DVertexSetRGBA(
                        &m_particles[i].vertices[corner],
                        (particle->m_color[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF,
                        (particle->m_color[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF,
                        (particle->m_color[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF,
                        (particle->m_color[3] >> System::MATERIAL_FRACTION_BITS) & 0xFF);
                    m_particles[i].vertices[corner].u =
                        corner / 2 != 0 ? particle->m_uvLower.x : particle->m_uvUpper.x;
                    m_particles[i].vertices[corner].v =
                        corner % 2 != 0 ? particle->m_uvLower.y : particle->m_uvUpper.y;
                }
                particle = particle->m_next;
            }
        }
    }
}

void EffectParticle3DRW3::Render() {
    if ((m_flags & System::ELEMENT_ACTIVE) == 0 || (m_flags & System::ELEMENT_HIDDEN) != 0) {
        if (m_world != 0) {
            for (int i = 0; i < m_maxCount; i++) {
                if (m_particles[i].clump != 0 && m_particles[i].inWorld != 0) {
                    RpWorld *world = RpClumpGetWorld(m_particles[i].clump);
                    if (world != 0) {
                        RpWorldRemoveClump(world, m_particles[i].clump);
                    }
                    m_particles[i].inWorld = 0;
                }
            }
        }
    } else if (m_clump != 0) {
        System::EffectParticleExecUnit *particle = m_head;
        for (int i = 0; i < m_maxCount; i++) {
            if (particle != 0) {
                if (m_world != 0) {
                    if (m_particles[i].inWorld == 0) {
                        RpWorldAddClump(m_world, m_particles[i].clump);
                        m_particles[i].inWorld = 1;
                    }
                } else {
                    RpClumpRender(m_particles[i].clump);
                }
                particle = particle->m_next;
            } else if (m_particles[i].inWorld != 0) {
                RpWorld *world = RpClumpGetWorld(m_particles[i].clump);
                if (world != 0) {
                    RpWorldRemoveClump(world, m_particles[i].clump);
                }
                m_particles[i].inWorld = 0;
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
        if (m_texture != 0) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_texture->raster);
        } else {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
        }
        System::EffectParticleExecUnit *particle = m_head;
        for (int i = 0; i < m_maxCount; i++) {
            if (particle == 0) {
                break;
            }
            if (RwIm3DTransform(m_particles[i].vertices, 4, 0,
                                rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0) {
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
