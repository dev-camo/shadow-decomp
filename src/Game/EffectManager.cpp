/* The effect manager and the base class of the effects it holds. The class names come from RTTI,
 * the name of the file from the manager's class. One file defined both classes: the smart pointer
 * functions that the manager uses follow the functions of both (USA (GUPE8P) 0x80426070). */
#include "Game/EffectManager.h"
#include "Game/EffectLaunchInfo.h"
#include "Game/EffectFileData.h"
#include <cstring>

namespace Effect {
namespace System {

EffectElement::EffectElement(EffectElementDefinition *definition, EffectLaunchInfo *info,
                             EffectManager *manager)
    : m_loopDepth(0), m_stoppedLoopDepth(0), m_size(sizeof(EffectElement)), m_elapsed(0.0f),
      m_timeScale(1.0f), m_timeScaleSource(0), m_flags(ELEMENT_ACTIVE), m_manager(manager),
      m_renderGroup(RENDER_GROUP_OPAQ), m_definition(definition), m_matrixSource(0),
      m_translationSource(0), m_rotationSource(0) {
    m_transform = g_identityMatrix;
    m_baseTransform = g_identityMatrix;
    m_previousTranslation.Set(0.0f, 0.0f, 0.0f);
    m_translationVelocity.Set(0.0f, 0.0f, 0.0f);
    m_translation.Set(0.0f, 0.0f, 0.0f);
    m_rotation.Set(0.0f, 0.0f, 0.0f);
    m_scale.Set(1.0f, 1.0f, 1.0f);
    m_velocity.Set(0.0f, 0.0f, 0.0f);
}

EffectElement::~EffectElement() {
    m_updateNext.reset();
    m_updatePrev.reset();
    m_renderNext.reset();
    m_renderPrev.reset();
}

void EffectElement::SetBaseMatrix(const Matrix34 &matrix) {
    m_baseTransform = matrix;
}

void EffectElement::SetBasePosition(const Vector3 &position) {
    m_baseTransform.values[0][3] = position.x;
    m_baseTransform.values[1][3] = position.y;
    m_baseTransform.values[2][3] = position.z;
}

void EffectElement::SetBaseRotation(const Vector3 &rotation) {
    Matrix34 matrix;
    matrix = g_identityMatrix;
    Vector3 translation(m_baseTransform.values[0][3], m_baseTransform.values[1][3],
                        m_baseTransform.values[2][3]);
    matrix.RotateZ(rotation.z);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.values[0][3] = translation.x;
    matrix.values[1][3] = translation.y;
    matrix.values[2][3] = translation.z;
    m_baseTransform = matrix;
}

void EffectElement::UpdateTransform(float deltaTime) {
    if (m_matrixSource != 0) {
        SetBaseMatrix(*m_matrixSource);
    } else {
        if (m_translationSource != 0) {
            const Vector3 *translation = m_translationSource;
            m_baseTransform.values[0][3] = translation->x;
            m_baseTransform.values[1][3] = translation->y;
            m_baseTransform.values[2][3] = translation->z;
        }
        if (m_rotationSource != 0) {
            SetBaseRotation(*m_rotationSource);
        }
    }
    m_transform = m_baseTransform;
    m_translation += deltaTime * m_velocity;
    m_transform.Translate(m_translation);
    m_transform.RotateZ(m_rotation.z);
    m_transform.RotateY(m_rotation.y);
    m_transform.RotateX(m_rotation.x);
    m_transform.Scale(m_scale);
    Vector3 position(m_transform.values[0][3], m_transform.values[1][3], m_transform.values[2][3]);
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        Vector3 difference;
        difference = position - m_previousTranslation;
        m_translationVelocity = difference * (1.0f / deltaTime);
    }
    m_previousTranslation = position;
}

EffectManager::EffectManager() : m_hidden(false), m_paused(false), m_lastError(ERROR_NONE) {}

EffectManager::~EffectManager() {}

bool EffectManager::RelocateEffectFile(void *data) {
    if (data == 0) {
        return false;
    }
    EffectFileHeader *file = static_cast<EffectFileHeader *>(data);
    if (std::strncmp(file->signature, "EFFD", 4) != 0) {
        m_lastError = ERROR_BAD_SIGNATURE;
        return false;
    }
    if (file->version < 1) {
        m_lastError = ERROR_UNSUPPORTED_VERSION;
        return false;
    }
    if (file->relocated != 0) {
        return true;
    }
    std::uintptr_t base = reinterpret_cast<std::uintptr_t>(data);
    if (file->first != 0) {
        file->first = reinterpret_cast<EffectElementDefinition *>(
            reinterpret_cast<std::uintptr_t>(file->first) + base);
    }
    for (EffectElementDefinition *record = file->first; record != 0; record = record->next) {
        switch (record->type) {
        case EFFECT_ELEMENT_PARTICLE:
            RelocateParticle(static_cast<EffectParticleDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_ARRANGER:
            RelocateArranger(static_cast<EffectArrangerDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_OBJECT:
            RelocateObject(static_cast<EffectObjectDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_PARTICLE_3D:
            RelocateParticle3D(static_cast<EffectParticle3DDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_RAY:
            RelocateRay(static_cast<EffectRayDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_LOCUS:
            RelocateLocus(static_cast<EffectLocusDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_GLOBAL_PARAM:
            RelocateGlobalParam(static_cast<EffectGlobalParamDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_LENS_FLARE:
            RelocateLensFlare(static_cast<EffectLensFlareDefinition *>(record), base);
            break;
        case EFFECT_ELEMENT_SHIMMER:
            RelocateShimmer(static_cast<EffectShimmerDefinition *>(record), base);
            break;
        }
        if (record->next != 0) {
            record->next = reinterpret_cast<EffectElementDefinition *>(
                reinterpret_cast<std::uintptr_t>(record->next) + base);
        }
    }
    file->relocated = 1;
    return true;
}

/* The functions below add to each pointer in place, while RelocateEffectFile assigns first and
 * next. This is inferred from the PS2 release (SLUS-21261): it stores through the address of the
 * pointer here (0x005D3F28, 0x005D3F30), but directly for those two (0x005D3EE0, 0x005D4158). */
void EffectManager::RelocateParticle(EffectParticleDefinition *data, std::uintptr_t base) {
    if (data->particle.command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->particle.command) += base;
    }
    if (data->texture != 0) {
        reinterpret_cast<std::uintptr_t &>(data->texture) += base;
    }
    if (data->emitter.shape != 0) {
        reinterpret_cast<std::uintptr_t &>(data->emitter.shape) += base;
    }
    if (data->emitter.command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->emitter.command) += base;
    }
}

void EffectManager::RelocateArranger(EffectArrangerDefinition *data, std::uintptr_t base) {
    if (data->command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->command) += base;
    }
}

void EffectManager::RelocateObject(EffectObjectDefinition *data, std::uintptr_t base) {
    if (data->model != 0) {
        reinterpret_cast<std::uintptr_t &>(data->model) += base;
    }
    if (data->command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->command) += base;
    }
}

void EffectManager::RelocateParticle3D(EffectParticle3DDefinition *data, std::uintptr_t base) {
    if (data->particle.command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->particle.command) += base;
    }
    if (data->texture != 0) {
        reinterpret_cast<std::uintptr_t &>(data->texture) += base;
    }
    if (data->modelName != 0) {
        reinterpret_cast<std::uintptr_t &>(data->modelName) += base;
    }
    if (data->emitter.shape != 0) {
        reinterpret_cast<std::uintptr_t &>(data->emitter.shape) += base;
    }
    if (data->emitter.command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->emitter.command) += base;
    }
}

void EffectManager::RelocateRay(EffectRayDefinition *data, std::uintptr_t base) {
    if (data->command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->command) += base;
    }
    if (data->emitter.shape != 0) {
        reinterpret_cast<std::uintptr_t &>(data->emitter.shape) += base;
    }
    if (data->emitter.command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->emitter.command) += base;
    }
}

