/* Vehicle::WalkerCannonModel and its implementation (USA (GUPE8P) 0x80347770-0x8034888C).
 * File name inferred from the class name; definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Vehicle/WalkerCannonModel.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MinMax.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/Math/SafeAcos.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/GadgetUserData.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionUtility.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"

/* The aim's turn rate, 300 degrees per second in radians (name inferred). */
static const float s_turnRate = DegreesToRadians(300.0f);

namespace Vehicle {

/* The cannon itself (0x1C4 bytes; constructor at USA (GUPE8P) 0x8034808C; class and nested struct
 * names inferred): a clone of the clump in CANNON.DFF, driven by a motion with the bones of
 * CANNON.BON, with callbacks on the motion's bones for the turret, the four barrels and the two
 * recoiling barrel pairs. Member names are inferred from what the code does with them.
 *
 * Load sets m_motion before checking the clump. It sets m_motionBinding and connects each barrel to
 * its recoil only if both resources exist. Each muzzle callback must fill its barrel's matrix,
 * position and direction before it fires. The vehicle and frame must outlive the cannon. */
class WalkerCannonModel::Impl {
  public:
    /* The recoil of one barrel pair (constructor at USA (GUPE8P) 0x80348188). The motion callback
     * for its bone moves the bone back along z while m_active is set, to -2, then clears m_active
     * and lets it return at 15 units per second. Member names inferred. */
    struct BarrelRecoil {
        BarrelRecoil() {
            m_offset.Clear();
            m_active = 0;
        }

        /* 0x00 */ Vector3 m_offset;
        /* Set by the cannon's fire step; cleared when the recoil reaches its end. */
        /* 0x0C */ int m_active;
        /* The frame time, stored by the cannon's update for the callback. */
        /* 0x10 */ float m_dt;
    };

    /* One of the four barrels (constructor at USA (GUPE8P) 0x80348184). The motion callback for
     * its muzzle bone stores the bone matrix, its translation and its -z axis; the cannon fires
     * from that position along that direction. Member names inferred. */
    struct BarrelState {
        BarrelState() {}

        /* 0x00 */ Matrix34 m_matrix;
        /* 0x30 */ Vector3 m_position;
        /* 0x3C */ Vector3 m_direction;
        /* The recoil of the pair this barrel belongs to (barrels 0 and 2 share the first). */
        /* 0x48 */ BarrelRecoil *m_recoil;
    };

    /* The aim of the turret bone (constructor at USA (GUPE8P) 0x80348180). Member names
     * inferred. */
    struct TurretAim {
        TurretAim() {}

        /* The direction the turret points; turned towards m_target after the inverse of the bone's
         * matrix has been applied to that. */
        /* 0x00 */ Vector3 m_forward;
        /* The direction to turn to, as the bone's matrix gives it. */
        /* 0x0C */ Vector3 m_target;
        /* 0x18 */ float m_dt;
        /* FLAG_AIM of the cannon: aim at the nearest target instead of straight ahead. */
        /* 0x1C */ bool m_aiming;
    };

    Impl(TVehicleBase *vehicle, Matrix34 *frame);
    ~Impl();

    void Update(float dt);
    void Hide();
    void Show();

    /* 0x000 */ TVehicleBase *m_vehicle;
    /* 0x004 */ Matrix34 *m_frame;
    /* 0x008 */ _stMtnPlayWork *m_motion;
    /* 0x00C */ MotionBinding *m_motionBinding;
    /* 0x010 */ BarrelRecoil m_recoils[2];
    /* 0x038 */ BarrelState m_barrels[4];
    /* 0x168 */ TurretAim m_aim;
    /* WalkerCannonModel::Flag bits. */
    /* 0x188 */ BitSet32 m_flags;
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

