#include "Game/WeaponModel.h"

#include "Game/CharInfo.h"
#include "Game/SetClumpWorld.h"
#include "Game/Task.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/MotionUtility.h"
#include "Game/ClumpUtility.h"
#include "Game/UpdateClumpUVAnim.h"
#include "Game/MaterialParam.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/MotionControl.h"
#include "boost/scoped_array.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace {

/* Default material parameters applied to every part clump after creation (USA (GUPE8P)
 * 0x80575EA8; name inferred). */
MaterialParam s_defaultMaterialParams;

} // namespace

/* The clumps, motions and frames of a model (0x24 bytes; USA (GUPE8P) 0x80063508-0x800646E4). The
 * names are inferred except initialize_frame. The pointers that its functions take must not be
 * null, the indexes must be in range, and an owner that still exists needs its m_frameTime; nothing
 * checks this. */
class WeaponModel::Impl {
  public:
    enum Flag { FLAG_HIDDEN = 0, FLAG_BLINKING = 1 };

    /* One motion of a part: its motion id (0xFFFF for none) and the index of the motion that
     * follows it. */
    struct Motion {
        /* 0x0 */ u32 id;
        /* 0x4 */ int next;
    };

    struct Part {
        Part()
            : parentFrame(0), clumpFrame(0), clump(0), motionBinding(0), playWork(0),
              motionCount(0), motions(0) {
            scale.z = 1.0f;
            scale.y = 1.0f;
            scale.x = 1.0f;
        }
        ~Part() {}

        /* 0x00 */ RwFrame *parentFrame; /* the frame that the part follows */
        /* 0x04 */ RwFrame *clumpFrame;  /* the frame of its clump that is put there */
        /* 0x08 */ RpClump *clump;
        /* 0x0C */ MotionBinding *motionBinding;
        /* 0x10 */ _stMtnPlayWork *playWork;
        /* 0x14 */ Vector3 scale;
        /* 0x20 */ int motionCount;
        /* 0x24 */ int nextMotion; /* not read, see WeaponModelMotionDesc */
        /* 0x28 */ boost::scoped_array<Motion> motions;
    };

    struct Frame {
        Frame() {}
        ~Frame() {}

        /* 0x00 */ RwFrame *frame;
        /* 0x04 */ Matrix34 matrix;
    };

    Impl(int resourceKey, const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *desc);
    ~Impl();

    /* The callback for the node nodeId of an animated part: puts the node at the part's parent
     * frame, with the part's scale. */
    static void UpdateMotionNodeCallback(_stMtnCallbackParam *args);

    /* Copies the matrices of the frames. */
    void UpdateFrames();
    /* Looks up the frames of desc. The counterpart in the North American Xbox release (0x26A540)
     * names itself in a message. */
    void initialize_frame(const WeaponModelDesc *desc);
    /* Loads the motions of a part, creates its play work when it has bones, and starts motion 0. */
    void CreateMotions(int resourceKey, Part *part, const WeaponModelPartDesc *partDesc);
    /* Gives every part the default material parameters. */
    void ResetMaterialParams();
    void DestroyParts();
    void CreateParts(int resourceKey, const WeaponModelDesc *desc);
    /* Moves the parts to their frames and advances their motions, at the speed motionSpeed, and
     * their texture animations by dt. */
    void UpdateParts(float dt, float motionSpeed);
    void SetMaterialParam(const MaterialParam *parameters);
    void Show();
    void Hide();
    /* Matching workaround: IsBlinking and StartBlink are inferred. WeaponModel::IsBlinking and
     * WeaponModel::StartBlink call the scoped_ptr's operator-> (USA (GUPE8P) 0x80063184 and
     * 0x800631DC), which the compiler expands when they test or set the flag themselves. */
    bool IsBlinking() const {
        return m_flags.Test(FLAG_BLINKING);
    }
    void StartBlink() {
        m_flags.Set(FLAG_BLINKING);
    }
    void StopBlink();
    Matrix34 *GetFrameMatrix(int index);
    void SetMotion(int motion);
    void EnableMotionLoop();
    void Update(float dt);
    void SetMatrix(const Matrix34 *matrix);
    void SetTransform(const Vector3 *position, const UnkRotation3 *rotation);

