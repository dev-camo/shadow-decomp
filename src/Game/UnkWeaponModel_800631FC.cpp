#include "Game/UnkWeaponModel_800631FC.h"

#include "Game/CharInfo.h"
#include "Game/SetClumpWorld.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/fn_804157E8_motion_control.h"
#include "boost/scoped_array.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace {

/* Default material parameters applied to every part clump after creation (USA (GUPE8P)
 * 0x80575EA8; name inferred). */
Unk801A35ACParameters s_defaultMaterialParams;

} // namespace

/* Owned implementation of UnkWeaponModel_800631FC (placeholder name; USA 0x80063508-0x800646E4).
 * Holds the cloned part clumps, optional per-part motion controls and bindings, and tracked
 * child frame matrices. Callers must pass non-null pointers (model, desc, args, matrix, position,
 * rotation), in-range partIndex/motionIndex values, and when m_owner is unexpired a CharInfo
 * with non-null field_0x60 (none of these are checked by the original). */
class UnkModel_8006465C {
  public:
    struct MotionEntry {
        /* 0x0 */ unsigned int m_motionId;
        /* 0x4 */ int m_param;
    };

    struct Part {
        Part()
            : m_parentFrame(0), m_clumpFrame(0), m_clump(0), m_motionBinding(0), m_playWork(0),
              m_motionCount(0), m_motions(0) {
            m_scale.z = 1.0f;
            m_scale.y = 1.0f;
            m_scale.x = 1.0f;
        }
        ~Part() {}

        /* 0x00 */ RwFrame *m_parentFrame;
        /* 0x04 */ RwFrame *m_clumpFrame;
        /* 0x08 */ RpClump *m_clump;
        /* 0x0C */ Unk80015A7C *m_motionBinding;
        /* 0x10 */ _stMtnPlayWork *m_playWork;
        /* 0x14 */ Fn8040Vector3 m_scale;
        /* 0x20 */ int m_motionCount;
        /* 0x24 */ int m_currentMotionParam;
        /* 0x28 */ boost::scoped_array<MotionEntry> m_motions;
    };

    struct Frame {
        Frame() {}
        ~Frame() {}

        /* 0x00 */ RwFrame *m_frame;
        /* 0x04 */ Fn8040Matrix34 m_matrix;
    };

    UnkModel_8006465C(int resourceKey, const boost::weak_ptr<CharInfo> &owner,
                      const UnkWeaponModelDesc_8006465C *desc);
    ~UnkModel_8006465C();

    /* Motion node callback writing the parent frame's LTM (optionally scaled by Part::m_scale)
     * into the motion node matrix (USA 0x80063508; name inferred). */
    static void UpdateMotionNodeCallback(_stMtnCallbackParam *args);

    /* Refreshes each tracked frame's cached matrix from its RwFrame (USA 0x80063628; inferred). */
    void UpdateFrames();
    /* Allocates and binds the tracked frame table from desc (USA 0x800636AC; inferred). */
    void SetupFrames(const UnkWeaponModelDesc_8006465C *desc);
    /* Loads a part's motion table and optional play work (USA 0x80063828; inferred). */
    void SetupPartMotion(int resourceKey, Part *part, const UnkWeaponModelPart_8006465C *partDesc);
    /* Applies s_defaultMaterialParams to every part clump (USA 0x80063A18; inferred). */
    void ResetMaterialParams();
    /* Releases every part's motion binding, play work and clump (USA 0x80063A40; inferred). */
    void DestroyParts();
    /* Clones and attaches every part described by desc (USA 0x80063AE8; inferred). */
    void SetupParts(int resourceKey, const UnkWeaponModelDesc_8006465C *desc);
    /* Advances part animations/transforms by dt with motion speed (USA 0x80063DAC; inferred). */
    void UpdateParts(float dt, float motionSpeed);
    /* Applies parameters to every non-null part clump (USA 0x80063F94; inferred). */
    void SetMaterialParams(const Unk801A35ACParameters *parameters);
    /* Shows every part clump when hidden (bit 0) and clears bit 0 (USA 0x80063FFC; inferred). */
    void Show();
    /* Hides every part clump when visible (bit 0 clear) and sets bit 0 (USA 0x8006407C;
     * inferred). */
    void Hide();
    /* Returns whether blink mode (bit 1) is active (name inferred).
     * Matching workaround: inline member inferred from the out-of-line
     * boost::scoped_ptr::operator-> call at USA (GUPE8P) 0x800631A4 in fn_80063178; calling
     * m_flags.Test(1) directly expands operator-> inline. Revisit when the original accessor
     * name is identified. */
    bool IsBlinking() const {
        return m_flags.Test(1);
    }
    /* Enables blink mode (bit 1) (name inferred).
     * Matching workaround: inline member inferred from the out-of-line
     * boost::scoped_ptr::operator-> call at USA 0x800631A4 in fn_800631D0; calling
     * m_flags.Set(1) directly expands operator-> inline. Revisit when the original accessor
     * name is identified. */
    void StartBlink() {
        m_flags.Set(1);
    }
    /* Clears blink flag (bit 1) and restores visibility if hidden (USA 0x800640FC; inferred). */
    void StopBlink();
    /* Returns tracked frame index's matrix, or frame 0's if index >= m_frameCount (USA
     * 0x8006414C; inferred). */
    Fn8040Matrix34 *GetFrameMatrix(int index);
    /* Switches to or restarts motion index across all parts (USA 0x80064178; inferred). */
    void RequestMotion(int motionIndex);
    /* Clears motion flag bit 0 on every part's play work (USA 0x800642B4; inferred). */
    void StopMotion();
    /* Updates blink visibility, resolves owner time scale, and advances parts and frames
     * (USA 0x80064320; inferred). */
    void Update(float dt);
    /* Sets the root frame matrix from matrix and syncs parts (USA 0x80064410; inferred). */
    void SetMatrix(const Fn8040Matrix34 *matrix);
    /* Sets the root frame transform from position and Y/X/Z Euler rotation and syncs parts
     * (USA 0x800644DC; inferred). */
    void SetTransform(const Fn8040Vector3 *position, const UnkRotation3 *rotation);

