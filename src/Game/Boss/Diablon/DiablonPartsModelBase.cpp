/* Boss::Diablon::Parts::ModelBase (class name from RTTI) and Boss::Diablon::Parts::Model (class
 * name from the North American Xbox release message "Model initialize_frame()", 0x10D0F0). The
 * file name and the remaining method and member names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/Diablon/DiablonPartsModelBase.h"
#include "Game/Boss/BossFile.h"

#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/System/BitSet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/LandManager.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Gadget/GadgetUserData.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_array.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The model of a ModelBase (0x38 bytes; constructor USA (GUPE8P) 0x802DB4D0, destructor
 * 0x802DB410): the clump cloned from the diablon's resources, its motion player and the frames
 * that the description lists. */
class Boss::Diablon::Parts::Model {
  public:
    /* Bits in m_flags above the 16 copied motion work flags (names inferred). */
    enum Flag { FLAG_NODE_BLEND = 17, FLAG_SYNC_BLEND = 18 };

    /* One frame of the description's list with a copy of its matrix (0x34 bytes; the
     * constructor at 0x802DADE4 is implicit). The array allocation passes a destructor
     * (0x802DADA8), although no member has one, so the class declares it.
     * Matching workaround: the empty destructor, as for the vehicle model's frames
     * (VehicleModel.cpp): without it the array is allocated without a destructor. Revisit
     * if Frame turns out to have a member or base with a destructor. */
    struct Frame {
        ~Frame() {}

        /* 0x00 */ RwFrame *frame;
        /* 0x04 */ Matrix34 matrix;
    };

    Model(const boost::shared_ptr<Diablon> &diablon, const ModelDesc *desc);
    ~Model();

    Matrix34 *GetFrameMatrix(int index);
    void Update();
    void PlayBlend(int motion, int blendMotion, float frames);
    void PlayNodeBlend(int motion, int nodeId);

