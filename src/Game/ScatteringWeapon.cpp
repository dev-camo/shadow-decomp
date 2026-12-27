/* The task that throws a weapon item out and lets it fall (class name "Impl" from the RTTI name
 * "@unnamed@ScatteringWeapon_cpp@::Impl", which also gives the file name; the task's own name is
 * "ScatteringWeapon"). It moves the item under gravity and turns it towards a rotation computed
 * from its start rotation; Update sets the task's finished flag on the conditions described there.
 * Member and method names are inferred from the code.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/ScatteringWeapon.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/NearZero.h"
#include "Game/Task.h"
#include "Game/SetWeapon.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/Weapon.h"
#include "Game/WeaponItem.h"
#include "Game/fn_801BFC28.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace {

/* The vertical acceleration of a thrown item, in units per second squared (name inferred). */
static const float s_gravity = MetersToUnits(-6.0f);

class Impl : public Task {
  public:
    /* Requires a live task manager from TaskManager::Instance() when called through the creation
     * functions below. When Weapon::CreateItem creates no item for weaponKind and ammo, the task
     * finishes at once. */
    Impl(Task *parent, const Vector3 &position, const UnkRotation3 &rotation,
         const Vector3 &velocity, Weapon::Kind::Id weaponKind, int ammo);
    virtual ~Impl();
    /* Requires m_item to be set (the first test reads its m_ammo without a null check). The
     * constructor sets the finished flag when it gets no item; that Update is then not called for
     * the task is an assumption about the task manager, not established here. */
    virtual void Update(float dt);

    void Move(float dt);
    void Turn(float dt);
    void PutDown();

    /* 0x28 */ boost::shared_ptr<Weapon::Item> m_item;
    /* Passed to fn_801BFC68, which clears bit 0 and can set it again; Update reads bit 0 as
     * "ground found" (inferred). */
    /* 0x30 */ UnkBitFlags_80014E04 m_sweepFlags;
    /* fn_801BFC68 passes both to fn_801BFDD0, which assigns its probe's hit point and the hit's
     * vector at 0x20 to them when the probe hits; PutDown passes them to fn_8011E630. */
    /* 0x34 */ Vector3 m_landPosition;
    /* 0x40 */ Vector3 m_landDirection;
    /* 0x4C */ Vector3 m_position;
    /* 0x58 */ Vector3 m_velocity;
    /* 0x64 */ UnkRotation3 m_rotation;
    /* 0x70 */ UnkRotation3 m_targetRotation;
    /* 0x7C */ float m_time; /* seconds since the throw */
};
CHECK_SIZEOF(Impl, 0x80);

Impl::Impl(Task *parent, const Vector3 &position, const UnkRotation3 &rotation,
           const Vector3 &velocity, Weapon::Kind::Id weaponKind, int ammo)
    : Task(parent) {
    m_name = "ScatteringWeapon";
    /* As in the original, bit 1 is tested and the result discarded. */
    m_sweepFlags.Test(1);
    m_velocity = velocity;
    m_time = 0.0f;
    m_item = Weapon::CreateItem(weaponKind, ammo);
    if (!m_item) {
        Finish();
        return;
    }

    m_item->SetTransform(&g_zeroVector, &g_zeroRotation);
    m_item->GetTransformFromGrip(&m_position, &m_rotation, &position, &rotation);
    m_item->SetTransform(&m_position, &m_rotation);

    /* The target rotation points the item's -x axis along the horizontal part of that axis after
     * the start rotation (the +x axis when it is vertical). */
    Matrix34 matrix(GetRotatedMatrix(g_identityMatrix, &m_rotation, ROTATE_ORDER_ZXY));
    Vector3 axis(matrix * Vector3(-1.0f, 0.0f, 0.0f));
    SplitVector(0, &axis, axis, Vector3(0.0f, 1.0f, 0.0f));
    if (IsNearZero(axis)) {
        axis = Vector3(1.0f, 0.0f, 0.0f);
    } else {
        axis.Normalize();
    }
    m_targetRotation = AnglesToRotation(ForwardToAngles(axis));
}

Impl::~Impl() {}

