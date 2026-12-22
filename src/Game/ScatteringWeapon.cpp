/* The task that throws a weapon item out and lets it fall (class name "Impl" from the RTTI name
 * "@unnamed@ScatteringWeapon_cpp@::Impl", which also gives the file name; the task's own name is
 * "ScatteringWeapon"). It moves the item under gravity and turns it towards a rotation computed
 * from its start rotation; Update sets the task's finished flag on the conditions described there.
 * Member and method names are inferred from the code.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/MinMax.h"
#include "Game/Task.h"
#include "Game/SetWeapon.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_801BFC28.h"
#include "Game/fn_80221BA8.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace {

/* The vertical acceleration of a thrown item, in units per second squared (name inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown mechanism that stores
 * -60.0f at startup (the unit's static initialiser at USA (GUPE8P) 0x8022235C). Revisit when the
 * original initializer is found. */
static const float s_gravity = UnkStartupFloat_800E2570(-60.0f).value;

class Impl : public Task {
  public:
    /* Requires a live task manager from UnkTaskManager_8001C4F8::Instance() when called through the
     * creation functions below. When fn_8005B9D4 creates no item for itemType and arg4, the task
     * finishes at once. */
    Impl(Task *parent, const Fn8040Vector3 &position, const UnkRotation3 &rotation,
         const Fn8040Vector3 &velocity, int itemType, int arg4);
    virtual ~Impl();
    /* Requires m_item to be set (the first test reads its field_0xC without a null check). The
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
    /* 0x34 */ Fn8040Vector3 m_landPosition;
    /* 0x40 */ Fn8040Vector3 m_landDirection;
    /* 0x4C */ Fn8040Vector3 m_position;
    /* 0x58 */ Fn8040Vector3 m_velocity;
    /* 0x64 */ UnkRotation3 m_rotation;
    /* 0x70 */ UnkRotation3 m_targetRotation;
    /* 0x7C */ float m_time; /* seconds since the throw */
};
CHECK_SIZEOF(Impl, 0x80);

Impl::Impl(Task *parent, const Fn8040Vector3 &position, const UnkRotation3 &rotation,
           const Fn8040Vector3 &velocity, int itemType, int arg4)
    : Task(parent), m_rotation(0.0f, 0.0f, 0.0f), m_targetRotation(0.0f, 0.0f, 0.0f) {
    m_name = "ScatteringWeapon";
    /* As in the original, bit 1 is tested and the result discarded. */
    m_sweepFlags.Test(1);
    m_velocity = velocity;
    m_time = 0.0f;
    m_item = fn_8005B9D4(itemType, arg4);
    if (!m_item) {
        m_flags |= 1;
        return;
    }

    m_item->fn_8005F274(&lbl_805E07A0, &lbl_805E07B8);
    m_item->fn_8005F0F4(&m_position, &m_rotation, &position, &rotation);
    m_item->fn_8005F274(&m_position, &m_rotation);

    /* The target rotation points the item's -x axis along the horizontal part of that axis after
     * the start rotation (the +x axis when it is vertical). */
    Fn8040Matrix34 matrix(fn_8040FFBC(lbl_805E0720, &m_rotation, 2));
    Fn8040Vector3 axis(matrix * Fn8040Vector3(-1.0f, 0.0f, 0.0f));
    fn_8040F990(0, &axis, axis, Fn8040Vector3(0.0f, 1.0f, 0.0f));
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z < 0.0001f) {
        axis = Fn8040Vector3(1.0f, 0.0f, 0.0f);
    } else {
        fn_8040CE74(&axis);
    }
    m_targetRotation = fn_800576CC(fn_8040F760(axis));
}

Impl::~Impl() {}

/* All time comparisons are strict. When the item's field_0xC is 0, the item gets fn_8005F09C once
 * m_time exceeds 0.4 seconds, and the finished flag is set once the sweep reports ground or m_time
 * exceeds 0.8 seconds. Otherwise, when the sweep reports ground, the item is put down (PutDown)
 * and the finished flag is set. In both cases the flag is also set once m_time exceeds 10
 * seconds. Setting the flag does not end this update: the item, when present, still gets the
 * transform and its own Update below. */