    /* 0x00 */ int m_partCount;
    /* 0x04 */ int m_frameCount;
    /* 0x08 */ boost::scoped_array<Part> m_parts;
    /* 0x0C */ boost::scoped_array<Frame> m_frames;
    /* 0x10 */ UnkBitFlagWord<u32> m_flags;
    /* 0x14 */ int m_motionIndex;
    /* 0x18 */ RwFrame *m_rootFrame;
    /* 0x1C */ boost::weak_ptr<CharInfo> m_owner;
};
CHECK_SIZEOF(UnkModel_8006465C::MotionEntry, 0x8);
CHECK_SIZEOF(UnkModel_8006465C::Part, 0x2C);
CHECK_SIZEOF(UnkModel_8006465C::Frame, 0x34);
CHECK_SIZEOF(UnkModel_8006465C, 0x24);

UnkModel_8006465C::UnkModel_8006465C(int resourceKey, const boost::weak_ptr<CharInfo> &owner,
                                     const UnkWeaponModelDesc_8006465C *desc)
    : m_parts(0), m_frames(0), m_flags(), m_owner(owner) {
    m_flags.Clear();
    m_motionIndex = 0;
    m_rootFrame = fn_80486D00();
    SetupParts(resourceKey, desc);
    SetupFrames(desc);
}

/* Matching workaround: #pragma auto_inline on/reset around UnkModel_8006465C::~UnkModel_8006465C()
 * keeps boost::checked_delete<UnkModel_8006465C> out of line under -inline noauto (without it,
 * scoped_ptr<UnkModel_8006465C>::~scoped_ptr expands checked_delete inline). Revisit if a
 * cleaner inline trigger is found. */
#pragma auto_inline on
UnkModel_8006465C::~UnkModel_8006465C() {
    DestroyParts();
    fn_80486E2C(m_rootFrame);
}
#pragma auto_inline reset

void UnkModel_8006465C::SetTransform(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    RwFrame *frame = m_rootFrame;
    Fn8040Matrix34 matrix = fn_8040B034(*position);
    fn_8040B848(&matrix, rotation->y);
    fn_8040B884(&matrix, rotation->x);
    fn_8040B80C(&matrix, rotation->z);
    frame->modelling = fn_800591F0(matrix);
    fn_8048722C(m_rootFrame);
    UpdateParts(0.0f, 0.0f);
}

void UnkModel_8006465C::SetMatrix(const Fn8040Matrix34 *matrix) {
    RwFrame *frame = m_rootFrame;
    frame->modelling = fn_800591F0(*matrix);
    fn_8048722C(m_rootFrame);
    UpdateParts(0.0f, 0.0f);
}