    Impl(const Impl &);
    Impl &operator=(const Impl &);
};
CHECK_SIZEOF_GC(WalkerCannonModel::Impl::BarrelRecoil, 0x14);
CHECK_SIZEOF_GC(WalkerCannonModel::Impl::BarrelState, 0x4C);
CHECK_SIZEOF_GC(WalkerCannonModel::Impl::TurretAim, 0x20);
CHECK_SIZEOF_GC(WalkerCannonModel::Impl, 0x1C4);
CHECK_SIZEOF_PS2(WalkerCannonModel::Impl, 0x280);

/* The direction from the turret bone's matrix to the nearest target that is in front of it, not too
 * far above or below and within the range of Weapon::Kind::AntiAircraftRifle (and within the
 * target's own radius, when that is not negative); without one, the bone's forward direction with
 * its height removed (name inferred). */
static Vector3 FindAimDirection(Matrix34 *matrix) {
    Vector3 position;
    Vector3 forward;
    position = GetTranslation(matrix);
    forward = matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f));
    if (forward.y < 0.0f) {
        forward.y = 0.0f;
        forward.Normalize();
    }

    /* CreateSearchList's result is used without a null check. */
    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(TargetManager::Instance()->CreateSearchList());
    /* cos(60 degrees): within 60 degrees of the forward direction. */
    searchList->KeepInCone(position, forward, 0.5f);
    /* Above the plane whose normal is the bone's (0, sin 60, cos 60) direction. */
    Vector3 tilted = matrix->TransformDirection(Vector3(0.0f, 0.8660254f, 0.5f));
    searchList->KeepInCone(position, tilted, 0.0f);
    searchList->KeepFacing(position);
    searchList->KeepFlags(Target::Status::Weapon);
    boost::weak_ptr<Target> nearest = searchList->FindNearest(position);
    if (!nearest.expired()) {
        /* Locked after the expiry check and used without a null check. */
        boost::shared_ptr<Target> target = nearest.lock();
        float radius = target->m_range;
        Vector3 point = target->GetClosestPoint(&position);
        float distanceSq = DistanceSquared(point, position);
        if (radius < 0.0f || distanceSq < radius * radius) {
            float range = Weapon::Bullet::GetRange(Weapon::Kind::AntiAircraftRifle);
            if (distanceSq < range * range) {
                return (point - position).Normalized();
            }
        }
    }
    return forward;
}

/* Motion callback of the recoiling bones (0x6E and 0x78; name inferred). */
static void RecoilNodeCallback(_stMtnCallbackParam *data) {
    WalkerCannonModel::Impl::BarrelRecoil *recoil =
        static_cast<WalkerCannonModel::Impl::BarrelRecoil *>(data->argument);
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

/* Motion callback of the muzzle bones (0x6F, 0x79, 0x70 and 0x7A; name inferred). */
static void MuzzleNodeCallback(_stMtnCallbackParam *data) {
    WalkerCannonModel::Impl::BarrelState *barrel =
        static_cast<WalkerCannonModel::Impl::BarrelState *>(data->argument);
    MotionMatrixToMatrix34(&barrel->m_matrix, data->matrix);
    barrel->m_position = GetTranslation(&barrel->m_matrix);
    barrel->m_direction = barrel->m_matrix.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
}

/* Motion callback of the turret bone (0x66; name inferred): turns m_forward towards the target
 * direction, by at most s_turnRate per second and at most half of the remaining angle per call,
 * then yaws and pitches the bone to it. */
static void TurretNodeCallback(_stMtnCallbackParam *data) {
    WalkerCannonModel::Impl::TurretAim *aim =
        static_cast<WalkerCannonModel::Impl::TurretAim *>(data->argument);
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, data->matrix);
    if (aim->m_aiming) {
        aim->m_target = FindAimDirection(&matrix);
    } else {
        aim->m_target = matrix.TransformDirection(Vector3(0.0f, 0.0f, 1.0f));
    }

    Vector3 local = matrix.Inverse().TransformDirection(aim->m_target);
    float angle = SafeAcos(Dot(aim->m_forward, local));
    if (!IsNearZero(angle)) {
        float step = Min(s_turnRate * aim->m_dt / angle, 0.5f);
        Vector3 axis = Cross(aim->m_forward, local).Normalized();
        Matrix34 rotation = AxisAngleToMatrix(axis, step * angle);
        aim->m_forward = rotation * aim->m_forward;
        aim->m_forward.Normalize();
    } else {
        aim->m_forward = local;
    }

    Angle3 rotation = ZAxisToRotation(&aim->m_forward);
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    Matrix34ToMotionMatrix(data->matrix, &matrix);
}

