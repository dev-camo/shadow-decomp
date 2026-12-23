/* Boss::Diablon::Parts::ModelBase (class name from RTTI) and the model object it owns. The file
 * name and the model's class, method and member names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/DiablonPartsModelBase.h"

#include "Game/Diablon.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_80169350.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_804157E8_motion_control.h"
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
    /* One frame of the description's frame list with a copy of its matrix (0x34 bytes; the
     * constructor at 0x802DADE4 is implicit). The array allocation passes a destructor
     * (0x802DADA8), although no member has one, so the class declares it.
     * Matching workaround: the empty destructor, as for the vehicle model's joints
     * (UnkModel_8022F058.cpp): without it the array is allocated without a destructor. Revisit
     * if Node turns out to have a member or base with a destructor. */
    struct Node {
        ~Node() {}

        /* 0x00 */ RwFrame *frame;
        /* 0x04 */ Matrix34 matrix;
    };

    UnkDiablonModel_802DB4D0(const boost::shared_ptr<Diablon> &diablon,
                             const UnkDiablonModelDesc_80501B38 *desc);
    ~UnkDiablonModel_802DB4D0();

    Matrix34 *GetNodeMatrix(int index);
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
                    stMtnPrepareBlendWithTarget(m_player, MOTION_BLEND_TIMED, -1, -1);
                    stMtnRequestBlendFrame(m_player, 0, frames);
                }
                stMtnRequestBlendRatio(m_player, 0, 0.0f);
                if (m_motions[m_motion].motion < 0) {
                    fn_80417568(m_player, 0xFFFF);
                } else {
                    fn_80417568(m_player, m_motionBase + m_motions[m_motion].motion);
                }
                stMtnControlWorkFlag(m_player, 0, 0xB, 0);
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
            if (stMtnControlWorkFlag(m_player, playerId, i, 1) != 0) {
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
    /* 0x14 */ Unk80015A7C *m_anim;
    /* 0x18 */ s32 m_motion; /* the current motion, or -1 */
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ s32 m_motionBase;
    /* 0x24 */ s32 m_motionCount;
    /* 0x28 */ const UnkDiablonModelMotion_80501A2C *m_motions; /* borrowed from the description */
    /* 0x2C */ s32 m_nodeCount;
    /* 0x30 */ boost::scoped_array<Node> m_nodes;
    /* 0x34 */ UnkBitFlags_80014E04 m_flags;

  private:
    void CreateClump(const UnkDiablonModelDesc_80501B38 *desc);
    void UpdateTransform();
    void CreateMotion(const UnkDiablonModelDesc_80501B38 *desc);
    void UpdateNodes();
    void CreateNodes(const UnkDiablonModelDesc_80501B38 *desc);
    void fn_802DABEC();
};
CHECK_SIZEOF(Boss::Diablon::Parts::UnkDiablonModel_802DB4D0::Node, 0x34);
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
    m_anim = 0;
    m_motion = -1;
    field_0x1C = 0;
    m_motionBase = 0;
    m_motionCount = 0;
    m_motions = 0;
    m_nodeCount = 0;
    CreateClump(desc);
    CreateMotion(desc);
    CreateNodes(desc);
    /* The frames value is inferred: any value not above 1 gives the same code. */
    PlayMotion(0, 0.0f);
}

/* Matching workaround: auto_inline around this destructor keeps
 * boost::checked_delete<UnkDiablonModel_802DB4D0> out of line in scoped_ptr's destructor under
 * -inline noauto (same pattern as DiablonExecuter.cpp and UnkModel_8022F058.cpp). Revisit if a
 * cleaner inline trigger is found. */
#pragma auto_inline on
UnkDiablonModel_802DB4D0::~UnkDiablonModel_802DB4D0() {
    fn_802DABEC();
    if (m_anim != 0) {
        delete m_anim;
    }
    if (m_player != 0) {
        fn_8041B884(m_player);
    }
    m_anim = 0;
    m_player = 0;
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
    }
}
#pragma auto_inline reset

/* index is not checked: it must be in [0, m_nodeCount). */
Matrix34 *UnkDiablonModel_802DB4D0::GetNodeMatrix(int index) {
    return &m_nodes[index].matrix;
}

void UnkDiablonModel_802DB4D0::Update() {
    UpdateTransform();
    UpdateNodes();
}

/* Clones the clump of desc->field_0x0 from the diablon's resources, puts the clone in the world
 * that its world attribute selects and gives it the diablon's parameters (fn_80038198), so the
 * diablon must outlive it. fn_80169364 reads the attribute (0 when the clump has none), and
 * fn_80169350 maps it through a 14-entry table without a check, so it must be in [0, 13]; no
 * attribute selects world 4. A missing resource leaves the model without a clump; the clone
 * itself is not checked. */