    /* 0x00 */ int m_partCount;
    /* 0x04 */ int m_frameCount;
    /* 0x08 */ boost::scoped_array<Part> m_parts;
    /* 0x0C */ boost::scoped_array<Frame> m_frames;
    /* 0x10 */ UnkBitFlagWord<u32> m_flags;
    /* 0x14 */ int m_motion;
    /* 0x18 */ RwFrame *m_rootFrame;
    /* 0x1C */ boost::weak_ptr<CharInfo> m_owner;
};
CHECK_SIZEOF(WeaponModel::Impl::Motion, 0x8);
CHECK_SIZEOF(WeaponModel::Impl::Part, 0x2C);
CHECK_SIZEOF(WeaponModel::Impl::Frame, 0x34);
CHECK_SIZEOF(WeaponModel::Impl, 0x24);

WeaponModel::Impl::Impl(int resourceKey, const boost::weak_ptr<CharInfo> &owner,
                        const WeaponModelDesc *desc)
    : m_parts(0), m_frames(0), m_flags(), m_owner(owner) {
    m_flags.Clear();
    m_motion = 0;
    m_rootFrame = RwFrameCreate();
    CreateParts(resourceKey, desc);
    initialize_frame(desc);
}

WeaponModel::Impl::~Impl() {
    DestroyParts();
    RwFrameDestroy(m_rootFrame);
}

void WeaponModel::Impl::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    RwMatrix *modelling = &m_rootFrame->modelling;
    Matrix34 matrix = Matrix34::Translation(*position);
    matrix.RotateY(rotation->y);
    matrix.RotateX(rotation->x);
    matrix.RotateZ(rotation->z);
    *modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(m_rootFrame);
    UpdateParts(0.0f, 0.0f);
}

void WeaponModel::Impl::SetMatrix(const Matrix34 *matrix) {
    RwMatrix *modelling = &m_rootFrame->modelling;
    *modelling = ToRwMatrix(*matrix);
    RwFrameUpdateObjects(m_rootFrame);
    UpdateParts(0.0f, 0.0f);
}

void WeaponModel::Impl::Update(float dt) {
    if (m_flags.Test(FLAG_BLINKING)) {
        if (lbl_805EE1DC != 0 || (g_gameState.clock.frameCount & 1) == 0) {
            Show();
        } else {
            Hide();
        }
    }
    float motionSpeed;
    if (m_owner.expired()) {
        motionSpeed = g_gameState.frameTime.character.scale;
    } else {
        motionSpeed = m_owner.lock()->GetFrameTime()->scale;
    }
    UpdateParts(dt, motionSpeed);
    UpdateFrames();
}

