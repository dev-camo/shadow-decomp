/* Model wrapper and items; original class and filename unknown.
 * NonMatching: fn_801A3FB0 (r0/r3 swap on field_0x14 != field_0x10) and fn_801A3CE4
 * (callee-saved register allocation) retain register-only diffs. */
#include "Game/fn_801A35AC.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80038E84.h"

Unk801A35ACItem::Unk801A35ACItem()
    : m_clump(0), m_frame(0), field_0x8(0), field_0xC(0.0f), field_0x10(6), field_0x14(6) {}

Unk801A35ACItem::~Unk801A35ACItem() {
    fn_801A4144();
}

void Unk801A35ACItem::fn_801A4298(int resourceKey, int index) {
    if (m_clump == 0) {
        RpClump *source = static_cast<RpClump *>(
            UnkResourceManager_800122D4::Instance()->GetData(resourceKey, index));
        if (source != 0) {
            m_clump = RpClumpClone(source);
            if (m_clump != 0) {
                m_frame = static_cast<RwFrame *>(m_clump->object.parent);
                int selector = fn_80169350(fn_80169364(m_clump));
                if (selector == 9) {
                    selector = 10;
                }
                RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(selector);
                if (world != 0) {
                    field_0x10 = selector;
                    field_0x14 = selector;
                }
                SetClumpWorld(world, m_clump);
                m_parameters.field_0x24 = 8;
                fn_80038198(m_clump, &m_parameters);
            }
        }
    }
}

void Unk801A35ACItem::fn_801A41D8(const Matrix34 &matrix) {
    if (m_frame != 0) {
        RwMatrix transform;
        transform.right.x = matrix.values[0][0];
        transform.right.y = matrix.values[1][0];
        transform.right.z = matrix.values[2][0];
        transform.up.x = matrix.values[0][1];
        transform.up.y = matrix.values[1][1];
        transform.up.z = matrix.values[2][1];
        transform.at.x = matrix.values[0][2];
        transform.at.y = matrix.values[1][2];
        transform.at.z = matrix.values[2][2];
        transform.pos.x = matrix.values[0][3];
        transform.pos.y = matrix.values[1][3];
        transform.pos.z = matrix.values[2][3];
        transform.pad3 = 0;
        transform.pad2 = 0;
        transform.pad1 = 0;
        transform.flags = 0;
        RwMatrixUpdate(&transform);
        RwFrameTransform(m_frame, &transform, rwCOMBINEREPLACE);
    }
}

/* Matching workaround: routing the delete-and-zero sequence through a `static inline` helper
 * preserves the two consecutive `beq` branches after `cmplwi r3, 0` in `fn_801A3F0C` (USA
 * 0x801A3F40 and 0x801A3F44, both branching to 0x801A3F58, 33 words total) when called inside
 * `if (field_0x8 != 0)`, while keeping `fn_801A4144` and `fn_801A3B58` byte-identical. Control:
 * writing `if (field_0x8 != 0) { delete field_0x8; field_0x8 = 0; }` directly in `fn_801A3F0C`
 * emits only one `beq` (32 words). Revisit if `Unk801A35ACItem`'s original inline member layout is
 * recovered. */
static inline void ClearItemMotion(Unk801A35ACItem *item) {
    if (item->field_0x8 != 0) {
        delete item->field_0x8;
        item->field_0x8 = 0;
    }
}

/* Matching workaround: `fn_801A3CE4` tests `frame != 0` both before `fn_801A366C(i)` (USA
 * 0x801A3DC4) and after `fn_801A366C(i)` (USA 0x801A3DD4), matching `fn_801A3814`'s guard.
 * Routing both sites through `AttachItemToParent` preserves the post-call `cmplwi`/`beq` in
 * `fn_801A3CE4` (0 structural diffs; control without the helper omits USA 0x801A3DD4..0x801A3DD8,
 * leaving 2 structural diffs) while keeping `fn_801A3814` byte-identical. Revisit if
 * `Unk801A35ACItem`'s original inline member layout is recovered. */
