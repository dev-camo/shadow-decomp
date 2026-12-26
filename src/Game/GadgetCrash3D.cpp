/* The GadgetCrash3D tasks (namespace and class names from RTTI) and their parameter blocks. The file
 * name is inferred from the namespace and the file's place among the Gadget files. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GadgetCrash3D.h"
#include "Game/CharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/SetClumpWorld.h"
#include "Game/SharedConstants.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/ClumpUtility.h"
#include "Game/LandManager.h"
#include "Game/fn_8040CB58.h"
#include "Game/ClumpAttribute.h"
#include "Game/TaskManager.h"
#include "rw/rphanim.h"
#include "rw/rpworld.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The objects at 0x805EF1F0 and 0x805EF1F4 (USA (GUPE8P); placeholder class): fn_8015EF54 deletes
 * them through the virtual destructor in the first slot of a vtable at offset 0. Nothing in the
 * executable stores a non-null value to either pointer, so both stay null. */
class UnkDeletable_8015EF54 {
  public:
    virtual ~UnkDeletable_8015EF54();

  private:
    /* This file only deletes the objects; their construction and copy contract are not
     * recovered, so construction, copying and assignment are declared private and left
     * undefined as safeguards for this view. */
    UnkDeletable_8015EF54();
    UnkDeletable_8015EF54(const UnkDeletable_8015EF54 &);
    UnkDeletable_8015EF54 &operator=(const UnkDeletable_8015EF54 &);
};

namespace GadgetCrash3D {
static RwFrame *GetChildFrameHierarchy(RwFrame *frame, void *data);
static RpAtomic *fn_8015E17C(RpAtomic *atomic, void *frame);
} // namespace GadgetCrash3D

/* The s_ names of this file's statics are inferred from their use in this file. */
static Unk8040CB2C *s_random;
/* The piece timing values that fn_8015F018 sets: a piece's time starts at s_baseTime updates plus
 * up to s_randomTime more. A TObjEffCrash3DChildObj cuts its time to s_blinkTime once it has
 * almost stopped; a TObjEffCrash3DRChildObj blinks for its last m_blinkTime updates (s_blinkTime,
 * or a quarter of its time when that is shorter). */
static int s_baseTime;
static int s_blinkTime;
static float s_randomTime;
static UnkDeletable_8015EF54 *lbl_805EF1F0;
static UnkDeletable_8015EF54 *lbl_805EF1F4;
static UnkEffectParams_8015F4AC *s_crashParams;
static UnkEffectParams_8015F0B8 *s_effectParams;
/* The atomic that fn_8015E17C finds. */
static RpAtomic *lbl_805EF200;

namespace GadgetCrash3D {

const char *TObjEffCrash3D::s_name = "TObjEffCrash3D";
const char *TObjEffCrash3DChildObj::s_name = "TObjEffCrash3DChildObj";
const char *TObjEffCrash3DR::s_name = "TObjEffCrash3DR";
const char *TObjEffCrash3DRChildObj::s_name = "TObjEffCrash3DRChildObj";

TObjEffCrash3D::~TObjEffCrash3D() {}

} // namespace GadgetCrash3D

UnkEffectParams_8015F4AC::UnkEffectParams_8015F4AC() {
    field_0x0 = 0;
    field_0x4.Clear();
    field_0x10.Clear();
    field_0x1C = 0.0f;
    field_0x20 = 0;
    field_0x24 = 0.0f;
    field_0x28 = 0.0f;
    field_0x2C = 0;
    field_0x30 = 0;
    field_0x34 = 0;
    lightNum = 0;
    rotateOrder = ROTATE_ORDER_XYZ;
}

UnkEffectParams_8015F4AC::UnkEffectParams_8015F4AC(int kind) {
    if (kind < 32) {
        *this = s_crashParams[kind];
    }
    field_0x0 = TaskManager::Instance()->GetTaskRoot(11);
    field_0x4.Clear();
    field_0x10.Clear();
}

