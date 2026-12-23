/* The effect manager and the base class of the effects it holds. The class names come from RTTI,
 * the name of the file from the manager's class. One file defined both classes: the smart pointer
 * functions that the manager uses follow the functions of both (USA (GUPE8P) 0x80426070). */
#include "Game/EffectManager.h"
#include "Game/EffectLaunchInfo.h"
#include "Game/UnkEffectFileData.h"
#include <cstdint>
#include <cstring>

namespace Effect {
namespace System {

EffectElement::EffectElement(const UnkEffectElementData *definition, EffectLaunchInfo *info,
                             EffectManager *manager)
    : field_0x4(0), field_0x5(0), m_size(sizeof(EffectElement)), m_elapsed(0.0f), m_timeScale(1.0f),
      m_timeScaleSource(0), m_flags(ELEMENT_ACTIVE), m_manager(manager), field_0x30(0),
      m_definition(definition), m_matrixSource(0), m_translationSource(0), m_rotationSource(0) {
    m_transform = lbl_805E0720;
    m_baseTransform = lbl_805E0720;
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

} // namespace System
} // namespace Effect

extern "C" void fn_80425E68(Effect::System::EffectElement *effect, const Matrix34 &matrix) {
    effect->m_baseTransform = matrix;
}

extern "C" void fn_80425E4C(Effect::System::EffectElement *effect, const Vector3 &position) {
    effect->m_baseTransform.values[0][3] = position.x;
    effect->m_baseTransform.values[1][3] = position.y;
    effect->m_baseTransform.values[2][3] = position.z;
}

extern "C" void fn_80425D94(Effect::System::EffectElement *effect, const Vector3 &rotation) {
    Matrix34 matrix;
    matrix = lbl_805E0720;
    Vector3 translation(effect->m_baseTransform.values[0][3], effect->m_baseTransform.values[1][3],
                        effect->m_baseTransform.values[2][3]);
    matrix.RotateZ(rotation.z);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.values[0][3] = translation.x;
    matrix.values[1][3] = translation.y;
    matrix.values[2][3] = translation.z;
    effect->m_baseTransform = matrix;
}

extern "C" void fn_80425C34(Effect::System::EffectElement *effect, float deltaTime) {
    if (effect->m_matrixSource != 0) {
        fn_80425E68(effect, *effect->m_matrixSource);
    } else {
        if (effect->m_translationSource != 0) {
            const Vector3 *translation = effect->m_translationSource;
            effect->m_baseTransform.values[0][3] = translation->x;
            effect->m_baseTransform.values[1][3] = translation->y;
            effect->m_baseTransform.values[2][3] = translation->z;
        }
        if (effect->m_rotationSource != 0) {
            fn_80425D94(effect, *effect->m_rotationSource);
        }
    }
    effect->m_transform = effect->m_baseTransform;
    effect->m_translation += deltaTime * effect->m_velocity;
    effect->m_transform.Translate(effect->m_translation);
    effect->m_transform.RotateZ(effect->m_rotation.z);
    effect->m_transform.RotateY(effect->m_rotation.y);
    effect->m_transform.RotateX(effect->m_rotation.x);
    effect->m_transform.Scale(effect->m_scale);
    Vector3 position(effect->m_transform.values[0][3], effect->m_transform.values[1][3],
                     effect->m_transform.values[2][3]);
    if ((effect->m_flags & Effect::System::ELEMENT_FLAG_2) != 0) {
        Vector3 difference;
        difference = position - effect->m_previousTranslation;
        effect->m_translationVelocity = difference * (1.0f / deltaTime);
    }
    effect->m_previousTranslation = position;
}

namespace Effect {
namespace System {

EffectManager::EffectManager() : field_0x24(0), field_0x25(0), field_0x28(0) {}

EffectManager::~EffectManager() {}

namespace {

/* An effect file stores its pointers as offsets from the start of the file, base; 0 stays 0. */
template <class T> inline void RelocateEffectPointer(T *&pointer, void *base) {
    if (pointer != 0) {
        pointer = reinterpret_cast<T *>(reinterpret_cast<std::uintptr_t>(pointer) +
                                        reinterpret_cast<std::uintptr_t>(base));
    }
}

} // namespace

bool EffectManager::fn_80425860(void *data) {
    if (data == 0) {
        return false;
    }
    UnkEffectFileData *file = static_cast<UnkEffectFileData *>(data);
    if (std::strncmp(file->signature, "EFFD", 4) != 0) {
        field_0x28 = 2;
        return false;
    }
    if (file->field_0x4 < 1) {
        field_0x28 = 3;
        return false;
    }
    if (file->field_0x6 != 0) {
        return true;
    }
    RelocateEffectPointer(file->first, data);
    for (UnkEffectElementData *record = file->first; record != 0; record = record->next) {
        switch (record->field_0x20) {
        case 2: {
            UnkEffectElementData2 *particle = static_cast<UnkEffectElementData2 *>(record);
            RelocateEffectPointer(particle->particle.command, data);
            RelocateEffectPointer(particle->field_0x58, data);
            RelocateEffectPointer(particle->emitter.shape, data);
            RelocateEffectPointer(particle->emitter.command, data);
            break;
        }
        case 3: {
            UnkEffectElementData3 *arranger = static_cast<UnkEffectElementData3 *>(record);
            RelocateEffectPointer(arranger->field_0x38, data);
            break;
        }
        case 4: {
            UnkEffectElementData4 *object = static_cast<UnkEffectElementData4 *>(record);
            RelocateEffectPointer(object->field_0x3C, data);
            RelocateEffectPointer(object->field_0x40, data);
            break;
        }
        case 5: {
            UnkEffectElementData5 *particle3D = static_cast<UnkEffectElementData5 *>(record);
            RelocateEffectPointer(particle3D->particle.command, data);
            RelocateEffectPointer(particle3D->field_0x58, data);
            RelocateEffectPointer(particle3D->field_0x5C, data);
            RelocateEffectPointer(particle3D->emitter.shape, data);
            RelocateEffectPointer(particle3D->emitter.command, data);
            break;
        }
        case 6: {
            UnkEffectElementData6 *ray = static_cast<UnkEffectElementData6 *>(record);
            RelocateEffectPointer(ray->field_0x54, data);
            RelocateEffectPointer(ray->emitter.shape, data);
            RelocateEffectPointer(ray->emitter.command, data);
            break;
        }
        case 7: {
            UnkEffectElementData7 *locus = static_cast<UnkEffectElementData7 *>(record);
            RelocateEffectPointer(locus->field_0x50, data);
            RelocateEffectPointer(locus->field_0x54, data);
            break;
        }
        case 8: {
            UnkEffectElementData8 *globalParam = static_cast<UnkEffectElementData8 *>(record);
            RelocateEffectPointer(globalParam->field_0x34, data);
            break;
        }
        case 9: {
            UnkEffectElementData9 *lensFlare = static_cast<UnkEffectElementData9 *>(record);
            RelocateEffectPointer(lensFlare->field_0x44, data);
            RelocateEffectPointer(lensFlare->field_0x48, data);
            RelocateEffectPointer(lensFlare->field_0x4C, data);
            break;
        }
        case 10: {
            UnkEffectElementData10 *shimmer = static_cast<UnkEffectElementData10 *>(record);
            RelocateEffectPointer(shimmer->field_0x38, data);
            RelocateEffectPointer(shimmer->field_0x3C, data);
            break;
        }
        }
        RelocateEffectPointer(record->next, data);
    }
    file->field_0x6 = 1;
    return true;
}

EffectElement *EffectManager::CreateElement(UnkEffectElementData *definition,
                                            EffectLaunchInfo *info) {
    return 0;
}

boost::weak_ptr<EffectElement> EffectManager::Create(EffectLaunchInfo *info, int id) {
    boost::weak_ptr<EffectElement> result;
    field_0x28 = 0;
    if (info == 0) {
        field_0x28 = 1;
        return result;
    }
    if (!fn_80425860(info->field_0x4)) {
        return result;
    }

    UnkEffectElementData *definition = info->field_0x4->first;
    while (definition != 0) {
        if (definition->id == id) {
            break;
        }
        definition = definition->next;
    }
    if (definition == 0) {
        field_0x28 = 4;
        return result;
    }

    boost::shared_ptr<EffectElement> element(CreateElement(definition, info));
    if (element.get() == 0 || !element->HasFlags(ELEMENT_ACTIVE)) {
        field_0x28 = 5;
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

boost::weak_ptr<EffectElement>
EffectManager::Create(const boost::shared_ptr<EffectLaunchInfo> &info, int id) {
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
    if (field_0x25 != 0) {
        return;
    }
    current = m_updateHead;
    while (current.get() != 0) {
        if (current->m_timeScaleSource != 0) {
            current->m_timeScale = *current->m_timeScaleSource;
        }
        current->Update(deltaTime * current->m_timeScale);
        current->m_flags |= ELEMENT_FLAG_2;
        current = current->m_updateNext;
    }
}

void EffectManager::Render(int group) {
    boost::shared_ptr<EffectElement> current(m_renderHead);

    if (field_0x24 != 0) {
        while (current.get() != 0) {
            if (group == current->field_0x30) {
                if (!current->HasFlags(ELEMENT_FLAG_8)) {
                    current->SetFlags(ELEMENT_FLAG_8);
                    current->Render();
                    current->ClearFlags(ELEMENT_FLAG_8);
                } else {
                    current->Render();
                }
            }
            current = current->m_renderNext;
        }
    } else {
        while (current.get() != 0) {
            if (group == current->field_0x30) {
                current->Render();
            }
            current = current->m_renderNext;
        }
    }
}

} // namespace System
} // namespace Effect