    /* Plays motion when it is below motionCount and there is a motion player (motion must not be
     * negative): clears FLAG_SYNC_BLEND and forgets the current motion when it is set, aborts the
     * blend of player id 0 and clears FLAG_NODE_BLEND when it is set, then, unless motion is the
     * current one, requests it on player id 0 (blended in over frames with ST_MTN_BLEND_TYPE_TRANS
     * when frames is above 1) and copies its field_0x4. A negative entry requests no motion
     * (0xFFFF); otherwise the id is m_motionBase plus the entry, truncated to 16 bits.
     * Matching workaround: an inline member whose name and boundary are inferred; the original
     * has no out-of-line copy. Its body appears three times (0x802DA8A8, 0x802DB05C, 0x802DB550),
     * and ModelBase::PlayMotion calls scoped_ptr's operator-> out of line (0x802DA8A4) before it,
     * which this compiler does only for the object of an inline call that is a whole statement;
     * with the body written out in ModelBase::PlayMotion the function has another size
     * (measured). Revisit if the original's inline structure is confirmed. */
    void PlayMotion(int motion, float frames) {
        if (motion < m_motionCount && m_player) {
            if (m_flags.Test(FLAG_SYNC_BLEND)) {
                m_flags.Reset(FLAG_SYNC_BLEND);
                m_motion = -1;
            }
            if (m_flags.Test(FLAG_NODE_BLEND)) {
                stMtnAbortBlend(m_player, 0);
                m_flags.Reset(FLAG_NODE_BLEND);
            }
            if (m_motion != motion) {
                m_motion = motion;
                if (frames > 1.0f) {
                    stMtnPrepareBlendWithTarget(m_player, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
                    stMtnRequestBlendFrame(m_player, 0, frames);
                }
                stMtnRequestBlendRatio(m_player, 0, 0.0f);
                if (m_motions[m_motion].motion < 0) {
                    stMtnRequestSingleMotion(m_player, 0xFFFF);
                } else {
                    stMtnRequestSingleMotion(m_player, m_motionBase + m_motions[m_motion].motion);
                }
                stMtnControlWorkFlag(m_player, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
                field_0x1C = m_motions[m_motion].field_0x4;
            }
        }
    }

    /* Copies the work flags 0 to 15 of the motion player into the motion flags, from player id 1
     * while FLAG_NODE_BLEND is set and from player id 0 otherwise. Without a motion player (Head
     * and ChargeMeter have none) every query returns 0, so flags 0 to 15 are cleared.
     * Matching workaround: an inline member whose name and boundary are inferred, for the same
     * reason as PlayMotion: ModelBase::Update calls scoped_ptr's operator-> out of line
     * (0x802DAA18) for this part only, and written out in Update the loop gives another size
     * (measured). Revisit with PlayMotion. */
    void CopyWorkFlags() {
        int playerId = m_flags.Test(FLAG_NODE_BLEND) ? 1 : 0;
        for (int i = 0; i < 16; i++) {
            if (stMtnControlWorkFlag(m_player, playerId, i, ST_MTN_FLAG_CTRL_READ) != 0) {
                m_flags.Set(i);
            } else {
                m_flags.Reset(i);
            }
        }
    }

    /* 0x00 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x08 */ Matrix34 *m_rootMatrix; /* the matrix the model follows, borrowed */
    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ _stMtnPlayWork *m_player;
    /* 0x14 */ MotionBinding *m_motionBinding;
    /* 0x18 */ s32 m_motion; /* the current motion, or -1 */
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ s32 m_motionBase;
    /* 0x24 */ s32 m_motionCount;
    /* 0x28 */ const ModelMotion *m_motions; /* borrowed from the description */
    /* 0x2C */ s32 m_frameCount;
    /* 0x30 */ boost::scoped_array<Frame> m_frames;
    /* 0x34 */ BitSet32 m_flags;

  private:
    void CreateClump(const ModelDesc *desc);
    void UpdateTransform();
    void CreateMotion(const ModelDesc *desc);
    void UpdateFrames();
    void initialize_frame(const ModelDesc *desc);
    void fn_802DABEC();
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Model::Frame, 0x34);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Model::Frame, 0x50);
CHECK_SIZEOF(Boss::Diablon::Parts::Model, 0x38);

namespace Boss {
namespace Diablon {
namespace Parts {

/* Creates the clump, the motion player and the frame list, then starts motion 0. */
Model::Model(const boost::shared_ptr<Diablon> &diablon, const ModelDesc *desc)
    : m_diablon(diablon) {
    m_rootMatrix = 0;
    m_clump = 0;
    m_player = 0;
    m_motionBinding = 0;
    m_motion = -1;
    field_0x1C = 0;
    m_motionBase = 0;
    m_motionCount = 0;
    m_motions = 0;
    m_frameCount = 0;
    CreateClump(desc);
    CreateMotion(desc);
    initialize_frame(desc);
    /* The frames value is inferred: any value not above 1 gives the same code. */
    PlayMotion(0, 0.0f);
}

Model::~Model() {
    fn_802DABEC();
    if (m_motionBinding) {
        delete m_motionBinding;
    }
    if (m_player) {
        stMtnDestroyPlayWork(m_player);
    }
    m_motionBinding = 0;
    m_player = 0;
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* index is not checked: it must be in [0, m_frameCount). */
Matrix34 *Model::GetFrameMatrix(int index) {
    return &m_frames[index].matrix;
}

void Model::Update() {
    UpdateTransform();
    UpdateFrames();
}

/* Clones the clump of desc->clumpResourceId from the diablon's resources, puts the clone in the
 * world that its world attribute selects and gives it the diablon's parameters
 * (SetClumpMaterialParam), so the diablon must outlive it. GetWorldIndex does not check the
 * attribute, which GetClumpWorldParm reads; a clump without one goes to the world WORLD_O. A
 * missing resource leaves the model without a clump; the clone itself is not checked. */
void Model::CreateClump(const ModelDesc *desc) {
    ResourceManager *resources = ResourceManager::Instance();
    LandManager *worlds = LandManager::Instance();
    m_clump =
        static_cast<RpClump *>(resources->GetData(m_diablon->m_resourceKey, desc->clumpResourceId));
    if (m_clump) {
        m_clump = RpClumpClone(m_clump);
        objClumpHierarchyAttach(m_clump);
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
        SetClumpWorld(worlds->GetWorld(worldIndex), m_clump);
        SetClumpMaterialParam(m_clump, &m_diablon->m_materialParam);
    }
}

/* Unless FLAG_SYNC_BLEND is set: aborts the blend of player id 0 when FLAG_NODE_BLEND is set,
 * prepares a ST_MTN_BLEND_TYPE_PARA blend and ignores the result, requests motion on player id 0,
 * passes nodeId to stMtnRequestNodeBlendRatio, sets the frame speed to the diablon's speed and sets
 * FLAG_NODE_BLEND. Without a motion player the motion calls do nothing, but FLAG_NODE_BLEND is
 * still set. motion indexes the motion table unchecked: it must be in [0, m_motionCount). The
 * diablon's m_frameTime must be readable. */
void Model::PlayNodeBlend(int motion, int nodeId) {
    if (m_flags.Test(FLAG_SYNC_BLEND)) {
        return;
    }

    if (m_flags.Test(FLAG_NODE_BLEND)) {
        stMtnAbortBlend(m_player, 0);
    }
    stMtnPrepareBlendWithTarget(m_player, ST_MTN_BLEND_TYPE_PARA, -1, -1);
    stMtnRequestSingleMotion(m_player, m_motionBase + m_motions[motion].motion);
    stMtnControlWorkFlag(m_player, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
    stMtnRequestBlendRatio(m_player, 0, 0.0f);
    stMtnRequestNodeBlendRatio(m_player, 0, nodeId, 0.0f, 1.0f);
    stMtnRequestFrameSpeed(m_player, 0, m_diablon->GetFrameTime()->scale);
    m_flags.Set(FLAG_NODE_BLEND);
}

/* Plays motion as PlayMotion does, then, when a ST_MTN_BLEND_TYPE_SYNC blend can be prepared,
 * requests blendMotion on player id 0 and sets FLAG_SYNC_BLEND. Without a motion player the
 * preparation fails and nothing more happens. blendMotion indexes the motion table unchecked: it
 * must then be in [0, m_motionCount). */
void Model::PlayBlend(int motion, int blendMotion, float frames) {
    PlayMotion(motion, frames);
    if (stMtnPrepareBlendWithTarget(m_player, ST_MTN_BLEND_TYPE_SYNC, -1, -1) != 0) {
        stMtnRequestSingleMotion(m_player, m_motionBase + m_motions[blendMotion].motion);
        stMtnControlWorkFlag(m_player, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
        m_flags.Set(FLAG_SYNC_BLEND);
    }
}

/* Moves the clump to the root matrix: an animated clump through its motion player, advanced at the
 * diablon's speed, the others through their root frame. The diablon's m_frameTime must be readable
 * while there is a motion player. */
void Model::UpdateTransform() {
    if (m_clump && m_rootMatrix) {
        RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
        if (m_player) {
            Matrix34 matrix;
            Matrix34ToMotionMatrix(&matrix, m_rootMatrix);
            stMtnSetMatrix(m_player, &matrix);
            stMtnRequestFrameSpeed(m_player, 0, m_diablon->GetFrameTime()->scale);
            stMtnUpdatePlayWork(m_player);
            if (m_motionBinding) {
                m_motionBinding->Update();
            }
        } else {
            RwMatrix *matrix = &root->modelling;
            *matrix = ToRwMatrix(*m_rootMatrix);
            RwFrameUpdateObjects(root);
        }
    }
}

/* Reads the motion table of desc and, when desc->boneResourceId is not negative, creates the
 * motion player and its motion binding. The binding needs a valid clump and player (its
 * constructor deletes itself on null input), and stMtnCreatePlayWork returns null when the motion
 * data is missing, so the clump and the motion resource must then exist. The allocations are not
 * checked. */
void Model::CreateMotion(const ModelDesc *desc) {
    ResourceManager *resources = ResourceManager::Instance();
    m_motionBase = resources->GetMotionId(m_diablon->m_resourceKey, DiablonFile::DIABLON_MTP) - 1;
    m_motionCount = desc->motionCount;
    m_motions = desc->motions;
    if (desc->boneResourceId >= 0) {
        m_player = stMtnCreatePlayWork(
            resources->GetBoneId(m_diablon->m_resourceKey, desc->boneResourceId), 2);
        m_motionBinding = new MotionBinding(m_clump, m_player);
    }
}

/* Copies each listed frame's matrix. Every listed frame must have been found in the clump. */
void Model::UpdateFrames() {
    for (int i = 0; i < m_frameCount; i++) {
        m_frames[i].matrix = ToMatrix34(m_frames[i].frame);
    }
}

/* Looks up the description's node ids in the clump, which must exist when there are any. Its
 * counterpart in the North American Xbox release (0x10D0F0) names itself in a message. */
void Model::initialize_frame(const ModelDesc *desc) {
    m_frameCount = desc->nodeCount;
    m_frames.reset(new Frame[m_frameCount]);
    for (int i = 0; i < m_frameCount; i++) {
        m_frames[i].frame = objClumpGetFrameFromNodeID(m_clump, desc->nodeIds[i]);
    }
}

/* The same copy as UpdateFrames; the destructor calls it, with the same requirement. */
void Model::fn_802DABEC() {
    for (int i = 0; i < m_frameCount; i++) {
        m_frames[i].matrix = ToMatrix34(m_frames[i].frame);
    }
}

/* The model's allocation is not checked; every member below uses the model. */
ModelBase::ModelBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon,
                     const ModelDesc *desc, Matrix34 *rootMatrix)
    : PartsBase(parent, name, diablon), m_model(new Model(diablon, desc)) {
    if (rootMatrix) {
        SetRootMatrix(rootMatrix);
    }
}

ModelBase::~ModelBase() {}

void ModelBase::Update(float dt) {
    m_model->Update();
    m_model->CopyWorkFlags();
}

void ModelBase::PlayMotion(int motion, float frames) {
    m_model->PlayMotion(motion, frames);
}

void ModelBase::PlayNodeBlend(int motion, int nodeId) {
    m_model->PlayNodeBlend(motion, nodeId);
}

void ModelBase::PlayBlend(int motion, int blendMotion, float frames) {
    m_model->PlayBlend(motion, blendMotion, frames);
}

void ModelBase::SetBlendRatio(float ratio) {
    stMtnRequestBlendRatio(m_model->m_player, 0, ratio);
}

int ModelBase::GetMotion() {
    return m_model->m_motion;
}

_stMtnPlayWork *ModelBase::GetPlayWork() {
    return m_model->m_player;
}

Matrix34 *ModelBase::GetRootMatrix() {
    return m_model->m_rootMatrix;
}

void ModelBase::SetRootMatrix(Matrix34 *rootMatrix) {
    m_model->m_rootMatrix = rootMatrix;
}

Matrix34 *ModelBase::GetFrameMatrix(int index) {
    return m_model->GetFrameMatrix(index);
}

BitSet32 *ModelBase::GetFlags() {
    return &m_model->m_flags;
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
