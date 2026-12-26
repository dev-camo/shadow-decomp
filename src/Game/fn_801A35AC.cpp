/* Model wrapper and items; original class and filename unknown. */
#include "Game/fn_801A35AC.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpAttribute.h"
#include "Game/ClumpUtility.h"
#include "Game/MaterialParam.h"
#include "Game/LandManager.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/ResourceManager.h"

Unk801A35ACItem::Unk801A35ACItem()
    : m_clump(0), m_frame(0), m_motionBinding(0), field_0xC(0.0f), field_0x10(WORLD_OL),
      field_0x14(WORLD_OL) {}

Unk801A35ACItem::~Unk801A35ACItem() {
    fn_801A4144();
}

void Unk801A35ACItem::fn_801A4298(int resourceKey, int index) {
    if (m_clump == 0) {
        RpClump *source =
            static_cast<RpClump *>(ResourceManager::Instance()->GetData(resourceKey, index));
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
                    field_0x10 = worldIndex;
                    field_0x14 = worldIndex;
                }
                SetClumpWorld(world, m_clump);
                m_materialParam.lightNum = 8;
                SetClumpMaterialParam(m_clump, &m_materialParam);
            }
        }
    }
}

void Unk801A35ACItem::fn_801A41D8(const Matrix34 &matrix) {
    if (m_frame != 0) {
        RwMatrix transform;
        ToRwMatrix(&transform, matrix);
        RwMatrixUpdate(&transform);
        RwFrameTransform(m_frame, &transform, rwCOMBINEREPLACE);
    }
}

