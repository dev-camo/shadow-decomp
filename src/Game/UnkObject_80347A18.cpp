#include "Game/UnkObject_80347A18.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/SetClumpWorld.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResource_80012700.h"
#include "Game/WeaponItem.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_804157E8_motion_control.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"

/* The largest share of the remaining turn that the aim callback takes in one frame (name
 * inferred). */
static float s_maxTurnStep = 0.5f;
/* The aim's turn rate, 300 degrees per second in radians (name inferred). */
static float s_turnRate = DegreesToRadians(300.0f);

/* The recoil of one barrel pair (placeholder name after its constructor, USA (GUPE8P)
 * 0x80348188). The motion callback for its bone moves the bone back along z while m_active is set,
 * to -2, then clears m_active and lets it return at 15 units per second. Member names inferred. */
struct UnkObject_80348188 {
    UnkObject_80348188() {
        fn_8040CE60(&m_offset);
        m_active = 0;
    }

    /* 0x00 */ Fn8040Vector3 m_offset;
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

    /* 0x00 */ Fn8040Matrix34 m_matrix;
    /* 0x30 */ Fn8040Vector3 m_position;
    /* 0x3C */ Fn8040Vector3 m_direction;
    /* The recoil of the pair this barrel belongs to (barrels 0 and 2 share the first). */
    /* 0x48 */ UnkObject_80348188 *m_recoil;
};
CHECK_SIZEOF(UnkObject_80348184, 0x4C);

/* The aim of the turret bone (placeholder name after its constructor, USA (GUPE8P) 0x80348180).
 * Member names inferred. */
struct UnkObject_80348180 {
    UnkObject_80348180() {}

    /* The direction the turret points; turned towards m_target after fn_8040BEF8's matrix of the
     * bone has been applied to that. */
    /* 0x00 */ Fn8040Vector3 m_forward;
    /* The direction to turn to, as the bone's matrix gives it. */
    /* 0x0C */ Fn8040Vector3 m_target;
    /* 0x18 */ float m_dt;
    /* Flag 0 of the cannon: aim at the nearest target instead of straight ahead. */
    /* 0x1C */ bool m_aiming;
};
CHECK_SIZEOF(UnkObject_80348180, 0x20);

/* The cannon itself (placeholder name after its constructor, USA (GUPE8P) 0x8034808C): a clone of
 * the clump in file 0x18 of resource 3, driven by the motion of pack 5 of that resource, with
 * callbacks on the motion's bones for the turret, the four barrels and the two recoiling barrel
 * pairs. Member names are inferred from what the code does with them.
 *
 * Unchecked contracts: Load stores m_motion before it tests the clump, and sets m_model only when
 * both exist. When the clump is missing, m_model keeps whatever the allocation held in the
 * matching build (portable builds set it to 0), and the constructor, Show, Hide and Release read
 * it all the same; UpdateModel calls m_model->fn_800159AC() whenever m_motion is set, so a
 * missing clump (or a failed allocation of the model) makes that call through an unset or null
 * pointer. The barrels' m_recoil is set only by a successful Load, and their matrix, position
 * and direction only by the muzzle callbacks it registers, so firing (flag 1) requires a
 * successful load. m_vehicle and m_frame must outlive the object. */
class UnkObject_8034808C {
  public:
    UnkObject_8034808C(Vehicle::TVehicleBase *vehicle, Fn8040Matrix34 *frame);
    ~UnkObject_8034808C();

    void Update(float dt);
    void Hide();
    void Show();

    /* 0x000 */ Vehicle::TVehicleBase *m_vehicle;
    /* 0x004 */ Fn8040Matrix34 *m_frame;
    /* 0x008 */ _stMtnPlayWork *m_motion;
    /* 0x00C */ Unk80015A7C *m_model;
    /* 0x010 */ UnkObject_80348188 m_recoils[2];
    /* 0x038 */ UnkObject_80348184 m_barrels[4];
    /* 0x168 */ UnkObject_80348180 m_aim;
    /* Bit 0: aim at targets; bit 1: fire; bit 2: hidden; bit 3: blink. */
    /* 0x188 */ UnkBitFlags_80014E04 m_flags;
    /* Seconds until the next shot. */
    /* 0x18C */ float m_fireTimer;
    /* The barrel that fires next, 0 to 3. */
    /* 0x190 */ int m_barrel;
    /* The material parameters copied into m_materialParams each update when set. */
    /* 0x194 */ const Unk801A35ACParameters *m_parameters;
    /* 0x198 */ Unk801A35ACParameters m_materialParams;

  private:
    void Load();
    void Release();
    void UpdateModel();

    UnkObject_8034808C(const UnkObject_8034808C &);
    UnkObject_8034808C &operator=(const UnkObject_8034808C &);
};
CHECK_SIZEOF(UnkObject_8034808C, 0x1C4);

