#include "Game/EnemyModel.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpAttribute.h"
#include "Game/ClumpUtility.h"
#include "Game/MaterialParam.h"
#include "Game/LandManager.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/ResourceManager.h"

EnemyModelPart::EnemyModelPart()
    : m_clump(0), m_frame(0), m_motionBinding(0), m_alpha(0.0f), m_defaultWorldIndex(WORLD_OL),
      m_worldIndex(WORLD_OL) {}

EnemyModelPart::~EnemyModelPart() {
    Release();
}

void EnemyModelPart::Create(int resourceKey, int clumpIndex) {
    if (m_clump == 0) {
        RpClump *source =
            static_cast<RpClump *>(ResourceManager::Instance()->GetData(resourceKey, clumpIndex));
        if (source != 0) {
            m_clump = RpClumpClone(source);
            if (m_clump != 0) {
                m_frame = static_cast<RwFrame *>(m_clump->object.parent);
                WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
                if (worldIndex == WORLD_A) {
                    worldIndex = WORLD_AL;
                }
                RpWorld *world = LandManager::Instance()->GetWorld(worldIndex);
                if (world != 0) {
                    m_defaultWorldIndex = worldIndex;
                    m_worldIndex = worldIndex;
                }
                SetClumpWorld(world, m_clump);
                m_materialParam.lightNum = 8;
                SetClumpMaterialParam(m_clump, &m_materialParam);
            }
        }
    }
}

void EnemyModelPart::SetMatrix(const Matrix34 &matrix) {
    if (m_frame != 0) {
        RwMatrix transform;
        ToRwMatrix(&transform, matrix);
        RwMatrixUpdate(&transform);
        RwFrameTransform(m_frame, &transform, rwCOMBINEREPLACE);
    }
}

