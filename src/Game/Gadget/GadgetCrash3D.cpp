/* The GadgetCrash3D tasks (namespace and class names from RTTI) and their parameter records. The
 * file name is inferred from the namespace and the file's place among the Gadget files. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Math/RandomGenerator.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Common/TaskManager.h"
#include "Game/Math/ToRwMatrix.h"
#include "rw/rphanim.h"
#include "rw/rpworld.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The objects at 0x805EF1F0 and 0x805EF1F4 (USA (GUPE8P); placeholder class):
 * GadgetCrash3D::Finalize deletes them through the virtual destructor in the first slot of a vtable
 * at offset 0. Nothing in the executable stores a non-null value to either pointer, so both stay
 * null. */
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
static RpAtomic *SearchAtomicFromFrameCallBack(RpAtomic *atomic, void *frame);
} // namespace GadgetCrash3D

/* The times of the pieces and s_findAtomic have their names from an unstripped PS2 binary of Sonic
 * Heroes, where the times have the same values (gMoveTime, gBlinkTime, gMoveTimeRnd and
 * sFindAtomic). The other names are inferred. */
static RandomGenerator *s_random;
/* The times in updates that Initialize sets. A piece starts with s_moveTime and up to s_moveTimeRnd
 * more, a TObjEffCrash3DRChildObj only when its parameters give no time. A TObjEffCrash3DChildObj
 * that has almost stopped cuts its time to at most s_blinkTime. A TObjEffCrash3DRChildObj blinks
 * for at most m_blinkTime updates before it goes (s_blinkTime, or a quarter of its first time when
 * that is shorter); see its Update. */
static int s_moveTime;
static int s_blinkTime;
static float s_moveTimeRnd;
static UnkDeletable_8015EF54 *lbl_805EF1F0;
static UnkDeletable_8015EF54 *lbl_805EF1F4;
static EffectCrash3DParams *s_crash3DParams;
static EffectCrash3DRParams *s_crash3DRParams;
/* The atomic that SearchAtomicFromFrameCallBack finds. */
static RpAtomic *s_findAtomic;

namespace GadgetCrash3D {

const char *TObjEffCrash3D::s_name = "TObjEffCrash3D";
const char *TObjEffCrash3DChildObj::s_name = "TObjEffCrash3DChildObj";
const char *TObjEffCrash3DR::s_name = "TObjEffCrash3DR";
const char *TObjEffCrash3DRChildObj::s_name = "TObjEffCrash3DRChildObj";

TObjEffCrash3D::~TObjEffCrash3D() {}

} // namespace GadgetCrash3D

EffectCrash3DParams::EffectCrash3DParams() {
    parent = 0;
    position.Clear();
    rotation.Clear();
    speed = 0.0f;
    type = EFF_CRASH3D_TYPE_0;
    radius = 0.0f;
    groundY = 0.0f;
    clumps = 0;
    objs = 0;
    objCount = 0;
    lightNum = 0;
    rotateOrder = ROTATE_ORDER_XYZ;
}

EffectCrash3DParams::EffectCrash3DParams(int kind) {
    if (kind < 32) {
        *this = s_crash3DParams[kind];
    }
    parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    position.Clear();
    rotation.Clear();
}

EffectCrash3DParams &EffectCrash3DParams::operator=(const EffectCrash3DParams &other) {
    parent = other.parent;
    position = other.position;
    rotation = other.rotation;
    speed = other.speed;
    type = other.type;
    radius = other.radius;
    groundY = other.groundY;
    clumps = other.clumps;
    objs = other.objs;
    objCount = other.objCount;
    lightNum = other.lightNum;
    rotateOrder = other.rotateOrder;
    return *this;
}

void EffectCrash3DParams::FindGround() {
    Vector3 start;
    Vector3 end;
    start = end = position;
    end.y -= 1000.0f;

    Line segment(start, end);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ALL, 0, 0);
    if (hits && hits->Size() > 0) {
        Vector3 point(hits->GetFirst()->GetDetail()->GetPoint());
        groundY = point.y;
        delete hits;
    }
}