void Unk801A35ACItem::fn_801A4144() {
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

void Unk801A35ACItem::fn_801A3FB0(float value) {
    if (m_clump != 0) {
        field_0xC = value;
        m_materialParam.SetAlpha(field_0xC);
        if (field_0xC < 1.0f) {
            if (field_0x14 == WORLD_OL) {
                field_0x14 = WORLD_AL;
                RpWorld *current = RpClumpGetWorld(m_clump);
                if (current != 0) {
                    RpWorldRemoveClump(current, m_clump);
                }
                RpWorld *world = LandManager::Instance()->GetWorld(field_0x14);
                SetClumpWorld(world, m_clump);
                UpdateFrames();
            }
        } else if (field_0x14 != field_0x10) {
            field_0x14 = field_0x10;
            RpWorld *current = RpClumpGetWorld(m_clump);
            if (current != 0) {
                RpWorldRemoveClump(current, m_clump);
            }
            RpWorld *world = LandManager::Instance()->GetWorld(field_0x14);
            SetClumpWorld(world, m_clump);
            UpdateFrames();
        }
    }
}

void Unk801A35ACItem::fn_801A3F90(float red, float green, float blue, float alpha) {
    if (m_clump == 0) {
        return;
    }
    m_materialParam.SetAlpha(alpha);
    m_materialParam.color.red = red;
    m_materialParam.color.green = green;
    m_materialParam.color.blue = blue;
}

void Unk801A35ACItem::fn_801A3F0C(_stMtnPlayWork *control) {
    if (m_clump != 0 && control != 0) {
        if (m_motionBinding != 0) {
            ReleaseMotion();
        }
        m_motionBinding = new MotionBinding(m_clump, control);
    }
}

void Unk801A35ACItem::fn_801A3EAC(const MaterialParam &parameters) {
    m_materialParam = parameters;
}

Unk801A35AC::Unk801A35AC() : m_items(), m_count(0) {}

Unk801A35AC::~Unk801A35AC() {
    fn_801A3B58();
}

void Unk801A35AC::fn_801A3CE4(int resourceKey, const Unk801A35ACDescriptor &descriptor,
                              _stMtnPlayWork *control) {
    m_count = descriptor.m_count;
    m_items.reset(new Unk801A35ACItem[descriptor.m_count]);
    const Unk801A35ACEntry *entries = descriptor.m_entries;
    for (int i = 0; i < descriptor.m_count; ++i) {
        m_items[i].fn_801A4298(resourceKey, entries[i].m_index);
    }
    if (control != 0) {
        m_items[0].fn_801A3F0C(control);
    }
    for (int i = 1; i < descriptor.m_count; ++i) {
        int parentFrameId = entries[i].m_parentFrameId;
        if (parentFrameId >= 0) {
            RwFrame *frame =
                m_items[0].GetFrame() != 0
                    ? nRenderWare::SearchFrameFromFrameID(m_items[0].GetFrame(), parentFrameId)
                    : 0;
            if (frame != 0) {
                m_items[i].AttachTo(frame);
            }
        } else if (control != 0) {
            m_items[i].fn_801A3F0C(control);
        }
    }
}

void Unk801A35AC::fn_801A3CA4(int resourceKey, short index, _stMtnPlayWork *control) {
    Unk801A35ACEntry entry = {0, -1};
    entry.m_index = index;
    fn_801A3CE4(resourceKey, Unk801A35ACDescriptor(&entry, 1), control);
}

void Unk801A35AC::fn_801A3B58() {
    for (int index = m_count - 1; index >= 0; --index) {
        m_items[index].ReleaseMotion();
    }
    for (int index = m_count - 1; index >= 0; --index) {
        m_items[index].Detach();
    }
    m_count = 0;
    m_items.reset();
}

void Unk801A35AC::fn_801A3AFC() {
    for (int i = 0; i < m_count; ++i) {
        m_items[i].Show();
    }
}

void Unk801A35AC::fn_801A3AA0() {
    for (int i = 0; i < m_count; ++i) {
        m_items[i].Hide();
    }
}

void Unk801A35AC::fn_801A3A44() {
    for (int i = 1; i < m_count; ++i) {
        m_items[i].Hide();
    }
}

void Unk801A35AC::fn_801A39E0(float value) {
    for (int i = 0; i < m_count; ++i) {
        m_items[i].fn_801A3FB0(value);
    }
}

void Unk801A35AC::fn_801A395C(float red, float green, float blue, float alpha) {
    for (int i = 0; i < m_count; ++i) {
        m_items[i].fn_801A3F90(red, green, blue, alpha);
    }
}

void Unk801A35AC::fn_801A38E8() {
    for (int i = 0; i < m_count; ++i) {
        m_items[i].UpdateFrames();
    }
}

void Unk801A35AC::fn_801A386C(const Matrix34 *transform) {
    for (int i = 0; i < m_count; ++i) {
        m_items[i].UpdateFrames(transform);
    }
}

void Unk801A35AC::fn_801A3814(RwFrame *parent) {
    if (m_count > 0) {
        m_items[0].AttachTo(parent);
    }
}

void Unk801A35AC::fn_801A37C8() {
    if (m_count > 0) {
        m_items[0].Detach();
    }
}

RpClump *Unk801A35AC::fn_801A378C() {
    if (m_count > 0) {
        return m_items[0].GetClump();
    }
    return 0;
}

RwFrame *Unk801A35AC::fn_801A3750() {
    if (m_count > 0) {
        return m_items[0].GetFrame();
    }
    return 0;
}

RwFrame *Unk801A35AC::fn_801A3704(int id) {
    if (m_count > 0) {
        if (m_items[0].GetFrame() != 0) {
            return nRenderWare::SearchFrameFromFrameID(m_items[0].GetFrame(), id);
        }
        return 0;
    }
    return 0;
}

void Unk801A35AC::fn_801A367C(const Vector3 &position, const UnkRotation3 &rotation) {
    if (m_count > 0) {
        Matrix34 matrix;
        matrix = g_identityMatrix;
        matrix.Translate(position);
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_items[0].fn_801A41D8(matrix);
    }
}

MaterialParam *Unk801A35AC::fn_801A3634(int index) {
    if (index < m_count) {
        return m_items[index].GetParameters();
    }
    return 0;
}

void Unk801A35AC::fn_801A35AC(const MaterialParam &parameters, int index) {
    /* -1 stands for all items. The original compares it as unsigned (USA (GUPE8P) 0x801A35B8) and
     * the index with the count as signed, so the constant is an unsigned one. */
    if (index == 0xFFFFFFFF) {
        for (int i = 0; i < m_count; ++i) {
            m_items[i].fn_801A3EAC(parameters);
        }
    } else if (index < m_count) {
        m_items[index].fn_801A3EAC(parameters);
    }
}
