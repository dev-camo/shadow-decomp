#include "Game/UnkObject_80347A18.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/MinMax.h"
#include "Game/SetClumpWorld.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GameState.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/ResourceManager.h"
#include "Game/WeaponItem.h"
#include "Game/MotionBinding.h"
#include "Game/SafeAcos.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "Game/LandManager.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/MotionUtility.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"

/* The aim's turn rate, 300 degrees per second in radians (name inferred). */
static float s_turnRate = DegreesToRadians(300.0f);

/* The recoil of one barrel pair (placeholder name after its constructor, USA (GUPE8P)
 * 0x80348188). The motion callback for its bone moves the bone back along z while m_active is set,
 * to -2, then clears m_active and lets it return at 15 units per second. Member names inferred. */
struct UnkObject_80348188 {
    UnkObject_80348188() {
        m_offset.Clear();
        m_active = 0;
    }

    /* 0x00 */ Vector3 m_offset;
    /* Set by the cannon's fire step; cleared when the recoil reaches its end. */
    /* 0x0C */ int m_active;
    /* The frame time, stored by the cannon's update for the callback. */
    /* 0x10 */ float m_dt;
};
CHECK_SIZEOF(UnkObject_80348188, 0x14);

/* One of the four barrels (placeholder name after its constructor, USA (GUPE8P) 0x80348184). The
 * motion callback for its muzzle bone stores the bone matrix, its translation and its -z axis;
 * the cannon fires from that position along that direction. Member names inferred. */
struct UnkObject_80348184 {
    UnkObject_80348184() {}

    /* 0x00 */ Matrix34 m_matrix;
    /* 0x30 */ Vector3 m_position;
    /* 0x3C */ Vector3 m_direction;
    /* The recoil of the pair this barrel belongs to (barrels 0 and 2 share the first). */
    /* 0x48 */ UnkObject_80348188 *m_recoil;
};
CHECK_SIZEOF(UnkObject_80348184, 0x4C);

/* The aim of the turret bone (placeholder name after its constructor, USA (GUPE8P) 0x80348180).
 * Member names inferred. */
struct UnkObject_80348180 {
    UnkObject_80348180() {}

    /* The direction the turret points; turned towards m_target after the inverse of the bone's
     * matrix has been applied to that. */
    /* 0x00 */ Vector3 m_forward;
    /* The direction to turn to, as the bone's matrix gives it. */
    /* 0x0C */ Vector3 m_target;
    /* 0x18 */ float m_dt;
    /* Flag 0 of the cannon: aim at the nearest target instead of straight ahead. */
    /* 0x1C */ bool m_aiming;
};
CHECK_SIZEOF(UnkObject_80348180, 0x20);

/* The cannon itself (placeholder name after its constructor, USA (GUPE8P) 0x8034808C): a clone of
 * the clump in file 0x18 of resource 3, driven by a motion with the bones of file 5 of that
 * resource, with callbacks on the motion's bones for the turret, the four barrels and the two
 * recoiling barrel pairs. Member names are inferred from what the code does with them.
 *
 * Load sets m_motion before checking the clump. It sets m_motionBinding and connects each barrel to
 * its recoil only if both resources exist. Each muzzle callback must fill its barrel's matrix,
 * position and direction before it fires. The vehicle and frame must outlive the cannon. */
class UnkObject_8034808C {
  public:
    UnkObject_8034808C(Vehicle::TVehicleBase *vehicle, Matrix34 *frame);
    ~UnkObject_8034808C();

    void Update(float dt);
    void Hide();
    void Show();

    /* 0x000 */ Vehicle::TVehicleBase *m_vehicle;
    /* 0x004 */ Matrix34 *m_frame;
    /* 0x008 */ _stMtnPlayWork *m_motion;
    /* 0x00C */ MotionBinding *m_motionBinding;
    /* 0x010 */ UnkObject_80348188 m_recoils[2];
    /* 0x038 */ UnkObject_80348184 m_barrels[4];
    /* 0x168 */ UnkObject_80348180 m_aim;
    /* Bit 0: aim at targets; bit 1: fire; bit 2: hidden; bit 3: blink. */
    /* 0x188 */ UnkBitFlags_80014E04 m_flags;
    /* Seconds until the next shot. */
    /* 0x18C */ float m_fireTimer;
    /* The barrel that fires next, 0 to 3. */
    /* 0x190 */ int m_barrel;
    /* The material parameters copied into m_materialParam each update when set. */
    /* 0x194 */ const MaterialParam *m_sourceMaterialParam;
    /* 0x198 */ MaterialParam m_materialParam;