EffectCrash3DRParams::EffectCrash3DRParams() {
    parent = 0;
    position.Clear();
    rotation.Clear();
    velocity.Clear();
    scale.x = scale.y = scale.z = 1.0f;
    speed = 0.0f;
    type = EFF_CRASH3D_TYPE_0;
    radius = 0.0f;
    groundY = 0.0f;
    clump = 0;
    lightNum = 0;
    bounce = 0;
    time = 300;
    blendFunction = rwBLENDNABLEND;
    playsEffects = 0;
    rotateOrder = ROTATE_ORDER_XYZ;
}

EffectCrash3DRParams::EffectCrash3DRParams(boost::shared_ptr<CharInfo> charInfo) {
    parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    position = charInfo->m_position;
    rotation.x = charInfo->m_rotation.x;
    rotation.y = charInfo->m_rotation.y;
    rotation.z = charInfo->m_rotation.z;
    velocity.Clear();
    scale.x = scale.y = scale.z = 1.0f;
    speed = 0.0f;
    type = EFF_CRASH3D_TYPE_0;
    radius = 0.0f;
    groundY = charInfo->m_position.y;
    clump = 0;
    lightNum = 0;
    bounce = 0;
    time = 300;
    blendFunction = rwBLENDNABLEND;
    playsEffects = 0;
    rotateOrder = charInfo->m_rotateOrder;
}

EffectCrash3DRParams::EffectCrash3DRParams(boost::shared_ptr<CharInfo> charInfo, int kind) {
    if (kind < 32) {
        *this = s_crash3DRParams[kind];
    }
    parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    position = charInfo->m_position;
    rotation.x = charInfo->m_rotation.x;
    rotation.y = charInfo->m_rotation.y;
    rotation.z = charInfo->m_rotation.z;
    rotateOrder = charInfo->m_rotateOrder;
}

void GadgetCrash3D::Initialize() {
    s_random = new RandomGenerator(0);
    s_moveTime = 160;
    s_blinkTime = 45;
    s_moveTimeRnd = 55.0f;
    s_crash3DParams = new EffectCrash3DParams[32];
    s_crash3DRParams = new EffectCrash3DRParams[32];
}

void GadgetCrash3D::Finalize() {
    if (lbl_805EF1F4) {
        delete lbl_805EF1F4;
        lbl_805EF1F4 = 0;
    }
    delete[] s_crash3DRParams;
    s_crash3DRParams = 0;
    if (lbl_805EF1F0) {
        delete lbl_805EF1F0;
        lbl_805EF1F0 = 0;
    }
    delete[] s_crash3DParams;
    s_crash3DParams = 0;
    if (s_random) {
        delete s_random;
        s_random = 0;
    }
}