void WeaponModel::Impl::EnableMotionLoop() {
    for (int i = 0; i < m_partCount; ++i) {
        if (m_parts[i].playWork != 0) {
            stMtnControlWorkFlag(m_parts[i].playWork, 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        }
    }
}

void WeaponModel::Impl::SetMotion(int motion) {
    if (m_motion != motion) {
        m_motion = motion;
        for (int i = 0; i < m_partCount; ++i) {
            Part *part = &m_parts[i];
            if (part->playWork != 0) {
                stMtnRequestSingleMotion(part->playWork,
                                         static_cast<unsigned short>(part->motions[m_motion].id));
                stMtnControlWorkFlag(part->playWork, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
                part->nextMotion = part->motions[m_motion].next;
                if (m_motion == 0) {
                    stMtnControlWorkFlag(part->playWork, 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
                }
            }
        }
    } else {
        for (int i = 0; i < m_partCount; ++i) {
            Part *part = &m_parts[i];
            if (part->playWork != 0) {
                MotionRange range;
                if (MotionResourceGetRange(
                        &range, static_cast<unsigned short>(part->motions[m_motion].id)) != 0) {
                    stMtnRequestCurrentFrame(part->playWork, 0, range.startFrame);
                }
            }
        }
    }
}

Matrix34 *WeaponModel::Impl::GetFrameMatrix(int index) {
    if (index < m_frameCount) {
        return &m_frames[index].matrix;
    }
    return &m_frames[0].matrix;
}

void WeaponModel::Impl::StopBlink() {
    m_flags.Reset(FLAG_BLINKING);
    if (m_flags.Test(FLAG_HIDDEN)) {
        Show();
    }
}

void WeaponModel::Impl::Hide() {
    if (!m_flags.Test(FLAG_HIDDEN)) {
        for (int i = 0; i < m_partCount; ++i) {
            if (m_parts[i].clump != 0) {
                objRpClumpForAllAtomicsToHide(m_parts[i].clump);
            }
        }
        m_flags.Set(FLAG_HIDDEN);
    }
}

void WeaponModel::Impl::Show() {
    if (m_flags.Test(FLAG_HIDDEN)) {
        for (int i = 0; i < m_partCount; ++i) {
            if (m_parts[i].clump != 0) {
                objRpClumpForAllAtomicsToRender(m_parts[i].clump);
            }
        }
        m_flags.Reset(FLAG_HIDDEN);
    }
}

void WeaponModel::Impl::SetMaterialParam(const MaterialParam *parameters) {
    for (int i = 0; i < m_partCount; ++i) {
        if (m_parts[i].clump != 0) {
            SetClumpMaterialParam(m_parts[i].clump, parameters);
        }
    }
}

void WeaponModel::Impl::UpdateParts(float dt, float motionSpeed) {
    for (int i = 0; i < m_partCount; ++i) {
        Part *part = &m_parts[i];
        if (part->clump != 0) {
            if (part->playWork != 0) {
                Matrix34 matrix;
                const RwMatrix *ltm = RwFrameGetLTM(part->parentFrame);
                RwMatrixToMotionMatrix(&matrix, ltm);
                stMtnSetMatrix(part->playWork, &matrix);
                stMtnRequestFrameSpeed(part->playWork, 0, motionSpeed);
                stMtnUpdatePlayWork(part->playWork);
                if (part->motionBinding != 0) {
                    part->motionBinding->Update();
                }
            } else if (part->clumpFrame != 0) {
                RwMatrix *modelling = &part->clumpFrame->modelling;
                *modelling = *RwFrameGetLTM(part->parentFrame);
                if (part->scale.x != 1.0f || part->scale.y != 1.0f || part->scale.z != 1.0f) {
                    RwV3d scale;
                    scale.x = part->scale.x;
                    scale.y = part->scale.y;
                    scale.z = part->scale.z;
                    RwMatrixScale(modelling, &scale, rwCOMBINEPRECONCAT);
                }
                RwFrameUpdateObjects(part->clumpFrame);
            }
            if (dt != 0.0f) {
                UpdateClumpUVAnim(part->clump, dt, -1.0f);
            }
        }
    }
}

void WeaponModel::Impl::CreateParts(int resourceKey, const WeaponModelDesc *desc) {
    m_partCount = desc->partCount;
    m_parts.reset(new Part[m_partCount]);
    ResourceManager *resMgr = ResourceManager::Instance();
    LandManager *worldMgr = LandManager::Instance();
    for (int i = 0; i < desc->partCount; ++i) {
        const WeaponModelPartDesc *partDesc = &desc->parts[i];
        Part *part = &m_parts[i];
        RpClump *srcClump =
            static_cast<RpClump *>(resMgr->GetData(resourceKey, partDesc->clumpResourceIndex));
        if (srcClump != 0) {
            part->clump = RpClumpClone(srcClump);
            WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(part->clump));
            objClumpHierarchyAttach(part->clump);
            SetClumpWorld(worldMgr->GetWorld(worldIndex), part->clump);
            if (partDesc->parentNodeId >= 0) {
                part->parentFrame =
                    objClumpGetFrameFromNodeID(m_parts[0].clump, partDesc->parentNodeId);
            }
            if (part->parentFrame == 0) {
                part->parentFrame = m_rootFrame;
            }
            if (partDesc->nodeId >= 0) {
                part->clumpFrame = objClumpGetFrameFromNodeID(part->clump, partDesc->nodeId);
            }
            if (part->clumpFrame == 0) {
                part->clumpFrame =
                    RwFrameGetRoot(static_cast<RwFrame *>(part->clump->object.parent));
            }
        }
        CreateMotions(resourceKey, part, partDesc);
    }
    ResetMaterialParams();
}

void WeaponModel::Impl::DestroyParts() {
    for (int i = 0; i < m_partCount; ++i) {
        Part *part = &m_parts[i];
        if (part->motionBinding != 0) {
            delete part->motionBinding;
        }
        if (part->playWork != 0) {
            stMtnDestroyPlayWork(part->playWork);
        }
        part->motionBinding = 0;
        part->playWork = 0;
        if (part->clump != 0) {
            RpWorld *world = RpClumpGetWorld(part->clump);
            if (world != 0) {
                RpWorldRemoveClump(world, part->clump);
            }
            RpClumpDestroy(part->clump);
        }
    }
}

void WeaponModel::Impl::ResetMaterialParams() {
    SetMaterialParam(&s_defaultMaterialParams);
}

void WeaponModel::Impl::CreateMotions(int resourceKey, Part *part,
                                      const WeaponModelPartDesc *partDesc) {
    part->motionCount = partDesc->motionCount;
    part->motions.reset(new Motion[part->motionCount]);
    if (part->motionCount > 0) {
        ResourceManager *resMgr = ResourceManager::Instance();
        for (int i = 0; i < part->motionCount; ++i) {
            const WeaponModelMotionDesc *motionDesc = &partDesc->motions[i];
            if (motionDesc->resourceIndex < 0) {
                part->motions[i].id = 0xFFFF;
            } else {
                part->motions[i].id = resMgr->GetMotionId(resourceKey, motionDesc->resourceIndex);
                part->motions[i].id += motionDesc->motionOffset;
            }
            part->motions[i].next = motionDesc->nextMotion;
        }
        if (partDesc->boneResourceIndex >= 0) {
            part->playWork =
                stMtnCreatePlayWork(resMgr->GetBoneId(resourceKey, partDesc->boneResourceIndex), 1);
            part->motionBinding = new MotionBinding(part->clump, part->playWork);
            if (partDesc->nodeId >= 0) {
                stMtnSetNodeCallback(part->playWork, partDesc->nodeId, UpdateMotionNodeCallback,
                                     part);
            }
        }
        m_motion = -1;
        SetMotion(0);
    }
}

void WeaponModel::Impl::initialize_frame(const WeaponModelDesc *desc) {
    m_frameCount = desc->nodeCount;
    m_frames.reset(new Frame[m_frameCount]);
    for (int i = 0; i < m_frameCount; ++i) {
        m_frames[i].frame = objClumpGetFrameFromNodeID(m_parts[0].clump, desc->nodeIds[i]);
    }
}

void WeaponModel::Impl::UpdateFrames() {
    for (int i = 0; i < m_frameCount; ++i) {
        m_frames[i].matrix = fn_802C8068(m_frames[i].frame);
    }
}

Matrix34 ToMatrix34(const RwMatrix *matrix) {
    Matrix34 dst(matrix->right.x, matrix->up.x, matrix->at.x, matrix->pos.x, matrix->right.y,
                 matrix->up.y, matrix->at.y, matrix->pos.y, matrix->right.z, matrix->up.z,
                 matrix->at.z, matrix->pos.z);
    return dst;
}

void WeaponModel::Impl::UpdateMotionNodeCallback(_stMtnCallbackParam *args) {
    Part *part = static_cast<Part *>(args->argument);
    const RwMatrix *ltm = RwFrameGetLTM(part->parentFrame);
    Matrix34 matrix = ToMatrix34(ltm);
    if (part->scale.x != 1.0f || part->scale.y != 1.0f || part->scale.z != 1.0f) {
        matrix *= Matrix34::Scaling(part->scale);
    }
    Matrix34ToMotionMatrix(args->matrix, &matrix);
}

WeaponModel::WeaponModel(int resourceKey, const WeaponModelDesc *desc)
    : m_impl(new Impl(resourceKey, boost::weak_ptr<CharInfo>(), desc)) {}

WeaponModel::WeaponModel(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *desc)
    : m_impl(new Impl(RESOURCE_WEAPON, owner, desc)) {}

WeaponModel::WeaponModel(const boost::weak_ptr<CharInfo> &owner, int resourceKey,
                         const WeaponModelDesc *desc)
    : m_impl(new Impl(resourceKey, owner, desc)) {}

WeaponModel::~WeaponModel() {}

void WeaponModel::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

void WeaponModel::SetMatrix(const Matrix34 *matrix) {
    m_impl->SetMatrix(matrix);
}

void WeaponModel::Update(float dt) {
    m_impl->Update(dt);
}

void WeaponModel::EnableMotionLoop() {
    m_impl->EnableMotionLoop();
}

void WeaponModel::SetMotion(int motion) {
    m_impl->SetMotion(motion);
}

Matrix34 *WeaponModel::GetFrameMatrix(int index) {
    return m_impl->GetFrameMatrix(index);
}

void WeaponModel::SetPartScale(int partIndex, const Vector3 *scale) {
    m_impl->m_parts[partIndex].scale = *scale;
}

void WeaponModel::StartBlink() {
    m_impl->StartBlink();
}

void WeaponModel::StopBlink() {
    m_impl->StopBlink();
}

bool WeaponModel::IsBlinking() {
    return m_impl->IsBlinking();
}

void WeaponModel::Hide() {
    m_impl->Hide();
}

void WeaponModel::Show() {
    m_impl->Show();
}

void WeaponModel::SetMaterialParam(const MaterialParam *parameters) {
    m_impl->SetMaterialParam(parameters);
}