void EffectManager::RelocateLocus(EffectLocusDefinition *data, std::uintptr_t base) {
    if (data->command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->command) += base;
    }
    if (data->points != 0) {
        reinterpret_cast<std::uintptr_t &>(data->points) += base;
    }
}

void EffectManager::RelocateGlobalParam(EffectGlobalParamDefinition *data, std::uintptr_t base) {
    if (data->paramData != 0) {
        reinterpret_cast<std::uintptr_t &>(data->paramData) += base;
    }
}

void EffectManager::RelocateLensFlare(EffectLensFlareDefinition *data, std::uintptr_t base) {
    if (data->field_0x44 != 0) {
        reinterpret_cast<std::uintptr_t &>(data->field_0x44) += base;
    }
    if (data->field_0x48 != 0) {
        reinterpret_cast<std::uintptr_t &>(data->field_0x48) += base;
    }
    if (data->field_0x4C != 0) {
        reinterpret_cast<std::uintptr_t &>(data->field_0x4C) += base;
    }
}

void EffectManager::RelocateShimmer(EffectShimmerDefinition *data, std::uintptr_t base) {
    if (data->parameters != 0) {
        reinterpret_cast<std::uintptr_t &>(data->parameters) += base;
    }
    if (data->command != 0) {
        reinterpret_cast<std::uintptr_t &>(data->command) += base;
    }
}