void UnkModel_8006465C::Update(float dt) {
    if (m_flags.Test(1)) {
        if (lbl_805EE1DC != 0 || (lbl_8057D6A0.field_0x88.field_0x0 & 1) == 0) {
            Show();
        } else {
            Hide();
        }
    }
    float motionSpeed;
    if (m_owner.expired()) {
        motionSpeed = lbl_8057D6A0.field_0xC.field_0x18;
    } else {
        motionSpeed = m_owner.lock()->field_0x60[1];
    }
    UpdateParts(dt, motionSpeed);
    UpdateFrames();
}

void UnkModel_8006465C::StopMotion() {
    for (int i = 0; i < m_partCount; ++i) {
        if (m_parts[i].m_playWork != 0) {
            stMtnControlWorkFlag(m_parts[i].m_playWork, 0, 1, 0);
        }
    }
}

void UnkModel_8006465C::RequestMotion(int motionIndex) {
    if (m_motionIndex != motionIndex) {
        m_motionIndex = motionIndex;
        for (int i = 0; i < m_partCount; ++i) {
            Part *part = &m_parts[i];
            if (part->m_playWork != 0) {
                fn_80417568(part->m_playWork,
                            static_cast<unsigned short>(part->m_motions[m_motionIndex].m_motionId));
                stMtnControlWorkFlag(part->m_playWork, 0, 11, 0);
                part->m_currentMotionParam = part->m_motions[m_motionIndex].m_param;
                if (m_motionIndex == 0) {
                    stMtnControlWorkFlag(part->m_playWork, 0, 1, 0);
                }
            }
        }
    } else {
        for (int i = 0; i < m_partCount; ++i) {
            Part *part = &m_parts[i];
            if (part->m_playWork != 0) {
                MotionRange range;
                if (fn_804125F4(&range, static_cast<unsigned short>(
                                            part->m_motions[m_motionIndex].m_motionId)) != 0) {
                    stMtnRequestCurrentFrame(part->m_playWork, 0, range.startFrame);
                }
            }
        }
    }
}

Fn8040Matrix34 *UnkModel_8006465C::GetFrameMatrix(int index) {
    if (index < m_frameCount) {
        return &m_frames[index].m_matrix;
    }
    return &m_frames[0].m_matrix;
}

void UnkModel_8006465C::StopBlink() {
    m_flags.Reset(1);
    if (m_flags.Test(0)) {
        Show();
    }
}

void UnkModel_8006465C::Hide() {
    if (!m_flags.Test(0)) {
        for (int i = 0; i < m_partCount; ++i) {
            if (m_parts[i].m_clump != 0) {
                fn_80038FC0(m_parts[i].m_clump);
            }
        }
        m_flags.Set(0);
    }
}

void UnkModel_8006465C::Show() {
    if (m_flags.Test(0)) {
        for (int i = 0; i < m_partCount; ++i) {
            if (m_parts[i].m_clump != 0) {
                fn_80038F94(m_parts[i].m_clump);
            }
        }
        m_flags.Reset(0);
    }
}

void UnkModel_8006465C::SetMaterialParams(const Unk801A35ACParameters *parameters) {
    for (int i = 0; i < m_partCount; ++i) {
        if (m_parts[i].m_clump != 0) {
            /* fn_80038198 is still asm and declared with a non-const parameter pointer. */
            fn_80038198(m_parts[i].m_clump, const_cast<Unk801A35ACParameters *>(parameters));
        }
    }
}

void UnkModel_8006465C::UpdateParts(float dt, float motionSpeed) {
    for (int i = 0; i < m_partCount; ++i) {
        Part *part = &m_parts[i];
        if (part->m_clump != 0) {
            if (part->m_playWork != 0) {
                Fn8040Matrix34 matrix;
                const RwMatrix *ltm = RwFrameGetLTM(part->m_parentFrame);
                fn_80016414(&matrix, ltm);
                fn_804172D8(part->m_playWork, &matrix);
                stMtnRequestFrameSpeed(part->m_playWork, 0, motionSpeed);
                fn_80415EA4(part->m_playWork);
                if (part->m_motionBinding != 0) {
                    part->m_motionBinding->fn_800159AC();
                }
            } else if (part->m_clumpFrame != 0) {
                RwMatrix *modelling = &part->m_clumpFrame->modelling;
                *modelling = *RwFrameGetLTM(part->m_parentFrame);
                if (part->m_scale.x != 1.0f || part->m_scale.y != 1.0f || part->m_scale.z != 1.0f) {
                    RwV3d scale;
                    scale.x = part->m_scale.x;
                    scale.y = part->m_scale.y;
                    scale.z = part->m_scale.z;
                    fn_8047F398(modelling, &scale, 1);
                }
                fn_8048722C(part->m_clumpFrame);
            }
            if (dt != 0.0f) {
                fn_80039B94(part->m_clump, dt, -1.0f);
            }
        }
    }
}