/* Not matching: the unit's .sdata2 holds 0.5f before -1.0f, the original -1.0f before 0.5f (USA
 * (GUPE8P) 0x805FA320 and 0x805FA324). The code that uses them matches; only the order in which the
 * literals are first created differs. Revisit with the unit's other residual below. */

/* The direction from the turret bone's matrix to the nearest target that is in front of it, not
 * too far above or below and within weapon 4's range (and within the target's own radius, when
 * that is not negative); without one, the bone's forward direction with its height removed. */
static Fn8040Vector3 fn_803484BC(Fn8040Matrix34 *matrix) {
    Fn8040Vector3 position;
    Fn8040Vector3 forward;
    position = fn_8040FB08(matrix);
    forward = fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f));
    if (forward.y < 0.0f) {
        forward.y = 0.0f;
        fn_8040CE74(&forward);
    }

    /* CreateSearchList's result is used without a null check. */
    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    /* cos(60 degrees): within 60 degrees of the forward direction. */
    searchList.get()->KeepInCone(position, forward, 0.5f);
    /* Above the plane whose normal is the bone's (0, sin 60, cos 60) direction. */
    Fn8040Vector3 tilted = fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.8660254f, 0.5f));
    searchList.get()->KeepInCone(position, tilted, 0.0f);
    searchList.get()->KeepFacing(position);
    searchList.get()->KeepFlags(0x800);
    boost::weak_ptr<Target> nearest = searchList.get()->FindNearest(position);
    if (!nearest.expired()) {
        /* Locked after the expiry check and used without a null check. */
        boost::shared_ptr<Target> target = nearest.lock();
        float radius = target->field_0x20;
        Fn8040Vector3 point = target->fn_801E73EC(&position);
        float distanceSq = fn_8040D180(point, position);
        if (radius < 0.0f || distanceSq < radius * radius) {
            float range = fn_80051AC8(4);
            if (distanceSq < range * range) {
                return fn_8040CEE8(point - position);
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
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, data->matrix);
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
    fn_8040B59C(&matrix, recoil->m_offset);
    fn_800163F4(data->matrix, &matrix);
}

/* Motion callback of the muzzle bones (0x6F, 0x79, 0x70 and 0x7A). */
static void fn_80348388(_stMtnCallbackParam *data) {
    UnkObject_80348184 *barrel = static_cast<UnkObject_80348184 *>(data->argument);
    fn_80016370(&barrel->m_matrix, data->matrix);
    barrel->m_position = fn_8040FB08(&barrel->m_matrix);
    barrel->m_direction = fn_8040B618(barrel->m_matrix, Fn8040Vector3(0.0f, 0.0f, -1.0f));
}

/* Motion callback of the turret bone (0x66): turns m_forward towards the target direction by at
 * most s_turnRate per second (and at most s_maxTurnStep of the remaining angle), then yaws and
 * pitches the bone to it. */
static void fn_803481C0(_stMtnCallbackParam *data) {
    UnkObject_80348180 *aim = static_cast<UnkObject_80348180 *>(data->argument);
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, data->matrix);
    if (aim->m_aiming) {
        aim->m_target = fn_803484BC(&matrix);
    } else {
        aim->m_target = fn_8040B618(matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f));
    }

    Fn8040Vector3 local = fn_8040B618(fn_8040BEF8(&matrix), aim->m_target);
    float angle = fn_80015D68(fn_8040CF90(aim->m_forward, local));
    if (!fn_8000A950(angle)) {
        float step = fn_800704AC(s_turnRate * aim->m_dt / angle, s_maxTurnStep);
        Fn8040Vector3 axis = fn_8040CEE8(fn_8040CFB8(aim->m_forward, local));
        Fn8040Matrix34 rotation = fn_8040FD8C(axis, step * angle);
        aim->m_forward = fn_8040B67C(rotation, aim->m_forward);
        fn_8040CE74(&aim->m_forward);
    } else {
        aim->m_forward = local;
    }

    UnkRotation3 rotation = fn_8040F7F8(&aim->m_forward);
    fn_8040B848(&matrix, rotation.y);
    fn_8040B884(&matrix, rotation.x);
    fn_800163F4(data->matrix, &matrix);
}

UnkObject_8034808C::UnkObject_8034808C(Vehicle::TVehicleBase *vehicle, Fn8040Matrix34 *frame)
    : m_vehicle(vehicle), m_frame(frame), m_motion(0) {
    /* m_model is set only by Load, and only when the motion and the clump both exist; the test
     * below reads it either way (USA (GUPE8P) 0x80348148). Portable builds initialise it. */
#ifndef SHADOW_MATCHING
    m_model = 0;
#endif
    Load();
    m_aim.m_aiming = false;
    m_aim.m_dt = 0.0f;
    m_aim.m_forward = Fn8040Vector3(0.0f, 0.0f, 1.0f);
    m_fireTimer = 0.0f;
    m_barrel = 0;
    m_parameters = 0;
    if (m_model != 0 && m_model->field_0x0 != 0) {
        fn_80038198(m_model->field_0x0, &m_materialParams);
    }
}

