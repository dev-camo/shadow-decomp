/* Boss::Diablon::Parts::ModelBase (class name from RTTI) and the model object it owns. The file
 * name and the model's class, method and member names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/DiablonPartsModelBase.h"

#include "Game/Diablon.h"
#include "Game/MotionUtility.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/ResourceManager.h"
#include "Game/MotionBinding.h"
#include "Game/LandManager.h"
#include "Game/ClumpUtility.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_801A35AC.h"
#include "Game/MotionControl.h"
#include "Game/fn_8040_vector_types.h"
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
class Boss::Diablon::Parts::UnkDiablonModel_802DB4D0 {
  public:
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

    UnkDiablonModel_802DB4D0(const boost::shared_ptr<Diablon> &diablon,
                             const UnkDiablonModelDesc_80501B38 *desc);
    ~UnkDiablonModel_802DB4D0();

    Matrix34 *GetFrameMatrix(int index);
    void Update();
    void PlayBlend(int motion, int blendMotion, float frames);
    void fn_802DB204(int motion, int arg);

    /* Plays motion when it is below motionCount and there is a motion player (motion must not be
     * negative): clears flag 18 and forgets the current motion when flag 18 is set, aborts the
     * blend of player id 0 and clears flag 17 when flag 17 is set, then, unless motion is the
     * current one, requests it on player id 0 (blended in over frames, with a blend prepared for
     * target 0, when frames is above 1) and copies its field_0x4. A negative entry requests no
     * motion (0xFFFF); otherwise the id is m_motionBase plus the entry, truncated to 16 bits.
     * Matching workaround: an inline member whose name and boundary are inferred; the original
     * has no out-of-line copy. Its body appears three times (0x802DA8A8, 0x802DB05C, 0x802DB550),
     * and ModelBase::fn_802DA880 calls scoped_ptr's operator-> out of line (0x802DA8A4) before
     * it, which this compiler does only for the object of an inline call that is a whole
     * statement; with the body written out in fn_802DA880 the function has another size
     * (measured). Revisit when the original's model class is found. */
    void PlayMotion(int motion, float frames) {
        if (motion < m_motionCount && m_player != 0) {
            if (m_flags.Test(18)) {
                m_flags.Reset(18);
                m_motion = -1;
            }
            if (m_flags.Test(17)) {
                stMtnAbortBlend(m_player, 0);
                m_flags.Reset(17);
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
     * while flag 17 is set and from player id 0 otherwise. Without a motion player (Head and
     * ChargeMeter have none) every query returns 0, so flags 0 to 15 are cleared.
     * Matching workaround: an inline member whose name and boundary are inferred, for the same
     * reason as PlayMotion: ModelBase::Update calls scoped_ptr's operator-> out of line
     * (0x802DAA18) for this part only, and written out in Update the loop gives another size
     * (measured). Revisit with PlayMotion. */
    void CopyWorkFlags() {
        int playerId = m_flags.Test(17) ? 1 : 0;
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
    /* 0x28 */ const UnkDiablonModelMotion_80501A2C *m_motions; /* borrowed from the description */
    /* 0x2C */ s32 m_frameCount;
    /* 0x30 */ boost::scoped_array<Frame> m_frames;
    /* 0x34 */ UnkBitFlags_80014E04 m_flags;

  private:
    void CreateClump(const UnkDiablonModelDesc_80501B38 *desc);
    void UpdateTransform();
    void CreateMotion(const UnkDiablonModelDesc_80501B38 *desc);
    void UpdateFrames();
    void initialize_frame(const UnkDiablonModelDesc_80501B38 *desc);
    void fn_802DABEC();
};
CHECK_SIZEOF(Boss::Diablon::Parts::UnkDiablonModel_802DB4D0::Frame, 0x34);
CHECK_SIZEOF(Boss::Diablon::Parts::UnkDiablonModel_802DB4D0, 0x38);

namespace Boss {
namespace Diablon {
namespace Parts {

/* Creates the clump, the motion player and the frame list, then starts motion 0. */
UnkDiablonModel_802DB4D0::UnkDiablonModel_802DB4D0(const boost::shared_ptr<Diablon> &diablon,
                                                   const UnkDiablonModelDesc_80501B38 *desc)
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

UnkDiablonModel_802DB4D0::~UnkDiablonModel_802DB4D0() {
    fn_802DABEC();
    if (m_motionBinding != 0) {
        delete m_motionBinding;
    }
    if (m_player != 0) {
        stMtnDestroyPlayWork(m_player);
    }
    m_motionBinding = 0;
    m_player = 0;
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* index is not checked: it must be in [0, m_frameCount). */
Matrix34 *UnkDiablonModel_802DB4D0::GetFrameMatrix(int index) {
    return &m_frames[index].matrix;
}

void UnkDiablonModel_802DB4D0::Update() {
    UpdateTransform();
    UpdateFrames();
}

/* Clones the clump of desc->field_0x0 from the diablon's resources, puts the clone in the world
 * that its world attribute selects and gives it the diablon's parameters (SetClumpMaterialParam),
 * so the diablon must outlive it. GetWorldIndex does not check the attribute, which
 * GetClumpWorldParm reads; a clump without one goes to the world WORLD_O. A missing resource leaves
 * the model without a clump; the clone itself is not checked. */
void UnkDiablonModel_802DB4D0::CreateClump(const UnkDiablonModelDesc_80501B38 *desc) {
    ResourceManager *resources = ResourceManager::Instance();
    LandManager *worlds = LandManager::Instance();
    m_clump = static_cast<RpClump *>(resources->GetData(m_diablon->field_0x84, desc->field_0x0));
    if (m_clump != 0) {
        m_clump = RpClumpClone(m_clump);
        objClumpHierarchyAttach(m_clump);
        WorldIndex worldIndex = GetWorldIndex(GetClumpWorldParm(m_clump));
        SetClumpWorld(worlds->GetWorld(worldIndex), m_clump);
        SetClumpMaterialParam(m_clump, &m_diablon->m_materialParam);
    }
}

/* Unless flag 18 is set: aborts the blend of player id 0 when flag 17 is set, prepares a blend with
 * target 2 and ignores the result, requests motion on player id 0, passes arg to
 * stMtnRequestNodeBlendRatio, sets the frame speed to the diablon's speed and sets flag 17. Without
 * a motion player the motion calls do nothing, but flag 17 is still set. motion indexes the motion
 * table unchecked: it must be in [0, m_motionCount). The diablon's field_0x60 must point at two
 * readable floats. */
void UnkDiablonModel_802DB4D0::fn_802DB204(int motion, int arg) {
    if (!m_flags.Test(18)) {
        if (m_flags.Test(17)) {
            stMtnAbortBlend(m_player, 0);
        }
        stMtnPrepareBlendWithTarget(m_player, ST_MTN_BLEND_TYPE_PARA, -1, -1);
        stMtnRequestSingleMotion(m_player, m_motionBase + m_motions[motion].motion);
        stMtnControlWorkFlag(m_player, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
        stMtnRequestBlendRatio(m_player, 0, 0.0f);
        stMtnRequestNodeBlendRatio(m_player, 0, arg, 0.0f, 1.0f);
        stMtnRequestFrameSpeed(m_player, 0, m_diablon->field_0x60[1]);
        m_flags.Set(17);
    }
}

/* Plays motion as PlayMotion does, then, when a blend with target 1 can be prepared, requests
 * blendMotion on player id 0 and sets flag 18. Without a motion player the preparation fails and
 * nothing more happens. blendMotion indexes the motion table unchecked: it must then be in
 * [0, m_motionCount). */
void UnkDiablonModel_802DB4D0::PlayBlend(int motion, int blendMotion, float frames) {
    PlayMotion(motion, frames);
    if (stMtnPrepareBlendWithTarget(m_player, ST_MTN_BLEND_TYPE_SYNC, -1, -1) != 0) {
        stMtnRequestSingleMotion(m_player, m_motionBase + m_motions[blendMotion].motion);
        stMtnControlWorkFlag(m_player, 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
        m_flags.Set(18);
    }
}

/* Moves the clump to the root matrix: an animated clump through its motion player, advanced at
 * the diablon's speed, the others through their root frame. The diablon's field_0x60 must point
 * at two readable floats while there is a motion player. */
void UnkDiablonModel_802DB4D0::UpdateTransform() {
    if (m_clump != 0 && m_rootMatrix != 0) {
        RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(m_clump->object.parent));
        if (m_player != 0) {
            Matrix34 matrix;
            Matrix34ToMotionMatrix(&matrix, m_rootMatrix);
            stMtnSetMatrix(m_player, &matrix);
            stMtnRequestFrameSpeed(m_player, 0, m_diablon->field_0x60[1]);
            stMtnUpdatePlayWork(m_player);
            if (m_motionBinding != 0) {
                m_motionBinding->Update();
            }
        } else {
            root->modelling = ToRwMatrix(*m_rootMatrix);
            RwFrameUpdateObjects(root);
        }
    }
}

/* Reads the motion table of desc and, when desc->field_0x4 is not negative, creates the motion
 * player and its motion binding. The binding needs a valid clump and player (its constructor
 * deletes itself on null input), and stMtnCreatePlayWork returns null when the motion data is
 * missing, so the clump and the motion resource must then exist. The allocations are not
 * checked. */
void UnkDiablonModel_802DB4D0::CreateMotion(const UnkDiablonModelDesc_80501B38 *desc) {
    ResourceManager *resources = ResourceManager::Instance();
    m_motionBase = resources->GetMotionId(m_diablon->field_0x84, 0xC) - 1;
    m_motionCount = desc->motionCount;
    m_motions = desc->motions;
    if (desc->field_0x4 >= 0) {
        m_player =
            stMtnCreatePlayWork(resources->GetBoneId(m_diablon->field_0x84, desc->field_0x4), 2);
        m_motionBinding = new MotionBinding(m_clump, m_player);
    }
}

/* Copies each listed frame's matrix. Every listed frame must have been found in the clump. */
void UnkDiablonModel_802DB4D0::UpdateFrames() {
    for (int i = 0; i < m_frameCount; i++) {
        m_frames[i].matrix = fn_802C8068(m_frames[i].frame);
    }
}

/* Looks up the description's node ids in the clump, which must exist when there are any. Its
 * counterpart in the North American Xbox release (0x10D0F0) names itself in a message. */
void UnkDiablonModel_802DB4D0::initialize_frame(const UnkDiablonModelDesc_80501B38 *desc) {
    m_frameCount = desc->nodeCount;
    m_frames.reset(new Frame[m_frameCount]);
    for (int i = 0; i < m_frameCount; i++) {
        m_frames[i].frame = objClumpGetFrameFromNodeID(m_clump, desc->nodeIds[i]);
    }
}

/* The same copy as UpdateFrames; the destructor calls it, with the same requirement. */
void UnkDiablonModel_802DB4D0::fn_802DABEC() {
    for (int i = 0; i < m_frameCount; i++) {
        m_frames[i].matrix = fn_802C8068(m_frames[i].frame);
    }
}

/* The model's allocation is not checked; every member below uses the model. */
ModelBase::ModelBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon,
                     const UnkDiablonModelDesc_80501B38 *desc, Matrix34 *rootMatrix)
    : PartsBase(parent, name, diablon), m_model(new UnkDiablonModel_802DB4D0(diablon, desc)) {
    if (rootMatrix != 0) {
        fn_802DA7DC(rootMatrix);
    }
}

ModelBase::~ModelBase() {}

void ModelBase::Update(float dt) {
    m_model->Update();
    m_model->CopyWorkFlags();
}

void ModelBase::fn_802DA880(int motion, float frames) {
    m_model->PlayMotion(motion, frames);
}

void ModelBase::fn_802DA85C(int motion, int arg) {
    m_model->fn_802DB204(motion, arg);
}

void ModelBase::fn_802DA838(int motion, int blendMotion, float frames) {
    m_model->PlayBlend(motion, blendMotion, frames);
}

void ModelBase::fn_802DA80C(float ratio) {
    stMtnRequestBlendRatio(m_model->m_player, 0, ratio);
}

int ModelBase::fn_802DA800() {
    return m_model->m_motion;
}

_stMtnPlayWork *ModelBase::fn_802DA7F4() {
    return m_model->m_player;
}

Matrix34 *ModelBase::fn_802DA7E8() {
    return m_model->m_rootMatrix;
}

void ModelBase::fn_802DA7DC(Matrix34 *rootMatrix) {
    m_model->m_rootMatrix = rootMatrix;
}

Matrix34 *ModelBase::GetFrameMatrix(int index) {
    return m_model->GetFrameMatrix(index);
}

UnkBitFlags_80014E04 *ModelBase::fn_802DA7AC() {
    return &m_model->m_flags;
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