void UnkModel_8006465C::SetupParts(int resourceKey, const UnkWeaponModelDesc_8006465C *desc) {
    m_partCount = desc->partCount;
    m_parts.reset(new Part[m_partCount]);
    UnkResourceManager_800122D4 *resMgr = UnkResourceManager_800122D4::Instance();
    UnkManager_8003A840 *worldMgr = UnkManager_8003A840::Instance();
    for (int i = 0; i < desc->partCount; ++i) {
        const UnkWeaponModelPart_8006465C *partDesc = &desc->parts[i];
        Part *part = &m_parts[i];
        RpClump *srcClump =
            static_cast<RpClump *>(resMgr->GetData(resourceKey, partDesc->field_0x8));
        if (srcClump != 0) {
            part->m_clump = fn_80457090(srcClump);
            int worldIndex = fn_80169350(fn_80169364(part->m_clump));
            fn_80038C84(part->m_clump);
            SetClumpWorld(worldMgr->GetWorld(worldIndex), part->m_clump);
            if (partDesc->field_0x0 >= 0) {
                part->m_parentFrame = fn_80038D24(m_parts[0].m_clump, partDesc->field_0x0);
            }
            if (part->m_parentFrame == 0) {
                part->m_parentFrame = m_rootFrame;
            }
            if (partDesc->field_0x4 >= 0) {
                part->m_clumpFrame = fn_80038D24(part->m_clump, partDesc->field_0x4);
            }
            if (part->m_clumpFrame == 0) {
                part->m_clumpFrame =
                    fn_804872D8(static_cast<RwFrame *>(part->m_clump->object.parent));
            }
        }
        SetupPartMotion(resourceKey, part, partDesc);
    }
    ResetMaterialParams();
}

void UnkModel_8006465C::DestroyParts() {
    for (int i = 0; i < m_partCount; ++i) {
        Part *part = &m_parts[i];
        if (part->m_motionBinding != 0) {
            delete part->m_motionBinding;
        }
        if (part->m_playWork != 0) {
            fn_8041B884(part->m_playWork);
        }
        part->m_motionBinding = 0;
        part->m_playWork = 0;
        if (part->m_clump != 0) {
            RpWorld *world = fn_8046256C(part->m_clump);
            if (world != 0) {
                fn_804623EC(world, part->m_clump);
            }
            fn_80457468(part->m_clump);
        }
    }
}

void UnkModel_8006465C::ResetMaterialParams() {
    SetMaterialParams(&s_defaultMaterialParams);
}

void UnkModel_8006465C::SetupPartMotion(int resourceKey, Part *part,
                                        const UnkWeaponModelPart_8006465C *partDesc) {
    part->m_motionCount = partDesc->field_0x14;
    part->m_motions.reset(new MotionEntry[part->m_motionCount]);
    if (part->m_motionCount > 0) {
        UnkResourceManager_800122D4 *resMgr = UnkResourceManager_800122D4::Instance();
        for (int i = 0; i < part->m_motionCount; ++i) {
            const UnkWeaponModelSubPart_80063828 *subPart = &partDesc->field_0x10[i];
            if (subPart->field_0x0 < 0) {
                part->m_motions[i].m_motionId = 0xFFFF;
            } else {
                part->m_motions[i].m_motionId =
                    resMgr->GetMotionId(resourceKey, subPart->field_0x0);
                part->m_motions[i].m_motionId += subPart->field_0x4;
            }
            part->m_motions[i].m_param = subPart->field_0x8;
        }
        if (partDesc->field_0xC >= 0) {
            part->m_playWork = fn_8041B908(resMgr->GetPackId(resourceKey, partDesc->field_0xC), 1);
            part->m_motionBinding = new Unk80015A7C(part->m_clump, part->m_playWork);
            if (partDesc->field_0x4 >= 0) {
                fn_80415808(part->m_playWork, partDesc->field_0x4, UpdateMotionNodeCallback, part);
            }
        }
        m_motionIndex = -1;
        RequestMotion(0);
    }
}