UnkEffectParams_8015F4AC &
UnkEffectParams_8015F4AC::operator=(const UnkEffectParams_8015F4AC &other) {
    field_0x0 = other.field_0x0;
    field_0x4 = other.field_0x4;
    field_0x10 = other.field_0x10;
    field_0x1C = other.field_0x1C;
    field_0x20 = other.field_0x20;
    field_0x24 = other.field_0x24;
    field_0x28 = other.field_0x28;
    field_0x2C = other.field_0x2C;
    field_0x30 = other.field_0x30;
    field_0x34 = other.field_0x34;
    lightNum = other.lightNum;
    rotateOrder = other.rotateOrder;
    return *this;
}

void UnkEffectParams_8015F4AC::fn_8015F358() {
    Vector3 start;
    Vector3 end;
    start = end = field_0x4;
    end.y -= 1000.0f;

    Line segment(start, end);
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(&segment, 1, 0, 0, 0);
    if (hits != 0 && hits->Size() > 0) {
        Vector3 point(hits->GetFirst()->GetHit()->GetPoint());
        field_0x28 = point.y;
        delete hits;
    }
}

UnkEffectParams_8015F0B8::UnkEffectParams_8015F0B8() {
    field_0x0 = 0;
    field_0x4.Clear();
    field_0x10.Clear();
    field_0x1C.Clear();
    field_0x28.x = field_0x28.y = field_0x28.z = 1.0f;
    field_0x34 = 0.0f;
    field_0x38 = 0;
    field_0x3C = 0.0f;
    field_0x40 = 0.0f;
    field_0x44 = 0;
    lightNum = 0;
    field_0x4A = 0;
    field_0x4C = 300;
    field_0x50 = 0;
    field_0x54 = 0;
    rotateOrder = ROTATE_ORDER_XYZ;
}

UnkEffectParams_8015F0B8::UnkEffectParams_8015F0B8(const boost::shared_ptr<CharInfo> &charInfo) {
    field_0x0 = TaskManager::Instance()->GetTaskRoot(11);
    field_0x4 = charInfo->m_position;
    field_0x10.x = charInfo->m_rotation.x;
    field_0x10.y = charInfo->m_rotation.y;
    field_0x10.z = charInfo->m_rotation.z;
    field_0x1C.Clear();
    field_0x28.x = field_0x28.y = field_0x28.z = 1.0f;
    field_0x34 = 0.0f;
    field_0x38 = 0;
    field_0x3C = 0.0f;
    field_0x40 = charInfo->m_position.y;
    field_0x44 = 0;
    lightNum = 0;
    field_0x4A = 0;
    field_0x4C = 300;
    field_0x50 = 0;
    field_0x54 = 0;
    rotateOrder = charInfo->m_rotateOrder;
}

UnkEffectParams_8015F0B8::UnkEffectParams_8015F0B8(const boost::shared_ptr<CharInfo> &charInfo,
                                                   int kind) {
    if (kind < 32) {
        *this = s_effectParams[kind];
    }
    field_0x0 = TaskManager::Instance()->GetTaskRoot(11);
    field_0x4 = charInfo->m_position;
    field_0x10.x = charInfo->m_rotation.x;
    field_0x10.y = charInfo->m_rotation.y;
    field_0x10.z = charInfo->m_rotation.z;
    rotateOrder = charInfo->m_rotateOrder;
}

void fn_8015F018(void) {
    s_random = new Unk8040CB2C(0);
    s_baseTime = 160;
    s_blinkTime = 45;
    s_randomTime = 55.0f;
    s_crashParams = new UnkEffectParams_8015F4AC[32];
    s_effectParams = new UnkEffectParams_8015F0B8[32];
}

void fn_8015EF54(void) {
    if (lbl_805EF1F4 != 0) {
        delete lbl_805EF1F4;
        lbl_805EF1F4 = 0;
    }
    delete[] s_effectParams;
    s_effectParams = 0;
    if (lbl_805EF1F0 != 0) {
        delete lbl_805EF1F0;
        lbl_805EF1F0 = 0;
    }
    delete[] s_crashParams;
    s_crashParams = 0;
    if (s_random != 0) {
        delete s_random;
        s_random = 0;
    }
}