EffectElement *EffectManager::CreateElement(EffectElementDefinition *definition,
                                            EffectLaunchInfo *info) {
    return 0;
}

boost::weak_ptr<EffectElement> EffectManager::Create(EffectLaunchInfo *info, int id) {
    boost::weak_ptr<EffectElement> result;
    m_lastError = ERROR_NONE;
    if (info == 0) {
        m_lastError = ERROR_NULL_LAUNCH_INFO;
        return result;
    }
    if (!RelocateEffectFile(info->m_file)) {
        return result;
    }

    EffectElementDefinition *definition = info->m_file->first;
    while (definition != 0) {
        if (definition->id == id) {
            break;
        }
        definition = definition->next;
    }
    if (definition == 0) {
        m_lastError = ERROR_ELEMENT_NOT_FOUND;
        return result;
    }

    boost::shared_ptr<EffectElement> element(CreateElement(definition, info));
    if (element.get() == 0 || !element->HasFlags(ELEMENT_ACTIVE)) {
        m_lastError = ERROR_CREATE_ELEMENT_FAILED;
        return result;
    }
    if (m_updateTail.get() == 0) {
        m_updateHead = m_updateTail = element;
    } else {
        m_updateTail->m_updateNext = element;
        element->m_updatePrev = m_updateTail;
        m_updateTail = element;
    }
    if (m_renderTail.get() == 0) {
        m_renderHead = m_renderTail = element;
    } else {
        m_renderTail->m_renderNext = element;
        element->m_renderPrev = m_renderTail;
        m_renderTail = element;
    }
    return boost::weak_ptr<EffectElement>(element);
}

boost::weak_ptr<EffectElement> EffectManager::Create(boost::shared_ptr<EffectLaunchInfo> info,
                                                     int id) {
    return Create(info.get(), id);
}

void EffectManager::Clear() {
    boost::shared_ptr<EffectElement> current;
    boost::shared_ptr<EffectElement> next;

    current = m_updateHead;
    while (current.get() != 0) {
        next = current->m_updateNext;
        Remove(current);
        current = next;
    }
}

void EffectManager::Remove(boost::shared_ptr<EffectElement> element) {
    if (element->m_updateNext) {
        element->m_updateNext->m_updatePrev = element->m_updatePrev;
    }
    if (element->m_updatePrev) {
        element->m_updatePrev->m_updateNext = element->m_updateNext;
    }
    if (element == m_updateHead) {
        m_updateHead = element->m_updateNext;
    }
    if (element == m_updateTail) {
        m_updateTail = element->m_updatePrev;
    }
    if (element->m_renderNext) {
        element->m_renderNext->m_renderPrev = element->m_renderPrev;
    }
    if (element->m_renderPrev) {
        element->m_renderPrev->m_renderNext = element->m_renderNext;
    }
    if (element == m_renderHead) {
        m_renderHead = element->m_renderNext;
    }
    if (element == m_renderTail) {
        m_renderTail = element->m_renderPrev;
    }
}

void EffectManager::Update(float deltaTime) {
    boost::shared_ptr<EffectElement> current(m_updateHead);
    boost::shared_ptr<EffectElement> next;

    while (current.get() != 0) {
        next = current->m_updateNext;
        if (!current->HasFlags(ELEMENT_ACTIVE)) {
            Remove(current);
        }
        current = next;
    }
    if (m_paused) {
        return;
    }
    current = m_updateHead;
    while (current.get() != 0) {
        if (current->m_timeScaleSource != 0) {
            current->m_timeScale = *current->m_timeScaleSource;
        }
        current->Update(deltaTime * current->m_timeScale);
        current->m_flags |= ELEMENT_UPDATED;
        current = current->m_updateNext;
    }
}

void EffectManager::Render(int group) {
    boost::shared_ptr<EffectElement> current(m_renderHead);

    if (m_hidden) {
        while (current.get() != 0) {
            if (group == current->m_renderGroup) {
                if (!current->HasFlags(ELEMENT_HIDDEN)) {
                    current->SetFlags(ELEMENT_HIDDEN);
                    current->Render();
                    current->ClearFlags(ELEMENT_HIDDEN);
                } else {
                    current->Render();
                }
            }
            current = current->m_renderNext;
        }
    } else {
        while (current.get() != 0) {
            if (group == current->m_renderGroup) {
                current->Render();
            }
            current = current->m_renderNext;
        }
    }
}

} // namespace System
} // namespace Effect