/* Matching workaround: auto_inline around this destructor, the form used for checked_delete chains.
 * The original keeps checked_delete<UnkObject_8034808C> (USA (GUPE8P) 0x803479F4) out of line and
 * has it call this destructor. With the pragma, checked_delete stays out of line but this
 * one-call destructor is expanded into it (0x38 bytes instead of 0x24); without it, checked_delete
 * is also expanded into ~scoped_ptr. That copy is the unit's only differing function, so the unit
 * is NonMatching. Revisit with the destructor pragma decision: the original keeps this short
 * destructor out of line, which the pragma does not reproduce. */
#pragma auto_inline on
UnkObject_8034808C::~UnkObject_8034808C() {
    Release();
}
#pragma auto_inline reset

/* Unchecked contract: the weak pointer that m_vehicle->fn_801B67C4() returns is locked after its
 * expiry check without a second check, so its object must stay live between the two. The lock
 * comes from a fresh call, so the vehicle must keep returning the same pointer. */
void UnkObject_8034808C::Update(float dt) {
    if (m_flags.Test(3)) {
        /* Blinks: hidden on odd frames unless the game is paused. */
        if (lbl_805EE1DC || !(lbl_8057D6A0.field_0x88.field_0x0 & 1)) {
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
            Fn8040Matrix34 matrix = m_barrels[m_barrel].m_matrix;
            fn_8040B848(&matrix, DegreesToRadians(180.0f));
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

    if (m_parameters != 0) {
        m_materialParams = *m_parameters;
    }
}

void UnkObject_8034808C::Hide() {
    if (!m_flags.Test(2)) {
        if (m_model != 0 && m_model->field_0x0 != 0) {
            fn_80038FC0(m_model->field_0x0);
        }
        m_flags.Set(2);
    }
}

void UnkObject_8034808C::Show() {
    if (m_flags.Test(2)) {
        if (m_model != 0 && m_model->field_0x0 != 0) {
            fn_80038F94(m_model->field_0x0);
        }
        m_flags.Reset(2);
    }
}

/* Failure paths (from the code): the clone is used without a check, like the other users of
 * fn_80457090. */
void UnkObject_8034808C::Load() {
    UnkResourceManager_800122D4 *manager = UnkResourceManager_800122D4::Instance();
    UnkManager_8003A840 *worlds = fn_8003A840();
    m_motion = fn_8041B908(manager->GetPackId(3, 5), 1);
    RpClump *clump = static_cast<RpClump *>(manager->GetData(3, 0x18));
    if (m_motion != 0 && clump != 0) {
        clump = fn_80457090(clump);
        fn_80038C84(clump);
        int index = fn_80169350(fn_80169364(clump));
        SetClumpWorld(fn_800593D0(worlds, index), clump);
        m_model = new Unk80015A7C(clump, m_motion);
        fn_80415808(m_motion, 0x6E, fn_80348404, &m_recoils[0]);
        fn_80415808(m_motion, 0x78, fn_80348404, &m_recoils[1]);
        m_barrels[0].m_recoil = &m_recoils[0];
        m_barrels[1].m_recoil = &m_recoils[1];
        m_barrels[2].m_recoil = &m_recoils[0];
        m_barrels[3].m_recoil = &m_recoils[1];
        fn_80415808(m_motion, 0x6F, fn_80348388, &m_barrels[0]);
        fn_80415808(m_motion, 0x79, fn_80348388, &m_barrels[1]);
        fn_80415808(m_motion, 0x70, fn_80348388, &m_barrels[2]);
        fn_80415808(m_motion, 0x7A, fn_80348388, &m_barrels[3]);
        fn_80415808(m_motion, 0x66, fn_803481C0, &m_aim);
    }
}

void UnkObject_8034808C::Release() {
    RpClump *clump = 0;
    if (m_model != 0) {
        clump = m_model->field_0x0;
        delete m_model;
        m_model = 0;
    }
    if (m_motion != 0) {
        fn_8041B884(m_motion);
        m_motion = 0;
    }
    if (clump != 0) {
        RpWorld *world = fn_8046256C(clump);
        if (world != 0) {
            fn_804623EC(world, clump);
        }
        fn_80457468(clump);
    }
}

void UnkObject_8034808C::UpdateModel() {
    if (m_motion != 0) {
        Fn8040Matrix34 matrix;
        fn_800163F4(&matrix, m_frame);
        fn_804172D8(m_motion, &matrix);
        fn_80415EA4(m_motion);
        m_model->fn_800159AC();
    }
}

UnkObject_80347A18::UnkObject_80347A18(Vehicle::TVehicleBase *vehicle, Fn8040Matrix34 *frame)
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

void UnkObject_80347A18::fn_80347770(const Unk801A35ACParameters *parameters) {
    m_impl->m_parameters = parameters;
    if (m_impl->m_parameters == 0) {
        m_impl->m_materialParams.ResetAlphaFactors();
    }
}