namespace GadgetCrash3D {

/* For each clump of params that is not null, creates the part's count of pieces from it. */
TObjEffCrash3D::TObjEffCrash3D(UnkEffectParams_8015F4AC *params) : Task(params->field_0x0) {
    m_name = s_name;
    m_position = params->field_0x4;
    m_rotation = params->field_0x10;
    for (int i = 0; i < params->field_0x34; i++) {
        if (params->field_0x2C[i] != 0) {
            for (int j = 0; j < params->field_0x30[i].count; j++) {
                new TObjEffCrash3DChildObj(this, &m_position, &m_rotation, params->field_0x2C[i],
                                           params->field_0x1C, params->field_0x20,
                                           params->field_0x24, params->field_0x28, params->lightNum,
                                           params->rotateOrder);
            }
        }
    }
}

/* Finishes once the task has no descendants left. */
void TObjEffCrash3D::Update(float) {
    int count = 0;
    fn_8004EAEC(this, &count);
    if (count == 0) {
        Finish();
    }
}

/* Starts the piece with a random spin. For kind 0 and kind 1 it gives the piece a random rotation
 * and moves it to (0, height, 0) in a frame at the origin that is turned about y by the rotation's
 * y and then about y and about x by random angles (the two kinds use different ranges); any other
 * kind keeps the rotation and stays at the origin. The velocity points away from the origin with
 * length speed (zero at the origin). Then it clones clump, puts the clone in its world and passes
 * lightNum to objRpClumpForAllAtomicsToSetRenderCallbackToUseLight for it; without a clone the task
 * finishes at once. */
TObjEffCrash3DChildObj::TObjEffCrash3DChildObj(Task *parent, const Vector3 *origin,
                                               const Vector3 *rotation, RpClump *clump, float speed,
                                               int kind, float height, float groundY, s16 lightNum,
                                               RotateOrder rotateOrder)
    : Task(parent) {
    m_name = s_name;
    m_position = *origin;
    m_rotation = *rotation;
    m_rotateOrder = rotateOrder;
    float random = s_random->fn_8040CB58();
    m_time = s_baseTime + (int)(random * s_randomTime);
    field_0x58 = 1.0f;
    m_groundY = groundY;
    random = s_random->fn_8040CB58();
    m_angularVelocity.x = 0.1f * (random - 0.5f) * (lbl_805FAD38 / 180.0f);
    random = s_random->fn_8040CB58();
    m_angularVelocity.y = 0.06f * (random - 0.5f) * (lbl_805FAD38 / 180.0f);
    random = s_random->fn_8040CB58();
    m_angularVelocity.z = 0.05f * (random - 0.5f) * (lbl_805FAD38 / 180.0f);

    switch (kind) {
    case 1: {
        random = s_random->fn_8040CB58();
        m_rotation.x = 90.0f * (36.0f * (2.0f * (random - 0.5f))) * (lbl_805FAD38 / 180.0f);
        random = s_random->fn_8040CB58();
        float yaw = 90.0f * (36.0f * (2.0f * (random - 0.5f))) * (lbl_805FAD38 / 180.0f);
        m_rotation.y = rotation->y + yaw;
        m_rotation.z = 0.0f;
        Matrix34 matrix;
        matrix.SetIdentity();
        matrix.Translate(m_position);
        matrix.RotateY(rotation->y);
        random = s_random->fn_8040CB58();
        float angle = 30.0f * (2.0f * (random - 0.5f)) * (lbl_805FAD38 / 180.0f);
        random = s_random->fn_8040CB58();
        matrix.RotateY(angle + 16384.0f * (180.0f * (random - 0.5f)));
        random = s_random->fn_8040CB58();
        angle = 30.0f * (2.0f * (random - 0.5f)) * (lbl_805FAD38 / 180.0f);
        random = s_random->fn_8040CB58();
        matrix.RotateX(angle + 16384.0f * (180.0f * (random - 0.5f)));
        Vector3 offset(0.0f, height, 0.0f);
        m_position = matrix * offset;
        break;
    }
    case 0: {
        random = s_random->fn_8040CB58();
        m_rotation.x = 360.0f * (2.0f * (random - 0.5f)) * (lbl_805FAD38 / 180.0f);
        random = s_random->fn_8040CB58();
        m_rotation.y = 360.0f * (2.0f * (random - 0.5f)) * (lbl_805FAD38 / 180.0f);
        m_rotation.z = 0.0f;
        Matrix34 matrix = Matrix34::Translation(m_position);
        matrix.RotateY(rotation->y);
        random = s_random->fn_8040CB58();
        matrix.RotateY(360.0f * (2.0f * (random - 0.5f)) * (lbl_805FAD38 / 180.0f));
        random = s_random->fn_8040CB58();
        matrix.RotateX(360.0f * (2.0f * (random - 0.5f)) * (lbl_805FAD38 / 180.0f));
        Vector3 offset(0.0f, height, 0.0f);
        m_position = matrix * offset;
        break;
    }
    }

    Vector3 direction = m_position - *origin;
    float length = direction.Length();
    direction *= length > 0.0f ? speed / length : 0.0f;
    m_velocity = direction;
    m_state = 1;

    m_clump = RpClumpClone(clump);
    if (m_clump == 0) {
        Finish();
        return;
    }
    WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
    RpWorld *world = LandManager::Instance()->GetWorld(index);
    SetClumpWorld(world, m_clump);
    objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, lightNum);
    fn_8015E734();
}