namespace GadgetCrash3D {

/* For each clump of params that is not null, creates as many pieces from it as its entry in objs
 * says. */
TObjEffCrash3D::TObjEffCrash3D(EffectCrash3DParams *params) : Task(params->parent) {
    m_name = s_name;
    m_position = params->position;
    m_rotation = params->rotation;
    for (int i = 0; i < params->objCount; i++) {
        if (params->clumps[i]) {
            for (int j = 0; j < params->objs[i].count; j++) {
                new TObjEffCrash3DChildObj(this, &m_position, &m_rotation, params->speed,
                                           params->clumps[i], params->type, params->radius,
                                           params->groundY, params->lightNum, params->rotateOrder);
            }
        }
    }
}

/* Finishes once the task has no descendants left. */
void TObjEffCrash3D::Update(float) {
    int count = 0;
    CountDescendants(&count);
    if (count == 0) {
        Finish();
    }
}

/* Starts the piece with a random spin. For the two types it gives the piece a random rotation and
 * moves it to (0, radius, 0) in a frame at the origin that is turned about y by the rotation's y
 * and then about y and about x by random angles (the types use different ranges); any other value
 * keeps the rotation and stays at the origin. The velocity points away from the origin with length
 * speed (zero at the origin). Then it clones clump, puts the clone in its world and passes lightNum
 * to objRpClumpForAllAtomicsToSetRenderCallbackToUseLight for it; without a clone the task finishes
 * at once. */
TObjEffCrash3DChildObj::TObjEffCrash3DChildObj(Task *parent, const Vector3 *origin,
                                               const Vector3 *rotation, float speed, RpClump *clump,
                                               ENUM_EFF_CRASH3D_TYPE type, float radius,
                                               float groundY, s16 lightNum, RotateOrder rotateOrder)
    : Task(parent) {
    m_name = s_name;
    m_position = *origin;
    m_rotation = *rotation;
    m_rotateOrder = rotateOrder;
    float random = s_random->NextFloat();
    m_time = s_moveTime + (int)(random * s_moveTimeRnd);
    field_0x58 = 1.0f;
    m_groundY = groundY;
    random = s_random->NextFloat();
    m_angularVelocity.x = 0.1f * (random - 0.5f) * (g_pi / 180.0f);
    random = s_random->NextFloat();
    m_angularVelocity.y = 0.06f * (random - 0.5f) * (g_pi / 180.0f);
    random = s_random->NextFloat();
    m_angularVelocity.z = 0.05f * (random - 0.5f) * (g_pi / 180.0f);

    switch (type) {
    case EFF_CRASH3D_TYPE_1: {
        random = s_random->NextFloat();
        m_rotation.x = 90.0f * (36.0f * (2.0f * (random - 0.5f))) * (g_pi / 180.0f);
        random = s_random->NextFloat();
        float yaw = 90.0f * (36.0f * (2.0f * (random - 0.5f))) * (g_pi / 180.0f);
        m_rotation.y = rotation->y + yaw;
        m_rotation.z = 0.0f;
        Matrix34 matrix;
        matrix.SetIdentity();
        matrix.Translate(m_position);
        matrix.RotateY(rotation->y);
        random = s_random->NextFloat();
        float angle = 30.0f * (2.0f * (random - 0.5f)) * (g_pi / 180.0f);
        random = s_random->NextFloat();
        matrix.RotateY(angle + 16384.0f * (180.0f * (random - 0.5f)));
        random = s_random->NextFloat();
        angle = 30.0f * (2.0f * (random - 0.5f)) * (g_pi / 180.0f);
        random = s_random->NextFloat();
        matrix.RotateX(angle + 16384.0f * (180.0f * (random - 0.5f)));
        Vector3 offset(0.0f, radius, 0.0f);
        m_position = matrix.TransformPoint(offset);
        break;
    }
    case EFF_CRASH3D_TYPE_0: {
        random = s_random->NextFloat();
        m_rotation.x = 360.0f * (2.0f * (random - 0.5f)) * (g_pi / 180.0f);
        random = s_random->NextFloat();
        m_rotation.y = 360.0f * (2.0f * (random - 0.5f)) * (g_pi / 180.0f);
        m_rotation.z = 0.0f;
        Matrix34 matrix = Matrix34::Translation(m_position);
        matrix.RotateY(rotation->y);
        random = s_random->NextFloat();
        matrix.RotateY(360.0f * (2.0f * (random - 0.5f)) * (g_pi / 180.0f));
        random = s_random->NextFloat();
        matrix.RotateX(360.0f * (2.0f * (random - 0.5f)) * (g_pi / 180.0f));
        Vector3 offset(0.0f, radius, 0.0f);
        m_position = matrix.TransformPoint(offset);
        break;
    }
    }

    Vector3 direction = m_position - *origin;
    float length = direction.Length();
    direction *= length > 0.0f ? speed / length : 0.0f;
    m_velocity = direction;
    m_state = STATE_MOVING;

    m_clump = RpClumpClone(clump);
    if (!m_clump) {
        Finish();
        return;
    }
    WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
    RpWorld *world = LandManager::Instance()->GetWorld(index);
    SetClumpWorld(world, m_clump);
    objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, lightNum);
    SetPosition();
}