void EnemyModelPart::Release() {
    ReleaseMotion();
    Detach();
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

void EnemyModelPart::SetAlpha(float alpha) {
    if (m_clump != 0) {
        m_alpha = alpha;
        m_materialParam.SetAlpha(m_alpha);
        if (m_alpha < 1.0f) {
            if (m_worldIndex == WORLD_OL) {
                m_worldIndex = WORLD_AL;
                RpWorld *current = RpClumpGetWorld(m_clump);
                if (current != 0) {
                    RpWorldRemoveClump(current, m_clump);
                }
                RpWorld *world = LandManager::Instance()->GetWorld(m_worldIndex);
                SetClumpWorld(world, m_clump);
                UpdateFrames();
            }
        } else if (m_worldIndex != m_defaultWorldIndex) {
            m_worldIndex = m_defaultWorldIndex;
            RpWorld *current = RpClumpGetWorld(m_clump);
            if (current != 0) {
                RpWorldRemoveClump(current, m_clump);
            }
            RpWorld *world = LandManager::Instance()->GetWorld(m_worldIndex);
            SetClumpWorld(world, m_clump);
            UpdateFrames();
        }
    }
}

void EnemyModelPart::SetColor(float red, float green, float blue, float alpha) {
    if (m_clump == 0) {
        return;
    }
    m_materialParam.SetAlpha(alpha);
    m_materialParam.SetColor(red, green, blue);
}

void EnemyModelPart::BindMotion(_stMtnPlayWork *control) {
    if (m_clump != 0 && control != 0) {
        if (m_motionBinding != 0) {
            ReleaseMotion();
        }
        m_motionBinding = new MotionBinding(m_clump, control);
    }
}

void EnemyModelPart::SetMaterialParam(const MaterialParam &parameters) {
    m_materialParam = parameters;
}

EnemyModel::EnemyModel() : m_parts(), m_count(0) {}

EnemyModel::~EnemyModel() {
    Release();
}

void EnemyModel::Create(int resourceKey, const EnemyModelDesc &descriptor,
                        _stMtnPlayWork *control) {
    m_count = descriptor.m_count;
    m_parts.reset(new EnemyModelPart[descriptor.m_count]);
    const EnemyModelPartDesc *entries = descriptor.m_parts;
    for (int i = 0; i < descriptor.m_count; ++i) {
        m_parts[i].Create(resourceKey, entries[i].m_clumpIndex);
    }
    if (control != 0) {
        m_parts[0].BindMotion(control);
    }
    for (int i = 1; i < descriptor.m_count; ++i) {
        int parentFrameId = entries[i].m_parentFrameId;
        if (parentFrameId >= 0) {
            RwFrame *frame = m_parts[0].FindFrame(parentFrameId);
            if (frame != 0) {
                m_parts[i].AttachTo(frame);
            }
        } else if (control != 0) {
            m_parts[i].BindMotion(control);
        }
    }
}

void EnemyModel::Create(int resourceKey, short clumpIndex, _stMtnPlayWork *control) {
    EnemyModelPartDesc entry = {clumpIndex, -1};
    Create(resourceKey, EnemyModelDesc(&entry, 1), control);
}

void EnemyModel::Release() {
    for (int index = m_count - 1; index >= 0; --index) {
        m_parts[index].ReleaseMotion();
    }
    for (int index = m_count - 1; index >= 0; --index) {
        m_parts[index].Detach();
    }
    m_count = 0;
    m_parts.reset();
}

void EnemyModel::Show() {
    for (int i = 0; i < m_count; ++i) {
        m_parts[i].Show();
    }
}

void EnemyModel::Hide() {
    for (int i = 0; i < m_count; ++i) {
        m_parts[i].Hide();
    }
}

void EnemyModel::HideSecondaryParts() {
    for (int i = 1; i < m_count; ++i) {
        m_parts[i].Hide();
    }
}

void EnemyModel::SetAlpha(float alpha) {
    for (int i = 0; i < m_count; ++i) {
        m_parts[i].SetAlpha(alpha);
    }
}

void EnemyModel::SetColor(float red, float green, float blue, float alpha) {
    for (int i = 0; i < m_count; ++i) {
        m_parts[i].SetColor(red, green, blue, alpha);
    }
}

void EnemyModel::UpdateFrames() {
    for (int i = 0; i < m_count; ++i) {
        m_parts[i].UpdateFrames();
    }
}

void EnemyModel::UpdateFrames(const Matrix34 *transform) {
    for (int i = 0; i < m_count; ++i) {
        m_parts[i].UpdateFrames(transform);
    }
}

void EnemyModel::AttachTo(RwFrame *parent) {
    if (m_count > 0) {
        m_parts[0].AttachTo(parent);
    }
}

void EnemyModel::Detach() {
    if (m_count > 0) {
        m_parts[0].Detach();
    }
}

RpClump *EnemyModel::GetClump() {
    if (m_count > 0) {
        return m_parts[0].GetClump();
    }
    return 0;
}

RwFrame *EnemyModel::GetFrame() {
    if (m_count > 0) {
        return m_parts[0].GetFrame();
    }
    return 0;
}

RwFrame *EnemyModel::FindFrame(int id) {
    return m_count > 0 ? m_parts[0].FindFrame(id) : 0;
}

void EnemyModel::SetPose(const Vector3 &position, const Angle3 &rotation) {
    if (m_count > 0) {
        Matrix34 matrix = g_identityMatrix;
        matrix.Translate(position);
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_parts[0].SetMatrix(matrix);
    }
}

MaterialParam *EnemyModel::GetMaterialParam(int index) {
    if (index < m_count) {
        return m_parts[index].GetMaterialParam();
    }
    return 0;
}

void EnemyModel::SetMaterialParam(const MaterialParam &parameters, int index) {
    /* -1 stands for all parts. The original compares it as unsigned (USA (GUPE8P) 0x801A35B8) and
     * the index with the count as signed, so the constant is an unsigned one. */
    if (index == 0xFFFFFFFF) {
        for (int i = 0; i < m_count; ++i) {
            m_parts[i].SetMaterialParam(parameters);
        }
    } else if (index < m_count) {
        m_parts[index].SetMaterialParam(parameters);
    }
}