  private:
    void Load();
    void Release();
    void UpdateModel();

    UnkObject_8034808C(const UnkObject_8034808C &);
    UnkObject_8034808C &operator=(const UnkObject_8034808C &);
};
CHECK_SIZEOF(UnkObject_8034808C, 0x1C4);

/* The direction from the turret bone's matrix to the nearest target that is in front of it, not
 * too far above or below and within weapon 4's range (and within the target's own radius, when
 * that is not negative); without one, the bone's forward direction with its height removed. */
static Vector3 fn_803484BC(Matrix34 *matrix) {
    Vector3 position;
    Vector3 forward;
    position = fn_8040FB08(matrix);
    forward = matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f));
    if (forward.y < 0.0f) {
        forward.y = 0.0f;
        forward.Normalize();
    }

    /* CreateSearchList's result is used without a null check. */
    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManager_80060058::Instance()->CreateSearchList());
    /* cos(60 degrees): within 60 degrees of the forward direction. */
    searchList.get()->KeepInCone(position, forward, 0.5f);
    /* Above the plane whose normal is the bone's (0, sin 60, cos 60) direction. */
    Vector3 tilted = matrix->TransformDirection(Vector3(0.0f, 0.8660254f, 0.5f));
    searchList.get()->KeepInCone(position, tilted, 0.0f);
    searchList.get()->KeepFacing(position);
    searchList.get()->KeepFlags(0x800);
    boost::weak_ptr<Target> nearest = searchList.get()->FindNearest(position);
    if (!nearest.expired()) {
        /* Locked after the expiry check and used without a null check. */
        boost::shared_ptr<Target> target = nearest.lock();
        float radius = target->m_range;
        Vector3 point = target->fn_801E73EC(&position);
        float distanceSq = DistanceSquared(point, position);
        if (radius < 0.0f || distanceSq < radius * radius) {
            float range = fn_80051AC8(4);
            if (distanceSq < range * range) {
                return (point - position).Normalized();
            }
        }
    }
    return forward;
}

/* Motion callback of the recoiling bones (0x6E and 0x78).
 *
 * Matching workaround: the two speeds are plain float locals. The original loads the frame time
 * before the speed constant in both branches (USA (GUPE8P) 0x80348434 and 0x80348468); the
 * product written with the literal in either order, as a const local or as a file-scope constant
 * loads the constant first. Revisit if another form gives the same load order. */
static void fn_80348404(_stMtnCallbackParam *data) {
    UnkObject_80348188 *recoil = static_cast<UnkObject_80348188 *>(data->argument);
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    if (recoil->m_active != 0) {
        float kickSpeed = -50.0f;
        recoil->m_offset.z += recoil->m_dt * kickSpeed;
        if (recoil->m_offset.z < -2.0f) {
            recoil->m_offset.z = -2.0f;
            recoil->m_active = 0;
        }
    } else {
        float returnSpeed = 15.0f;
        recoil->m_offset.z += recoil->m_dt * returnSpeed;
        if (recoil->m_offset.z > 0.0f) {
            recoil->m_offset.z = 0.0f;
        }
    }
    matrix.Translate(recoil->m_offset);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
}

/* Motion callback of the muzzle bones (0x6F, 0x79, 0x70 and 0x7A). */
static void fn_80348388(_stMtnCallbackParam *data) {
    UnkObject_80348184 *barrel = static_cast<UnkObject_80348184 *>(data->argument);
    MotionMatrixToMatrix34(&barrel->m_matrix, data->matrix);
    barrel->m_position = fn_8040FB08(&barrel->m_matrix);
    barrel->m_direction = barrel->m_matrix.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
}

/* Motion callback of the turret bone (0x66): turns m_forward towards the target direction, by at
 * most s_turnRate per second and at most half of the remaining angle per call, then yaws and
 * pitches the bone to it. */