TObjEffCrash3DChildObj::~TObjEffCrash3DChildObj() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

void TObjEffCrash3DChildObj::SetPosition() {
    if (m_clump) {
        RwV3d translation;
        translation.x = m_position.x;
        translation.y = m_position.y;
        translation.z = m_position.z;
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);
        RwFrameTranslate(frame, &translation, rwCOMBINEREPLACE);
        switch (m_rotateOrder) {
        case ROTATE_ORDER_XYZ:
            RotateX(frame, rwCOMBINEPRECONCAT, m_rotation.x);
            RotateY(frame, rwCOMBINEPRECONCAT, m_rotation.y);
            RotateZ(frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_YXZ:
            RotateY(frame, rwCOMBINEPRECONCAT, m_rotation.y);
            RotateX(frame, rwCOMBINEPRECONCAT, m_rotation.x);
            RotateZ(frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_ZXY:
            RotateZ(frame, rwCOMBINEPRECONCAT, m_rotation.z);
            RotateX(frame, rwCOMBINEPRECONCAT, m_rotation.x);
            RotateY(frame, rwCOMBINEPRECONCAT, m_rotation.y);
            break;
        }
    }
}

/* Moves and spins the piece with drag and gravity. At m_groundY it bounces back up, and below a
 * vertical speed of 0.445 it stops bouncing and spinning. Once its speed is below 0.01 it enters
 * STATE_STOPPED, and its time is cut to at most s_blinkTime. When the time or field_0x58 runs out
 * it enters STATE_FINISHED, and the next update marks the task finished. */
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
    case STATE_MOVING:
    case STATE_STOPPED:
        m_time--;
        if (m_state != STATE_STOPPED && std::fabs(m_velocity.Length()) < 0.01f) {
            m_state = STATE_STOPPED;
            if (m_time >= s_blinkTime) {
                m_time = s_blinkTime;
            }
        }
        if (field_0x58 <= 0.0f || m_time <= 0) {
            m_state = STATE_FINISHED;
            m_time = 0;
        }
        SetPosition();
        break;
    case STATE_FINISHED:
        Finish();
        break;
    }
}

/* Returns the animation hierarchy of the clump's frame or of one below it, or null. An unstripped
 * PS2 binary of Sonic Heroes has this function and its callback, with these names. Here it is
 * inline: the constructor below keeps the clump in r28 for this part (USA (GUPE8P) 0x8015E3B4 to
 * 0x8015E3D8), as the compiler does for an inline function's parameter; a local of the constructor
 * gets r27. The function of the same name in MotionBinding.cpp does not try the clump's own
 * frame first. */
static inline RpHAnimHierarchy *GetHierarchy(RpClump *clump) {
    RpHAnimHierarchy *hierarchy = 0;
    hierarchy = RpHAnimFrameGetHierarchy(static_cast<RwFrame *>(clump->object.parent));
    if (!hierarchy) {
        RwFrameForAllChildren(static_cast<RwFrame *>(clump->object.parent), GetChildFrameHierarchy,
                              &hierarchy);
    }
    return hierarchy;
}

/* An inline member function: the North American Xbox release has it at 0x1783A0 and calls it from
 * the constructor (0x179AF7). Expanded in the constructor below, it tests m_hierarchy again for
 * every node index (USA (GUPE8P) 0x8015E41C). */