WalkerCannonModel::Impl::Impl(TVehicleBase *vehicle, Matrix34 *frame)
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
    if (m_motionBinding) {
        RpClump *clump = m_motionBinding->GetClump();
        if (clump) {
            SetClumpMaterialParam(clump, &m_materialParam);
        }
    }
}

WalkerCannonModel::Impl::~Impl() {
    Release();
}

/* Unchecked contract: the weak pointer that m_vehicle->GetDriver() returns is locked after its
 * expiry check without a second check, so its object must stay live between the two. The lock comes
 * from a fresh call, so the vehicle must keep returning the same pointer. */
void WalkerCannonModel::Impl::Update(float dt) {
    //! @bug Without a clump, UpdateModel can call through an unset m_motionBinding. Without motion,
    //! firing reads barrel positions that the muzzle callbacks never filled.
    /* Matching workaround: the original calls UpdateModel at USA (GUPE8P) 0x80347E60 without
     * testing m_motionBinding. Keep an unloaded cannon idle in portable builds. Revisit if the
     * caller guarantees both resources. */
#ifndef SHADOW_MATCHING
    if (!m_motionBinding) {
        return;
    }
#endif
    if (m_flags.Test(FLAG_BLINKING)) {
        /* Blinks: hidden on odd frames unless the game is paused. */
        if (g_tasksPaused || !(g_gameState.clock.frameCount & 1)) {
            Show();
        } else {
            Hide();
        }
    }
    m_recoils[0].m_dt = dt;
    m_recoils[1].m_dt = dt;
    m_aim.m_dt = dt;
    m_aim.m_aiming = m_flags.Test(FLAG_AIM);
    UpdateModel();

    m_fireTimer -= dt;
    if (m_fireTimer <= 0.0f) {
        m_fireTimer = 0.0f;
    }
    if (m_flags.Test(FLAG_FIRE) && m_fireTimer == 0.0f) {
        m_fireTimer = 0.25f;
        {
            Weapon::Bullet::BulletParam params(
                m_vehicle->GetShotOwner(), Weapon::Bullet::Side::Player,
                m_barrels[m_barrel].m_position, m_barrels[m_barrel].m_direction);
            Weapon::Bullet::Create(Weapon::Kind::AntiAircraftRifle, params);
            Matrix34 matrix = m_barrels[m_barrel].m_matrix;
            matrix.RotateY(DegreesToRadians(180.0f));
            Weapon::PlayShootEffect(Weapon::Kind::AntiAircraftRifle, matrix);
            m_barrels[m_barrel].m_recoil->m_active = 1;
        }
        if (!m_vehicle->GetDriver().expired()) {
            Vibration::Start(2, m_vehicle->GetDriver().lock()->GetUserID());
        }
        m_barrel++;
        if (m_barrel >= 4) {
            m_barrel = 0;
        }
    }

    if (m_sourceMaterialParam) {
        m_materialParam = *m_sourceMaterialParam;
    }
}

void WalkerCannonModel::Impl::Hide() {
    if (m_flags.Test(FLAG_HIDDEN)) {
        return;
    }

    if (m_motionBinding) {
        RpClump *clump = m_motionBinding->GetClump();
        if (clump) {
            objRpClumpForAllAtomicsToHide(clump);
        }
    }
    m_flags.Set(FLAG_HIDDEN);
}

void WalkerCannonModel::Impl::Show() {
    if (!m_flags.Test(FLAG_HIDDEN)) {
        return;
    }

    if (m_motionBinding) {
        RpClump *clump = m_motionBinding->GetClump();
        if (clump) {
            objRpClumpForAllAtomicsToRender(clump);
        }
    }
    m_flags.Reset(FLAG_HIDDEN);
}

/* Failure paths (from the code): the clone is used without a check, like the other users of
 * RpClumpClone. */