static void fn_803481C0(_stMtnCallbackParam *data) {
    UnkObject_80348180 *aim = static_cast<UnkObject_80348180 *>(data->argument);
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    if (aim->m_aiming) {
        aim->m_target = fn_803484BC(&matrix);
    } else {
        aim->m_target = matrix.TransformDirection(Vector3(0.0f, 0.0f, 1.0f));
    }

    Vector3 local = matrix.Inverse().TransformDirection(aim->m_target);
    float angle = SafeAcos(Dot(aim->m_forward, local));
    if (!fn_8000A950(angle)) {
        float step = Min(s_turnRate * aim->m_dt / angle, 0.5f);
        Vector3 axis = Cross(aim->m_forward, local).Normalized();
        Matrix34 rotation = fn_8040FD8C(axis, step * angle);
        aim->m_forward = rotation * aim->m_forward;
        aim->m_forward.Normalize();
    } else {
        aim->m_forward = local;
    }

    UnkRotation3 rotation = fn_8040F7F8(&aim->m_forward);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
}

UnkObject_8034808C::UnkObject_8034808C(Vehicle::TVehicleBase *vehicle, Matrix34 *frame)
    : m_vehicle(vehicle), m_frame(frame), m_motion(0) {
    //! @bug If either resource is missing, the constructor reads an unset m_motionBinding.
    //! Show, Hide and Release also test that pointer.
    /* Matching workaround: the original reads m_motionBinding at USA (GUPE8P) 0x80348148 even on
     * failure. Clear it in portable builds. Revisit if an earlier store is found. */
#ifndef SHADOW_MATCHING
    m_motionBinding = 0;
#endif
    Load();
    m_aim.m_aiming = false;
    m_aim.m_dt = 0.0f;
    m_aim.m_forward = Vector3(0.0f, 0.0f, 1.0f);
    m_fireTimer = 0.0f;
    m_barrel = 0;
    m_sourceMaterialParam = 0;
    if (m_motionBinding != 0) {
        RpClump *clump = m_motionBinding->GetClump();
        if (clump != 0) {
            SetClumpMaterialParam(clump, &m_materialParam);
        }
    }
}

UnkObject_8034808C::~UnkObject_8034808C() {
    Release();
}

/* Unchecked contract: the weak pointer that m_vehicle->fn_801B67C4() returns is locked after its
 * expiry check without a second check, so its object must stay live between the two. The lock
 * comes from a fresh call, so the vehicle must keep returning the same pointer. */
void UnkObject_8034808C::Update(float dt) {
    //! @bug Without a clump, UpdateModel can call through an unset m_motionBinding. Without motion,
    //! firing reads barrel positions that the muzzle callbacks never filled.
    /* Matching workaround: the original calls UpdateModel at USA (GUPE8P) 0x80347E60 without
     * testing m_motionBinding. Keep an unloaded cannon idle in portable builds. Revisit if the
     * caller guarantees both resources. */
#ifndef SHADOW_MATCHING
    if (m_motionBinding == 0) {
        return;
    }
#endif
    if (m_flags.Test(3)) {
        /* Blinks: hidden on odd frames unless the game is paused. */
        if (lbl_805EE1DC || !(g_gameState.clock.frameCount & 1)) {
            Show();
        } else {
            Hide();
        }
    }
    m_recoils[0].m_dt = dt;
    m_recoils[1].m_dt = dt;
    m_aim.m_dt = dt;
    m_aim.m_aiming = m_flags.Test(0);
    UpdateModel();

    m_fireTimer -= dt;
    if (m_fireTimer <= 0.0f) {
        m_fireTimer = 0.0f;
    }
    if (m_flags.Test(1) && m_fireTimer == 0.0f) {
        m_fireTimer = 0.25f;
        {
            UnkParams_80051D10 params(m_vehicle->fn_801B66EC(), 0, m_barrels[m_barrel].m_position,
                                      m_barrels[m_barrel].m_direction);
            fn_80051C34(4, params);
            Matrix34 matrix = m_barrels[m_barrel].m_matrix;
            matrix.RotateY(DegreesToRadians(180.0f));
            fn_8005B84C(4, matrix);
            m_barrels[m_barrel].m_recoil->m_active = 1;
        }
        if (!m_vehicle->fn_801B67C4().expired()) {
            fn_8034DF48(2, m_vehicle->fn_801B67C4().lock()->field_0x54);
        }
        m_barrel++;
        if (m_barrel >= 4) {
            m_barrel = 0;
        }
    }

    if (m_sourceMaterialParam != 0) {
        m_materialParam = *m_sourceMaterialParam;
    }
}

void UnkObject_8034808C::Hide() {
    if (m_flags.Test(2)) {
        return;
    }

    if (m_motionBinding != 0) {
        RpClump *clump = m_motionBinding->GetClump();
        if (clump != 0) {
            objRpClumpForAllAtomicsToHide(clump);
        }
    }
    m_flags.Set(2);
}