void UnkDiablonModel_802DB4D0::CreateClump(const UnkDiablonModelDesc_80501B38 *desc) {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    UnkManager_8003A840 *worlds = UnkManager_8003A840::Instance();
    m_clump = static_cast<RpClump *>(resources->GetData(m_diablon->field_0x84, desc->field_0x0));
    if (m_clump != 0) {
        m_clump = fn_80457090(m_clump);
        fn_80038C84(m_clump);
        int worldIndex = fn_80169350(fn_80169364(m_clump));
        SetClumpWorld(worlds->GetWorld(worldIndex), m_clump);
        fn_80038198(m_clump, &m_diablon->field_0x98);
    }
}

/* Unless flag 18 is set: aborts the blend of player id 0 when flag 17 is set, prepares a blend
 * with target 2 and ignores the result, requests motion on player id 0, passes arg to
 * fn_80415F98, sets the frame speed to the diablon's speed and sets flag 17. Without a motion
 * player the motion calls do nothing, but flag 17 is still set. motion indexes the motion table
 * unchecked: it must be in [0, m_motionCount). The diablon's field_0x60 must point at two
 * readable floats. */
void UnkDiablonModel_802DB4D0::fn_802DB204(int motion, int arg) {
    if (!m_flags.Test(18)) {
        if (m_flags.Test(17)) {
            stMtnAbortBlend(m_player, 0);
        }
        stMtnPrepareBlendWithTarget(m_player, MOTION_BLEND_RATIO, -1, -1);
        fn_80417568(m_player, m_motionBase + m_motions[motion].motion);
        stMtnControlWorkFlag(m_player, 0, 0xB, 0);
        stMtnRequestBlendRatio(m_player, 0, 0.0f);
        fn_80415F98(m_player, 0, arg, 0.0f, 1.0f);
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
    if (stMtnPrepareBlendWithTarget(m_player, MOTION_BLEND_SYNCHRONIZED, -1, -1) != 0) {
        fn_80417568(m_player, m_motionBase + m_motions[blendMotion].motion);
        stMtnControlWorkFlag(m_player, 0, 0xB, 0);
        m_flags.Set(18);
    }
}

/* Moves the clump to the root matrix: an animated clump through its motion player, advanced at
 * the diablon's speed, the others through their root frame. The diablon's field_0x60 must point
 * at two readable floats while there is a motion player. */
void UnkDiablonModel_802DB4D0::UpdateTransform() {
    if (m_clump != 0 && m_rootMatrix != 0) {
        RwFrame *root = fn_804872D8(static_cast<RwFrame *>(m_clump->object.parent));
        if (m_player != 0) {
            Matrix34 matrix;
            fn_800163F4(&matrix, m_rootMatrix);
            fn_804172D8(m_player, &matrix);
            stMtnRequestFrameSpeed(m_player, 0, m_diablon->field_0x60[1]);
            fn_80415EA4(m_player);
            if (m_anim != 0) {
                m_anim->fn_800159AC();
            }
        } else {
            root->modelling = fn_800591F0(*m_rootMatrix);
            fn_8048722C(root);
        }
    }
}

/* Reads the motion table of desc and, when desc->field_0x4 is not negative, creates the motion
 * player and its frame binding. The binding needs a valid clump and player (its constructor
 * deletes itself on null input), and fn_8041B908 returns null when the motion data is missing,
 * so the clump and the motion resource must then exist. The allocations are not checked. */
void UnkDiablonModel_802DB4D0::CreateMotion(const UnkDiablonModelDesc_80501B38 *desc) {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    m_motionBase = resources->GetMotionId(m_diablon->field_0x84, 0xC) - 1;
    m_motionCount = desc->motionCount;
    m_motions = desc->motions;
    if (desc->field_0x4 >= 0) {
        m_player = fn_8041B908(resources->GetPackId(m_diablon->field_0x84, desc->field_0x4), 2);
        m_anim = new Unk80015A7C(m_clump, m_player);
    }
}

/* Copies each listed frame's matrix. Every listed frame must have been found in the clump. */
void UnkDiablonModel_802DB4D0::UpdateNodes() {
    for (int i = 0; i < m_nodeCount; i++) {
        m_nodes[i].matrix = fn_802C8068(m_nodes[i].frame);
    }
}

/* Looks up the description's frame ids in the clump, which must exist when there are any. */
void UnkDiablonModel_802DB4D0::CreateNodes(const UnkDiablonModelDesc_80501B38 *desc) {
    m_nodeCount = desc->frameCount;
    m_nodes.reset(new Node[m_nodeCount]);
    for (int i = 0; i < m_nodeCount; i++) {
        m_nodes[i].frame = fn_80038D24(m_clump, desc->frameIds[i]);
    }
}

/* The same copy as UpdateNodes; the destructor calls it, with the same requirement. */
void UnkDiablonModel_802DB4D0::fn_802DABEC() {
    for (int i = 0; i < m_nodeCount; i++) {
        m_nodes[i].matrix = fn_802C8068(m_nodes[i].frame);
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

Matrix34 *ModelBase::fn_802DA7B8(int index) {
    return m_model->GetNodeMatrix(index);
}

UnkBitFlags_80014E04 *ModelBase::fn_802DA7AC() {
    return &m_model->m_flags;
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