void UnkModel_8006465C::SetupFrames(const UnkWeaponModelDesc_8006465C *desc) {
    m_frameCount = desc->field_0xC;
    m_frames.reset(new Frame[m_frameCount]);
    for (int i = 0; i < m_frameCount; ++i) {
        m_frames[i].m_frame = fn_80038D24(m_parts[0].m_clump, desc->field_0x8[i]);
    }
}

void UnkModel_8006465C::UpdateFrames() {
    for (int i = 0; i < m_frameCount; ++i) {
        m_frames[i].m_matrix = fn_802C8068(m_frames[i].m_frame);
    }
}

extern "C" Fn8040Matrix34 fn_800635A4(const RwMatrix *matrix) {
    Fn8040Matrix34 dst(matrix->right.x, matrix->up.x, matrix->at.x, matrix->pos.x, matrix->right.y,
                       matrix->up.y, matrix->at.y, matrix->pos.y, matrix->right.z, matrix->up.z,
                       matrix->at.z, matrix->pos.z);
    return dst;
}

void UnkModel_8006465C::UpdateMotionNodeCallback(_stMtnCallbackParam *args) {
    Part *part = static_cast<Part *>(args->argument);
    const RwMatrix *ltm = RwFrameGetLTM(part->m_parentFrame);
    Fn8040Matrix34 matrix = fn_800635A4(ltm);
    if (part->m_scale.x != 1.0f || part->m_scale.y != 1.0f || part->m_scale.z != 1.0f) {
        matrix *= fn_8040B07C(part->m_scale);
    }
    fn_800163F4(args->matrix, &matrix);
}

UnkWeaponModel_800631FC::UnkWeaponModel_800631FC(int resourceKey,
                                                 const UnkWeaponModelDesc_8006465C *desc)
    : field_0x0(new UnkModel_8006465C(resourceKey, boost::weak_ptr<CharInfo>(), desc)) {}

UnkWeaponModel_800631FC::UnkWeaponModel_800631FC(const boost::weak_ptr<CharInfo> &owner,
                                                 const UnkWeaponModelDesc_8006465C *desc)
    : field_0x0(new UnkModel_8006465C(RESOURCE_WEAPON, owner, desc)) {}

UnkWeaponModel_800631FC::UnkWeaponModel_800631FC(const boost::weak_ptr<CharInfo> &owner,
                                                 int resourceKey,
                                                 const UnkWeaponModelDesc_8006465C *desc)
    : field_0x0(new UnkModel_8006465C(resourceKey, owner, desc)) {}

UnkWeaponModel_800631FC::~UnkWeaponModel_800631FC() {}

extern "C" void fn_800632E8(UnkWeaponModel_800631FC *model, const Fn8040Vector3 *position,
                            const UnkRotation3 *rotation) {
    model->field_0x0->SetTransform(position, rotation);
}

extern "C" void fn_800632C4(UnkWeaponModel_800631FC *model, const Fn8040Matrix34 *matrix) {
    model->field_0x0->SetMatrix(matrix);
}

extern "C" void fn_800632A0(UnkWeaponModel_800631FC *model, float dt) {
    model->field_0x0->Update(dt);
}

extern "C" void fn_8006327C(UnkWeaponModel_800631FC *model) {
    model->field_0x0->StopMotion();
}

extern "C" void fn_80063258(UnkWeaponModel_800631FC *model, int arg1) {
    model->field_0x0->RequestMotion(arg1);
}

extern "C" Fn8040Matrix34 *fn_80063234(UnkWeaponModel_800631FC *model, int index) {
    return model->field_0x0->GetFrameMatrix(index);
}

extern "C" void fn_800631FC(UnkWeaponModel_800631FC *model, int partIndex,
                            const Fn8040Vector3 *scale) {
    model->field_0x0->m_parts[partIndex].m_scale = *scale;
}

extern "C" void fn_800631D0(UnkWeaponModel_800631FC *model) {
    model->field_0x0->StartBlink();
}

extern "C" void fn_800631AC(UnkWeaponModel_800631FC *model) {
    model->field_0x0->StopBlink();
}

extern "C" bool fn_80063178(UnkWeaponModel_800631FC *model) {
    return model->field_0x0->IsBlinking();
}

extern "C" void fn_80063154(UnkWeaponModel_800631FC *model) {
    model->field_0x0->Hide();
}

extern "C" void fn_80063130(UnkWeaponModel_800631FC *model) {
    model->field_0x0->Show();
}

extern "C" void fn_8006310C(UnkWeaponModel_800631FC *model,
                            const Unk801A35ACParameters *parameters) {
    model->field_0x0->SetMaterialParams(parameters);
}