void UnkObject_8034808C::Show() {
    if (!m_flags.Test(2)) {
        return;
    }

    if (m_motionBinding != 0) {
        RpClump *clump = m_motionBinding->GetClump();
        if (clump != 0) {
            objRpClumpForAllAtomicsToRender(clump);
        }
    }
    m_flags.Reset(2);
}

/* Failure paths (from the code): the clone is used without a check, like the other users of
 * RpClumpClone. */
void UnkObject_8034808C::Load() {
    ResourceManager *manager = ResourceManager::Instance();
    LandManager *worlds = LandManager::Instance();
    m_motion = stMtnCreatePlayWork(manager->GetBoneId(RESOURCE_VEHICLE, 5), 1);
    RpClump *clump = static_cast<RpClump *>(manager->GetData(RESOURCE_VEHICLE, 0x18));
    if (m_motion != 0 && clump != 0) {
        clump = RpClumpClone(clump);
        objClumpHierarchyAttach(clump);
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(clump));
        SetClumpWorld(worlds->GetWorld(index), clump);
        m_motionBinding = new MotionBinding(clump, m_motion);
        stMtnSetNodeCallback(m_motion, 0x6E, fn_80348404, &m_recoils[0]);
        stMtnSetNodeCallback(m_motion, 0x78, fn_80348404, &m_recoils[1]);
        m_barrels[0].m_recoil = &m_recoils[0];
        m_barrels[1].m_recoil = &m_recoils[1];
        m_barrels[2].m_recoil = &m_recoils[0];
        m_barrels[3].m_recoil = &m_recoils[1];
        stMtnSetNodeCallback(m_motion, 0x6F, fn_80348388, &m_barrels[0]);
        stMtnSetNodeCallback(m_motion, 0x79, fn_80348388, &m_barrels[1]);
        stMtnSetNodeCallback(m_motion, 0x70, fn_80348388, &m_barrels[2]);
        stMtnSetNodeCallback(m_motion, 0x7A, fn_80348388, &m_barrels[3]);
        stMtnSetNodeCallback(m_motion, 0x66, fn_803481C0, &m_aim);
    }
}

void UnkObject_8034808C::Release() {
    RpClump *clump = 0;
    if (m_motionBinding != 0) {
        clump = m_motionBinding->GetClump();
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_motion != 0) {
        stMtnDestroyPlayWork(m_motion);
        m_motion = 0;
    }
    if (clump != 0) {
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
        RpClumpDestroy(clump);
    }
}

void UnkObject_8034808C::UpdateModel() {
    if (m_motion != 0) {
        Matrix34 matrix;
        Matrix34ToMotionMatrix(&matrix, m_frame);
        stMtnSetMatrix(m_motion, &matrix);
        stMtnUpdatePlayWork(m_motion);
        m_motionBinding->Update();
    }
}

UnkObject_80347A18::UnkObject_80347A18(Vehicle::TVehicleBase *vehicle, Matrix34 *frame)
    : m_impl(new UnkObject_8034808C(vehicle, frame)) {}

UnkObject_80347A18::~UnkObject_80347A18() {}

void UnkObject_80347A18::fn_80347938(float dt) {
    m_impl->Update(dt);
}

void UnkObject_80347A18::fn_8034790C() {
    m_impl->m_flags.Set(1);
}

void UnkObject_80347A18::fn_803478E0() {
    m_impl->m_flags.Reset(1);
}

void UnkObject_80347A18::fn_803478B4() {
    m_impl->m_flags.Set(0);
}

void UnkObject_80347A18::fn_80347888() {
    m_impl->m_flags.Reset(0);
}

void UnkObject_80347A18::fn_8034785C() {
    m_impl->m_flags.Set(3);
}

void UnkObject_80347A18::fn_8034781C() {
    m_impl->m_flags.Reset(3);
    m_impl->Show();
}

void UnkObject_80347A18::fn_803477F8() {
    m_impl->Hide();
}

void UnkObject_80347A18::fn_803477D4() {
    m_impl->Show();
}

void UnkObject_80347A18::SetMaterialParam(const MaterialParam *parameters) {
    m_impl->m_sourceMaterialParam = parameters;
    if (m_impl->m_sourceMaterialParam == 0) {
        m_impl->m_materialParam.SetAlphaFactor(1.0f);
    }
}