static inline void AttachItemToParent(Unk801A35ACItem *item, RwFrame *parent) {
    if (parent != 0 && item->m_frame != 0) {
        RwFrameAddChildNoUpdate(parent, item->m_frame);
    }
}

void Unk801A35ACItem::fn_801A4144() {
    ClearItemMotion(this);
    if (m_frame != 0 && m_frame->object.parent != 0) {
        RwFrameRemoveChild(m_frame);
    }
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
        m_parameters.SetAlpha(field_0xC);
        if (field_0xC < 1.0f) {
            if (field_0x14 == 6) {
                field_0x14 = 10;
                RpWorld *current = RpClumpGetWorld(m_clump);
                if (current != 0) {
                    RpWorldRemoveClump(current, m_clump);
                }
                RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(field_0x14);
                SetClumpWorld(world, m_clump);
                if (m_frame != 0) {
                    if (field_0x8 != 0) {
                        field_0x8->fn_800159AC();
                    } else {
                        RwFrameUpdateObjects(m_frame);
                    }
                }
            }
        } else if (field_0x14 != field_0x10) {
            field_0x14 = field_0x10;
            RpWorld *current = RpClumpGetWorld(m_clump);
            if (current != 0) {
                RpWorldRemoveClump(current, m_clump);
            }
            RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(field_0x14);
            SetClumpWorld(world, m_clump);
            if (m_frame != 0) {
                if (field_0x8 != 0) {
                    field_0x8->fn_800159AC();
                } else {
                    RwFrameUpdateObjects(m_frame);
                }
            }
        }
    }
}

void Unk801A35ACItem::fn_801A3F90(float red, float green, float blue, float alpha) {
    if (m_clump == 0) {
        return;
    }
    m_parameters.SetAlpha(alpha);
    m_parameters.field_0x0.red = red;
    m_parameters.field_0x0.green = green;
    m_parameters.field_0x0.blue = blue;
}

void Unk801A35ACItem::fn_801A3F0C(_stMtnPlayWork *control) {
    if (m_clump != 0 && control != 0) {
        if (field_0x8 != 0) {
            ClearItemMotion(this);
        }
        field_0x8 = new Unk80015A7C(m_clump, control);
    }
}

void Unk801A35ACItem::fn_801A3EAC(const Unk801A35ACParameters &parameters) {
    m_parameters = parameters;
}

Unk801A35AC::Unk801A35AC() : m_items(), m_count(0) {}

Unk801A35AC::~Unk801A35AC() {
    fn_801A3B58();
}