TObjEffCrash3DChildObj::~TObjEffCrash3DChildObj() {
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

void TObjEffCrash3DChildObj::fn_8015E734() {
    if (m_clump != 0) {
        RwV3d translation;
        translation.x = m_position.x;
        translation.y = m_position.y;
        translation.z = m_position.z;
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);
        RwFrameTranslate(frame, &translation, rwCOMBINEREPLACE);
        switch (m_rotateOrder) {
        case ROTATE_ORDER_XYZ:
            fn_800E9C64(frame, rwCOMBINEPRECONCAT, m_rotation.x);
            fn_800E9CEC(frame, rwCOMBINEPRECONCAT, m_rotation.y);
            fn_80109AF8(frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_YXZ:
            fn_800E9CEC(frame, rwCOMBINEPRECONCAT, m_rotation.y);
            fn_800E9C64(frame, rwCOMBINEPRECONCAT, m_rotation.x);
            fn_80109AF8(frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_ZXY:
            fn_80109AF8(frame, rwCOMBINEPRECONCAT, m_rotation.z);
            fn_800E9C64(frame, rwCOMBINEPRECONCAT, m_rotation.x);
            fn_800E9CEC(frame, rwCOMBINEPRECONCAT, m_rotation.y);
            break;
        }
    }
}

/* Moves and spins the piece with drag and gravity. At m_groundY it bounces back up, and below a
 * vertical speed of 0.445 it stops bouncing and spinning. Once its speed is below 0.01 (state 2),
 * its time is cut to at most s_blinkTime. When the time or field_0x58 runs out it enters state 3,
 * and the next update marks the task finished. */
void TObjEffCrash3DChildObj::Update(float) {
    m_position += m_velocity;
    if (m_groundY >= m_position.y) {
        m_velocity.x *= 0.989f;
        m_velocity.z *= 0.989f;
        m_position.y = m_groundY;
        if (std::fabs(m_velocity.y) < 0.445f) {
            m_velocity.y = 0.0f;
            m_velocity.x *= 0.6f;
            m_velocity.z *= 0.6f;
            m_angularVelocity.Clear();
        } else {
            m_velocity.y *= -0.6f;
            m_angularVelocity *= 0.6f;
        }
    } else {
        m_velocity.x *= 0.989f;
        m_velocity.y = 0.989f * m_velocity.y - 0.089f;
        m_velocity.z *= 0.989f;
    }
    m_rotation += m_angularVelocity;
    m_angularVelocity *= 0.989f;

    switch (m_state) {
    case 1:
    case 2:
        m_time--;
        if (m_state != 2 && std::fabs(m_velocity.Length()) < 0.01f) {
            m_state = 2;
            if (m_time >= s_blinkTime) {
                m_time = s_blinkTime;
            }
        }
        if (field_0x58 <= 0.0f || m_time <= 0) {
            m_state = 3;
            m_time = 0;
        }
        fn_8015E734();
        break;
    case 3:
        Finish();
        break;
    }
}

/* Returns the animation hierarchy of the clump's frame or of one below it, or null. An unstripped
 * PS2 binary of Sonic Heroes has this function and its callback, with these names. Here it is
 * inline: the constructor below keeps the clump in r28 for this part (USA (GUPE8P) 0x8015E3B4 to
 * 0x8015E3D8), as the compiler does for an inline function's parameter; a local of the constructor
 * gets r27. The function of the same name in Game/MotionBinding.cpp does not try the clump's own
 * frame first. */
static inline RpHAnimHierarchy *GetHierarchy(RpClump *clump) {
    RpHAnimHierarchy *hierarchy = 0;
    hierarchy = RpHAnimFrameGetHierarchy(static_cast<RwFrame *>(clump->object.parent));
    if (hierarchy == 0) {
        RwFrameForAllChildren(static_cast<RwFrame *>(clump->object.parent), GetChildFrameHierarchy,
                              &hierarchy);
    }
    return hierarchy;
}

/* An inline member function (name inferred): the North American Xbox release has it at 0x1783A0 and
 * calls it from the constructor (0x179AF7). Expanded in the constructor below, it tests m_hierarchy
 * again for every node index (USA (GUPE8P) 0x8015E41C). */
inline RwFrame *TObjEffCrash3DR::GetNodeFrame(int index) {
    int node = -1;
    if (m_hierarchy != 0) {
        for (int i = 0; i < m_hierarchy->numNodes; i++) {
            if (index == m_hierarchy->pNodeInfo[i].nodeIndex) {
                node = i;
                break;
            }
        }
    }
    if (node == -1) {
        return 0;
    }
    return m_hierarchy->pNodeInfo[node].pFrame;
}

/* Clones the clump of params and puts the clone in its world, then attaches the animation hierarchy
 * of its frame or one found below it (GetHierarchy). For each node index from 1 up to the node
 * count, it creates a piece for the frame with that index and the clone's atomic on that frame (no
 * piece when no atomic has that frame); it stops at the first index without a frame. When
 * field_0x54 of params is set, it also creates a GadgetParticle::GadgetParticleCtrl for the clone
 * and calls its Play with -1. Without a clone the task finishes at once. */
TObjEffCrash3DR::TObjEffCrash3DR(UnkEffectParams_8015F0B8 *params) : Task(params->field_0x0) {
    m_name = s_name;
    m_position = params->field_0x4;
    m_rotation = params->field_0x10;
    field_0x48 = params->field_0x50;
    m_clump = RpClumpClone(params->field_0x44);
    if (m_clump == 0) {
        Finish();
        return;
    }
    RwFrame *clumpFrame = static_cast<RwFrame *>(m_clump->object.parent);
    RwMatrixSetIdentity(&clumpFrame->modelling);
    WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
    RpWorld *world = LandManager::Instance()->GetWorld(index);
    SetClumpWorld(world, m_clump);
    objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, params->lightNum);

    m_hierarchy = GetHierarchy(m_clump);
    if (m_hierarchy != 0) {
        RpHAnimHierarchyAttach(m_hierarchy);
    }

    if (m_hierarchy != 0) {
        for (int i = 1; i < m_hierarchy->numNodes; i++) {
            RwFrame *frame = GetNodeFrame(i);
            if (frame == 0) {
                break;
            }
            lbl_805EF200 = 0;
            RpClumpForAllAtomics(m_clump, fn_8015E17C, frame);
            if (RpAtomic *atomic = lbl_805EF200) {
                new TObjEffCrash3DRChildObj(this, &m_position, &m_rotation, &params->field_0x1C,
                                            &params->field_0x28, frame, atomic, params->field_0x34,
                                            params->field_0x40, params->field_0x4A,
                                            params->field_0x4C, params->rotateOrder);
            }
        }
    }

    if (params->field_0x54 != 0) {
        m_target = fn_8016690C(m_clump);
        m_target->Play(-1);
    }
}

TObjEffCrash3DR::~TObjEffCrash3DR() {
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* Finishes once the task has no descendants left. */
void TObjEffCrash3DR::Update(float) {
    int count = 0;
    fn_8004EAEC(this, &count);
    if (count == 0) {
        Finish();
    }
}

/* The atomic callback of the TObjEffCrash3DR constructor: stops at the atomic whose frame is
 * frame and keeps it in lbl_805EF200. */
static RpAtomic *fn_8015E17C(RpAtomic *atomic, void *frame) {
    if (RpAtomicGetFrame(atomic) == frame) {
        lbl_805EF200 = atomic;
        return 0;
    }
    return atomic;
}

/* Starts the piece at the translation of the frame's modelling matrix, transformed by the
 * translation to origin, the rotation (in the reverse of fn_8015DC68's order for rotateOrder) and
 * the scale. The velocity points away from origin with length speed, plus velocityOffset; within
 * 0.01 of the origin it is velocityOffset with speed added to its y. The time is the given one, or
 * a random one when that is 0. */
TObjEffCrash3DRChildObj::TObjEffCrash3DRChildObj(Task *parent, const Vector3 *origin,
                                                 const Vector3 *rotation, Vector3 *velocityOffset,
                                                 const Vector3 *scale, RwFrame *frame,
                                                 RpAtomic *atomic, float speed, float groundY,
                                                 u8 bounce, s16 time, RotateOrder rotateOrder)
    : Task(parent) {
    m_name = s_name;
    m_scale = *scale;
    m_bounce = bounce;
    m_rotateOrder = rotateOrder;
    m_state = 1;
    if (time == 0) {
        float random = s_random->fn_8040CB58();
        m_time = s_baseTime + (int)(random * s_randomTime);
    } else {
        m_time = time;
    }
    if (m_time >= s_blinkTime * 4) {
        m_blinkTime = s_blinkTime;
    } else {
        m_blinkTime = 0.25f * m_time;
    }
    field_0x64 = 1.0f;
    m_groundY = groundY;
    float random = s_random->fn_8040CB58();
    m_angularVelocity.x = (2.0f * random - 1.0f) * (lbl_805FAD38 / 180.0f);
    random = s_random->fn_8040CB58();
    m_angularVelocity.y = (2.0f * random - 1.0f) * (lbl_805FAD38 / 180.0f);
    random = s_random->fn_8040CB58();
    m_angularVelocity.z = (2.0f * random - 1.0f) * (lbl_805FAD38 / 180.0f);

    Matrix34 matrix = Matrix34::Translation(*origin);
    switch (m_rotateOrder) {
    case ROTATE_ORDER_XYZ:
        matrix.RotateZ(rotation->z);
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        break;
    case ROTATE_ORDER_YXZ:
        matrix.RotateZ(rotation->z);
        matrix.RotateX(rotation->x);
        matrix.RotateY(rotation->y);
        break;
    case ROTATE_ORDER_ZXY:
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        matrix.RotateZ(rotation->z);
        break;
    }
    matrix.Scale(m_scale);
    matrix *= fn_800635A4(&frame->modelling);
    Vector3 point(0.0f, 0.0f, 0.0f);
    m_position = matrix * point;
    m_rotation = *rotation;

    Vector3 direction = m_position - *origin;
    float length = direction.Length();
    if (length <= 0.01f) {
        direction.x = velocityOffset->x;
        direction.y = speed + velocityOffset->y;
        direction.z = velocityOffset->z;
    } else {
        direction *= speed / length;
        direction += *velocityOffset;
    }
    m_velocity = direction;
    m_frame = frame;
    m_atomic = atomic;
    RwMatrixSetIdentity(&m_frame->modelling);
    fn_8015DC68();
    field_0x74 = 0;
}

void TObjEffCrash3DRChildObj::fn_8015DC68() {
    if (m_frame != 0) {
        RwV3d vector;
        vector.x = m_position.x;
        vector.y = m_position.y;
        vector.z = m_position.z;
        RwFrameTranslate(m_frame, &vector, rwCOMBINEREPLACE);
        switch (m_rotateOrder) {
        case ROTATE_ORDER_XYZ:
            fn_800E9C64(m_frame, rwCOMBINEPRECONCAT, m_rotation.x);
            fn_800E9CEC(m_frame, rwCOMBINEPRECONCAT, m_rotation.y);
            fn_80109AF8(m_frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_YXZ:
            fn_800E9CEC(m_frame, rwCOMBINEPRECONCAT, m_rotation.y);
            fn_800E9C64(m_frame, rwCOMBINEPRECONCAT, m_rotation.x);
            fn_80109AF8(m_frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_ZXY:
            fn_80109AF8(m_frame, rwCOMBINEPRECONCAT, m_rotation.z);
            fn_800E9C64(m_frame, rwCOMBINEPRECONCAT, m_rotation.x);
            fn_800E9CEC(m_frame, rwCOMBINEPRECONCAT, m_rotation.y);
            break;
        }
        vector.x = m_scale.x;
        vector.y = m_scale.y;
        vector.z = m_scale.z;
        RwFrameScale(m_frame, &vector, rwCOMBINEPRECONCAT);
    }
}

/* As TObjEffCrash3DChildObj::Update, with these differences: the piece meets m_groundY only when
 * m_bounce is set (without it the piece keeps falling); with m_bounce its time is cut to
 * m_blinkTime when it has almost stopped, and without it the piece enters state 2 once its time is
 * down to m_blinkTime; in state 2 its atomic is drawn only when bit 1 of its time is clear; when it
 * enters state 3 its atomic is hidden. */
void TObjEffCrash3DRChildObj::Update(float) {
    m_position += m_velocity;
    if (m_bounce != 0 && m_groundY >= m_position.y) {
        m_velocity.x *= 0.989f;
        m_velocity.z *= 0.989f;
        m_position.y = m_groundY;
        if (std::fabs(m_velocity.y) < 0.445f) {
            m_velocity.y = 0.0f;
            m_velocity.x *= 0.6f;
            m_velocity.z *= 0.6f;
            m_angularVelocity.Clear();
        } else {
            m_velocity.y *= -0.6f;
            m_angularVelocity *= 0.6f;
        }
    } else {
        m_velocity.x *= 0.989f;
        m_velocity.y = 0.989f * m_velocity.y - 0.089f;
        m_velocity.z *= 0.989f;
    }
    m_rotation += m_angularVelocity;
    m_angularVelocity *= 0.989f;

    switch (m_state) {
    case 1:
    case 2:
        m_time--;
        if (m_bounce != 0) {
            if (m_state != 2 && std::fabs(m_velocity.Length()) < 0.01f) {
                m_state = 2;
                if (m_time >= m_blinkTime) {
                    m_time = m_blinkTime;
                }
            }
        } else if (m_state != 2 && m_time <= m_blinkTime) {
            m_state = 2;
        }
        if (field_0x64 <= 0.0f || m_time <= 0) {
            m_state = 3;
            RpAtomicSetFlags(m_atomic, RpAtomicGetFlags(m_atomic) & ~rpATOMICRENDER);
            m_time = 0;
        }
        if (m_state == 2) {
            if (m_time & 2) {
                RpAtomicSetFlags(m_atomic, RpAtomicGetFlags(m_atomic) & ~rpATOMICRENDER);
            } else {
                RpAtomicSetFlags(m_atomic, RpAtomicGetFlags(m_atomic) | rpATOMICRENDER);
            }
        }
        fn_8015DC68();
        break;
    case 3:
        Finish();
        break;
    }
}

/* The callback of GetHierarchy: stores the animation hierarchy of the frame in *data, or, when it
 * has none, searches the frame's children in the same way. A find stops the search of that frame's
 * children only, so a later child with a hierarchy replaces it. */
static RwFrame *GetChildFrameHierarchy(RwFrame *frame, void *data) {
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy == 0) {
        RwFrameForAllChildren(frame, GetChildFrameHierarchy, data);
        return frame;
    }
    *static_cast<RpHAnimHierarchy **>(data) = hierarchy;
    return 0;
}

} // namespace GadgetCrash3D

void fn_8015D97C(UnkEffectParams_8015F4AC *params) {
    new GadgetCrash3D::TObjEffCrash3D(params);
}

void fn_8015D93C(UnkEffectParams_8015F0B8 *params) {
    new GadgetCrash3D::TObjEffCrash3DR(params);
}

namespace GadgetCrash3D {

TObjEffCrash3DRChildObj::~TObjEffCrash3DRChildObj() {}

} // namespace GadgetCrash3D