/* All time comparisons are strict. When the item's m_ammo is 0, the item starts to blink once
 * m_time exceeds 0.4 seconds, and the finished flag is set once the sweep reports ground or m_time
 * exceeds 0.8 seconds. Otherwise, when the sweep reports ground, the item is put down (PutDown) and
 * the finished flag is set. In both cases the flag is also set once m_time exceeds 10 seconds.
 * Setting the flag does not end this update: the item, when present, still gets the transform and
 * its own Update below. */
void Impl::Update(float dt) {
    m_time += dt;
    Move(dt);
    Turn(dt);

    if (m_item->m_ammo == 0) {
        if (m_time > 0.4f && m_item) {
            m_item->StartBlink();
        }
        if (m_sweepFlags.Test(0) || m_time > 0.8f) {
            Finish();
        }
    } else if (m_sweepFlags.Test(0)) {
        PutDown();
        Finish();
    }

    if (m_time > 10.0f) {
        Finish();
    }

    if (m_item) {
        m_item->SetTransform(&m_position, &m_rotation);
        m_item->Update(dt);
    }
}

void Impl::Move(float dt) {
    Vector3 gravity(0.0f, s_gravity, 0.0f);
    Vector3 previous(m_position);

    m_position += m_velocity * dt + gravity * 0.5f * dt * dt;
    m_velocity += gravity * dt;

    Vector3 movement(m_position - previous);
    fn_801BFC68(&m_landPosition, &m_landDirection, 0, &m_position, &movement, &m_sweepFlags, 0x2000,
                5.0f);
}

void Impl::Turn(float dt) {
    float step = 4.0f * dt;
    step = Min(step, 1.0f);
    m_rotation = SlerpRotation(&m_rotation, &m_targetRotation, ROTATE_ORDER_ZXY, step);
}

/* Requires m_item to be set (reads its m_ammo without a null check). */
void Impl::PutDown() {
    if (m_item->m_ammo != 0) {
        fn_8011E630(m_item, &m_landPosition, &m_landDirection);
    }
}

/* The probe's predicate: true for records whose flags have none of the bits 0x18 and 0xC0000
 * (that true keeps the record is inferred). */
bool IsScatterTarget(const UnkProbeFilterRecord *record) {
    return (record->flags & 0xC0018) == 0;
}

/* Probes the segment that starts at origin and ends 0.2 metres beyond position. When the probe
 * returns a list, moves position to the list's first hit, lifted 0.1 metres along the hit's vector
 * at 0x20 (taken as the surface normal), and reflects velocity on that normal when it points into
 * the surface. Requires a live world from ProbeWorldSingleton::Instance(), and a returned list
 * whose first node holds a hit (neither is checked). Leaves both vectors unchanged when no list is
 * returned. */
void ClipToSurface(Vector3 *position, Vector3 *velocity, const Vector3 &origin) {
    Line segment;
    segment.start = origin;
    segment.end = *position + (*position - origin).Normalized() * MetersToUnits(0.2f);

    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(
        &segment, 1, CULLING_GROUP_1, IsScatterTarget, 0);
    if (hits != 0) {
        UnkProbeHit_8001E9BC *hit = hits->GetFirst()->GetHit();
        *position = hit->GetPoint();
        Vector3 normal(hit->GetNormal());
        *position += hit->GetNormal() * MetersToUnits(0.1f);
        if (Dot(*velocity, normal) < 0.0f) {
            *velocity -= normal * (2.0f * Dot(normal, *velocity));
        }
        delete hits;
    }
}

} // namespace

/* See ScatteringWeapon.h. */
void SpawnScatteringWeapon(const Vector3 &position, const UnkRotation3 &rotation,
                           const Vector3 &velocity, Weapon::Kind::Id weaponKind, int ammo) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    new Impl(parent, position, rotation, velocity, weaponKind, ammo);
}

/* See ScatteringWeapon.h. */
void SpawnScatteringWeaponClipped(const Vector3 &origin, const Vector3 &position,
                                  const UnkRotation3 &rotation, const Vector3 &velocity,
                                  Weapon::Kind::Id weaponKind, int ammo) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    Vector3 start(position);
    Vector3 speed(velocity);
    ClipToSurface(&start, &speed, origin);
    new Impl(parent, start, rotation, speed, weaponKind, ammo);
}