void Unk801A35AC::fn_801A3CE4(int resourceKey, const Unk801A35ACDescriptor &descriptor,
                              _stMtnPlayWork *control) {
    int count = descriptor.m_count;
    m_count = count;
    m_items.reset(new Unk801A35ACItem[count]);
    const Unk801A35ACEntry *entries = descriptor.m_entries;
    for (int i = 0; i < count; ++i) {
        m_items[i].fn_801A4298(resourceKey, entries[i].m_index);
    }
    if (control != 0) {
        m_items.get()->fn_801A3F0C(control);
    }
    int attachmentCount = descriptor.m_count;
    for (int i = 1; i < attachmentCount; ++i) {
        int parentFrameId = entries[i].m_parentFrameId;
        if (parentFrameId >= 0) {
            RwFrame *frame;
            if (m_items[0].m_frame != 0) {
                frame = fn_80038E84(m_items[0].m_frame, parentFrameId);
            } else {
                frame = 0;
            }
            if (frame != 0) {
                AttachItemToParent(fn_801A366C(i), frame);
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
        Unk801A35ACItem *item = fn_801A366C(index);
        ClearItemMotion(item);
    }
    for (int index = m_count - 1; index >= 0; --index) {
        Unk801A35ACItem *item = fn_801A366C(index);
        if (item->m_frame != 0 && item->m_frame->object.parent != 0) {
            RwFrameRemoveChild(item->m_frame);
        }
    }
    m_count = 0;
    m_items.reset();
}

void Unk801A35AC::fn_801A3AFC() {
    for (int i = 0; i < m_count; ++i) {
        Unk801A35ACItem *item = fn_801A366C(i);
        if (item->m_clump != 0) {
            fn_80038F94(item->m_clump);
        }
    }
}

void Unk801A35AC::fn_801A3AA0() {
    for (int i = 0; i < m_count; ++i) {
        Unk801A35ACItem *item = fn_801A366C(i);
        if (item->m_clump != 0) {
            fn_80038FC0(item->m_clump);
        }
    }
}

void Unk801A35AC::fn_801A3A44() {
    for (int i = 1; i < m_count; ++i) {
        Unk801A35ACItem *item = fn_801A366C(i);
        if (item->m_clump != 0) {
            fn_80038FC0(item->m_clump);
        }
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
        Unk801A35ACItem *item = fn_801A366C(i);
        if (item->m_frame != 0) {
            if (item->field_0x8 != 0) {
                item->field_0x8->fn_800159AC();
            } else {
                RwFrameUpdateObjects(item->m_frame);
            }
        }
    }
}

void Unk801A35AC::fn_801A386C(const Matrix34 *transform) {
    for (int i = 0; i < m_count; ++i) {
        Unk801A35ACItem *item = fn_801A366C(i);
        if (item->m_frame != 0) {
            if (item->field_0x8 != 0) {
                item->field_0x8->fn_80015954(transform);
            } else {
                RwFrameUpdateObjects(item->m_frame);
            }
        }
    }
}

void Unk801A35AC::fn_801A3814(RwFrame *parent) {
    if (m_count > 0) {
        AttachItemToParent(fn_801A366C(0), parent);
    }
}

void Unk801A35AC::fn_801A37C8() {
    if (m_count > 0) {
        Unk801A35ACItem *item = fn_801A366C(0);
        if (item->m_frame != 0 && item->m_frame->object.parent != 0) {
            RwFrameRemoveChild(item->m_frame);
        }
    }
}

RpClump *Unk801A35AC::fn_801A378C() {
    if (m_count > 0) {
        return fn_801A366C(0)->m_clump;
    }
    return 0;
}

RwFrame *Unk801A35AC::fn_801A3750() {
    if (m_count > 0) {
        return fn_801A366C(0)->m_frame;
    }
    return 0;
}

RwFrame *Unk801A35AC::fn_801A3704(int id) {
    if (m_count > 0) {
        if (m_items[0].m_frame != 0) {
            return fn_80038E84(m_items[0].m_frame, id);
        }
        return 0;
    }
    return 0;
}

void Unk801A35AC::fn_801A367C(const Vector3 &position, const UnkRotation3 &rotation) {
    if (m_count > 0) {
        Matrix34 matrix;
        matrix = lbl_805E0720;
        matrix.Translate(position);
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_items[0].fn_801A41D8(matrix);
    }
}

Unk801A35ACItem *Unk801A35AC::fn_801A366C(int index) {
    return &m_items[index];
}

Unk801A35ACParameters *Unk801A35AC::fn_801A3634(int index) {
    if (index < m_count) {
        return &fn_801A366C(index)->m_parameters;
    }
    return 0;
}

void Unk801A35AC::fn_801A35AC(const Unk801A35ACParameters &parameters, int index) {
    /* Matching workaround: `index < m_count` below is signed (`cmpw`/`bge`), so `index` is `int`,
     * but the original sentinel test emits unsigned `addis r0, r5, 1; cmplwi r0, 0xFFFF` (34 words
     * total) whereas plain `index == -1` emits signed `cmpwi r5, -1` (33 words). Revisit if the
     * original sentinel constant (e.g. an unsigned macro or enum) is identified. */
    if (static_cast<u32>(index) == 0xFFFFFFFFU) {
        for (int i = 0; i < m_count; ++i) {
            m_items[i].fn_801A3EAC(parameters);
        }
    } else if (index < m_count) {
        m_items[index].fn_801A3EAC(parameters);
    }
}