void WalkerCannonModel::Impl::Load() {
    ResourceManager *manager = ResourceManager::Instance();
    LandManager *worlds = LandManager::Instance();
    m_motion =
        stMtnCreatePlayWork(manager->GetBoneId(RESOURCE_VEHICLE, VehicleFile::CANNON_BON), 1);
    RpClump *clump =
        static_cast<RpClump *>(manager->GetData(RESOURCE_VEHICLE, VehicleFile::CANNON_DFF));
    if (m_motion && clump) {
        clump = RpClumpClone(clump);
        objClumpHierarchyAttach(clump);
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(clump));
        SetClumpWorld(worlds->GetWorld(index), clump);
        m_motionBinding = new MotionBinding(clump, m_motion);
        stMtnSetNodeCallback(m_motion, 0x6E, RecoilNodeCallback, &m_recoils[0]);
        stMtnSetNodeCallback(m_motion, 0x78, RecoilNodeCallback, &m_recoils[1]);
        m_barrels[0].m_recoil = &m_recoils[0];
        m_barrels[1].m_recoil = &m_recoils[1];
        m_barrels[2].m_recoil = &m_recoils[0];
        m_barrels[3].m_recoil = &m_recoils[1];
        stMtnSetNodeCallback(m_motion, 0x6F, MuzzleNodeCallback, &m_barrels[0]);
        stMtnSetNodeCallback(m_motion, 0x79, MuzzleNodeCallback, &m_barrels[1]);
        stMtnSetNodeCallback(m_motion, 0x70, MuzzleNodeCallback, &m_barrels[2]);
        stMtnSetNodeCallback(m_motion, 0x7A, MuzzleNodeCallback, &m_barrels[3]);
        stMtnSetNodeCallback(m_motion, 0x66, TurretNodeCallback, &m_aim);
    }
}

void WalkerCannonModel::Impl::Release() {
    RpClump *clump = 0;
    if (m_motionBinding) {
        clump = m_motionBinding->GetClump();
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_motion) {
        stMtnDestroyPlayWork(m_motion);
        m_motion = 0;
    }
    if (clump) {
        RpWorld *world = RpClumpGetWorld(clump);
        if (world) {
            RpWorldRemoveClump(world, clump);
        }
        RpClumpDestroy(clump);
    }
}

void WalkerCannonModel::Impl::UpdateModel() {
    if (m_motion) {
        Matrix34 matrix;
        Matrix34ToMotionMatrix(&matrix, m_frame);
        stMtnSetMatrix(m_motion, &matrix);
        stMtnUpdatePlayWork(m_motion);
        m_motionBinding->Update();
    }
}

WalkerCannonModel::WalkerCannonModel(TVehicleBase *vehicle, Matrix34 *frame)
    : m_impl(new Impl(vehicle, frame)) {}

WalkerCannonModel::~WalkerCannonModel() {}

void WalkerCannonModel::Update(float dt) {
    m_impl->Update(dt);
}

void WalkerCannonModel::StartFire() {
    m_impl->m_flags.Set(FLAG_FIRE);
}

void WalkerCannonModel::StopFire() {
    m_impl->m_flags.Reset(FLAG_FIRE);
}

void WalkerCannonModel::StartAim() {
    m_impl->m_flags.Set(FLAG_AIM);
}

void WalkerCannonModel::StopAim() {
    m_impl->m_flags.Reset(FLAG_AIM);
}

void WalkerCannonModel::StartBlink() {
    m_impl->m_flags.Set(FLAG_BLINKING);
}

void WalkerCannonModel::StopBlink() {
    m_impl->m_flags.Reset(FLAG_BLINKING);
    m_impl->Show();
}

void WalkerCannonModel::Hide() {
    m_impl->Hide();
}

void WalkerCannonModel::Show() {
    m_impl->Show();
}

void WalkerCannonModel::SetMaterialParam(const MaterialParam *parameters) {
    m_impl->m_sourceMaterialParam = parameters;
    if (!m_impl->m_sourceMaterialParam) {
        m_impl->m_materialParam.SetAlphaFactor(1.0f);
    }
}

} // namespace Vehicle