inline RwFrame *TObjEffCrash3DR::SearchNodeFrameFromNodeID(int index) {
    int node = -1;
    if (m_hierarchy) {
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

/* An inline member function: an unstripped PS2 binary of Sonic Heroes has it, with its callback, as
 * a function of its own. Every release of this game expands it in the constructor below. */
inline RpAtomic *TObjEffCrash3DR::SearchAtomicFromFrame(RwFrame *frame) {
    s_findAtomic = 0;
    RpClumpForAllAtomics(m_clump, SearchAtomicFromFrameCallBack, frame);
    return s_findAtomic;
}

/* Clones the clump of params and puts the clone in its world, then attaches the animation hierarchy
 * of its frame or one found below it (GetHierarchy). For each node index from 1 up to the node
 * count, it creates a piece for the frame with that index and the clone's atomic on that frame (no
 * piece when no atomic has that frame); it stops at the first index without a frame. When
 * playsEffects of params is set, it also creates a particle control for the clone and plays all its
 * effects. Without a clone the task finishes at once. */
TObjEffCrash3DR::TObjEffCrash3DR(EffectCrash3DRParams *params) : Task(params->parent) {
    m_name = s_name;
    m_position = params->position;
    m_rotation = params->rotation;
    m_blendFunction = params->blendFunction;
    m_clump = RpClumpClone(params->clump);
    if (!m_clump) {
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
    if (m_hierarchy) {
        RpHAnimHierarchyAttach(m_hierarchy);
    }

    if (m_hierarchy) {
        for (int i = 1; i < m_hierarchy->numNodes; i++) {
            RwFrame *frame = SearchNodeFrameFromNodeID(i);
            if (!frame) {
                break;
            }
            RpAtomic *atomic = SearchAtomicFromFrame(frame);
            if (atomic) {
                new TObjEffCrash3DRChildObj(this, &m_position, &m_rotation, &params->velocity,
                                            &params->scale, params->speed, frame, atomic,
                                            params->groundY, params->bounce, params->time,
                                            params->rotateOrder);
            }
        }
    }

    if (params->playsEffects != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl(m_clump);
        m_particleCtrl->Play(-1);
    }
}

TObjEffCrash3DR::~TObjEffCrash3DR() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* Finishes once the task has no descendants left. */
void TObjEffCrash3DR::Update(float) {
    int count = 0;
    CountDescendants(&count);
    if (count == 0) {
        Finish();
    }
}

/* The atomic callback of SearchAtomicFromFrame: stops at the atomic whose frame is frame and keeps
 * it in s_findAtomic. */
static RpAtomic *SearchAtomicFromFrameCallBack(RpAtomic *atomic, void *frame) {
    if (RpAtomicGetFrame(atomic) == frame) {
        s_findAtomic = atomic;
        return 0;
    }
    return atomic;
}

/* Starts the piece at the translation of the frame's modelling matrix, transformed by the
 * translation to origin, the rotation (in the reverse of SetPosition's order for rotateOrder) and
 * the scale. The velocity points away from origin with length speed, plus velocityOffset; within
 * 0.01 of the origin it is velocityOffset with speed added to its y. The time is the given one, or
 * a random one when that is 0. */
TObjEffCrash3DRChildObj::TObjEffCrash3DRChildObj(Task *parent, const Vector3 *origin,
                                                 const Vector3 *rotation, Vector3 *velocityOffset,
                                                 const Vector3 *scale, float speed, RwFrame *frame,
                                                 RpAtomic *atomic, float groundY, u8 bounce,
                                                 s16 time, RotateOrder rotateOrder)
    : Task(parent) {
    m_name = s_name;
    m_scale = *scale;
    m_bounce = bounce;
    m_rotateOrder = rotateOrder;
    m_state = STATE_MOVING;
    if (time == 0) {
        float random = s_random->NextFloat();
        m_time = s_moveTime + (int)(random * s_moveTimeRnd);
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
    float random = s_random->NextFloat();
    m_angularVelocity.x = (2.0f * random - 1.0f) * (g_pi / 180.0f);
    random = s_random->NextFloat();
    m_angularVelocity.y = (2.0f * random - 1.0f) * (g_pi / 180.0f);
    random = s_random->NextFloat();
    m_angularVelocity.z = (2.0f * random - 1.0f) * (g_pi / 180.0f);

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
    matrix *= ToMatrix34(&frame->modelling);
    Vector3 point(0.0f, 0.0f, 0.0f);
    m_position = matrix.TransformPoint(point);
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
    SetPosition();
    field_0x74 = 0;
}

void TObjEffCrash3DRChildObj::SetPosition() {
    if (m_frame) {
        RwV3d vector;
        vector.x = m_position.x;
        vector.y = m_position.y;
        vector.z = m_position.z;
        RwFrameTranslate(m_frame, &vector, rwCOMBINEREPLACE);
        switch (m_rotateOrder) {
        case ROTATE_ORDER_XYZ:
            RotateX(m_frame, rwCOMBINEPRECONCAT, m_rotation.x);
            RotateY(m_frame, rwCOMBINEPRECONCAT, m_rotation.y);
            RotateZ(m_frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_YXZ:
            RotateY(m_frame, rwCOMBINEPRECONCAT, m_rotation.y);
            RotateX(m_frame, rwCOMBINEPRECONCAT, m_rotation.x);
            RotateZ(m_frame, rwCOMBINEPRECONCAT, m_rotation.z);
            break;
        case ROTATE_ORDER_ZXY:
            RotateZ(m_frame, rwCOMBINEPRECONCAT, m_rotation.z);
            RotateX(m_frame, rwCOMBINEPRECONCAT, m_rotation.x);
            RotateY(m_frame, rwCOMBINEPRECONCAT, m_rotation.y);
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
 * m_blinkTime when it has almost stopped, and without it the piece enters STATE_BLINKING once its
 * time is down to m_blinkTime; in STATE_BLINKING its atomic is drawn only when bit 1 of its time is
 * clear; when it enters STATE_FINISHED its atomic is hidden. */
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
    case STATE_MOVING:
    case STATE_BLINKING:
        m_time--;
        if (m_bounce != 0) {
            if (m_state != STATE_BLINKING && std::fabs(m_velocity.Length()) < 0.01f) {
                m_state = STATE_BLINKING;
                if (m_time >= m_blinkTime) {
                    m_time = m_blinkTime;
                }
            }
        } else if (m_state != STATE_BLINKING && m_time <= m_blinkTime) {
            m_state = STATE_BLINKING;
        }
        if (field_0x64 <= 0.0f || m_time <= 0) {
            m_state = STATE_FINISHED;
            RpAtomicSetFlags(m_atomic, RpAtomicGetFlags(m_atomic) & ~rpATOMICRENDER);
            m_time = 0;
        }
        if (m_state == STATE_BLINKING) {
            if (m_time & 2) {
                RpAtomicSetFlags(m_atomic, RpAtomicGetFlags(m_atomic) & ~rpATOMICRENDER);
            } else {
                RpAtomicSetFlags(m_atomic, RpAtomicGetFlags(m_atomic) | rpATOMICRENDER);
            }
        }
        SetPosition();
        break;
    case STATE_FINISHED:
        Finish();
        break;
    }
}

/* The callback of GetHierarchy: stores the animation hierarchy of the frame in *data, or, when it
 * has none, searches the frame's children in the same way. A find stops the search of that frame's
 * children only, so a later child with a hierarchy replaces it. */
static RwFrame *GetChildFrameHierarchy(RwFrame *frame, void *data) {
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (!hierarchy) {
        RwFrameForAllChildren(frame, GetChildFrameHierarchy, data);
        return frame;
    }
    *static_cast<RpHAnimHierarchy **>(data) = hierarchy;
    return 0;
}

} // namespace GadgetCrash3D

void SetEffectCrash3D(EffectCrash3DParams *params) {
    new GadgetCrash3D::TObjEffCrash3D(params);
}

void SetEffectCrash3D_R(EffectCrash3DRParams *params) {
    new GadgetCrash3D::TObjEffCrash3DR(params);
}

namespace GadgetCrash3D {

TObjEffCrash3DRChildObj::~TObjEffCrash3DRChildObj() {}

} // namespace GadgetCrash3D