void Impl::Update(float dt) {
    m_time += dt;
    Move(dt);
    Turn(dt);

    if (m_item->field_0xC == 0) {
        if (m_time > 0.4f && m_item) {
            m_item->fn_8005F09C();
        }
        if (m_sweepFlags.Test(0) || m_time > 0.8f) {
            m_flags |= 1;
        }
    } else if (m_sweepFlags.Test(0)) {
        PutDown();
        m_flags |= 1;
    }

    if (m_time > 10.0f) {
        m_flags |= 1;
    }

    if (m_item) {
        m_item->fn_8005F274(&m_position, &m_rotation);
        m_item->Update(dt);
    }
}

void Impl::Move(float dt) {
    Fn8040Vector3 gravity(0.0f, s_gravity, 0.0f);
    Fn8040Vector3 previous(m_position);

    AddVector(&m_position, m_velocity * dt + gravity * 0.5f * dt * dt);
    AddVector(&m_velocity, gravity * dt);

    Fn8040Vector3 movement(m_position - previous);
    fn_801BFC68(&m_landPosition, &m_landDirection, 0, &m_position, &movement, &m_sweepFlags, 0x2000,
                5.0f);
}

void Impl::Turn(float dt) {
    float step = 4.0f * dt;
    step = Min(step, 1.0f);
    m_rotation = fn_8040F16C(&m_rotation, &m_targetRotation, 2, step);
}

/* Requires m_item to be set (reads its field_0xC without a null check). */
void Impl::PutDown() {
    if (m_item->field_0xC != 0) {
        fn_8011E630(m_item, &m_landPosition, &m_landDirection);
    }
}

/* The probe's predicate: true for records whose flags have none of the bits 0x18 and 0xC0000
 * (that true keeps the record is inferred). */
bool IsScatterTarget(const UnkProbeFilterRecord *record) {
    return (record->flags & 0xC0018) == 0;
}

/* Probes the segment from origin to position plus twice the unit direction from origin to position.
 * When the probe returns a list, moves position to the list's first hit, lifted along the hit's
 * vector at 0x20 (taken as the surface normal) by fn_8005AE20(0.1f), and reflects velocity on that
 * normal when it points into the surface. Requires a live world from
 * ProbeWorldSingleton::Instance(), and a returned list whose first node holds a hit (neither is
 * checked). Leaves both vectors unchanged when no list is returned. */
void ClipToSurface(Fn8040Vector3 *position, Fn8040Vector3 *velocity, const Fn8040Vector3 &origin) {
    UnkProbeHit_8001E9BC *hit;
    Line segment;
    segment.start = origin;
    segment.end = *position + fn_8040CEE8(*position - origin) * 2.0f;

    CollisionResultList *hits =
        fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 1, IsScatterTarget, 0);
    if (hits != 0) {
        hit = hits->fn_8002735C()->hit;
        *position = *fn_8001E9BC(hit);
        Fn8040Vector3 normal(*fn_800266D4(hit));
        AddVector(position, *fn_800266D4(hit) * fn_8005AE20(0.1f));
        if (Dot(*velocity, normal) < 0.0f) {
            SubtractVector(velocity, normal * (2.0f * Dot(normal, *velocity)));
        }
        delete hits;
    }
}

} // namespace

/* See fn_80221BA8.h. */
void fn_80221BA8(const Fn8040Vector3 &position, const UnkRotation3 &rotation,
                 const Fn8040Vector3 &arg2, int itemType, int arg4) {
    Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(11);
    new Impl(parent, position, rotation, arg2, itemType, arg4);
}

/* See fn_80221BA8.h. */
void fn_80221B08(const Fn8040Vector3 &origin, const Fn8040Vector3 &position,
                 const UnkRotation3 &rotation, const Fn8040Vector3 &velocity, int itemType,
                 int arg4) {
    Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(11);
    Fn8040Vector3 start(position);
    Fn8040Vector3 speed(velocity);
    ClipToSurface(&start, &speed, origin);
    new Impl(parent, start, rotation, speed, itemType, arg4);
}
