/* The Boss::Diablon::Parts::Body part (behaviour in the class comment). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The callbacks of the attack objects are boost::function objects built with
 * boost::bind(&Body::member, this, _1); their manager, invoker and copy functions come from the
 * boost headers. */
#include "Game/DiablonPartsBody.h"
#include "Game/AngleConversion.h"
/* Matching workaround: included for its never-called CastToCharaColliBaseCharInfo, which stands in
 * for the original's unknown inline function: the unit's .data starts with the 0xC-byte RTTI base
 * list naming CharaColliBase (USA (GUPE8P) 0x805589D8), as in the files listed in that header.
 * Without it, CreateAttack also differs. Revisit with the original inline function. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonController.h"
#include "Game/DiablonEffect.h"
#include "Game/DiablonPartsBarrier.h"
#include "Game/DiablonPartsBeam.h"
#include "Game/DiablonPartsBomb.h"
#include "Game/DiablonPartsCharge.h"
#include "Game/DiablonPartsChargeMeter.h"
#include "Game/DiablonPartsHead.h"
#include "Game/DiablonPartsShoulder.h"
#include "Game/EggLastMech.h"
#include "Game/MaterialBlink.h"
#include "Game/MinMax.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/UnkManager_80109D64.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResult;

/* Nothing in this file reads this float; the original only stores 10 in it at startup.
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the original type of this variable.
 * The original sets it with a start-up function in .ctors (USA (GUPE8P) 0x802D7B58; a constant
 * float initialiser would be emitted as initialised .sdata data instead), and the shared stand-in
 * reproduces that function. Revisit when the original wrapper type or a reader of the value is
 * found. */
static UnkStartupFloat_800E2570 s_unusedValue(10.0f);

namespace Boss {
namespace Diablon {
namespace Parts {

/* The colliders, in the order of nodes 13 to 20 of the model description below. */
static const Body::ColliderDesc s_colliders[8] = {
    {15.0f, 0, 1, -99}, {18.0f, 0, 0, -99}, {18.0f, 0, 0, -99}, {15.0f, 1, 0, -99},
    {14.0f, 1, 0, 1},   {17.0f, 1, 0, 1},   {14.0f, 1, 0, 0},   {17.0f, 1, 0, 0},
};

/* The motions that the motion indices of OnAction and fn_802DA85C select. */
static const UnkDiablonModelMotion_80501A2C s_motions[23] = {
    {10, 0}, {9, 0},  {21, 0}, {20, 0}, {25, 0}, {23, 0}, {24, 0}, {22, 0},
    {13, 0}, {14, 0}, {15, 0}, {2, 0},  {1, 0},  {19, 0}, {18, 0}, {7, 0},
    {5, 0},  {8, 0},  {6, 0},  {12, 0}, {3, 0},  {4, 0},  {11, 0},
};

/* The frames of the model's nodes: 0 to 8 are the matrices of the head (0 and 6), the charge
 * meters (1, 2), the shoulders (3, 4), the beam (5), the charge part and the barrier (7) and the
 * bomb (8); 9 to 12 those of m_effects; 13 to 20 those of the colliders. */
static const s32 s_frameIds[21] = {
    4032, 4060, 4070, 4046, 4056, 6000, 8000, 7000, 4010, 5001, 5002,
    5003, 5004, 4032, 4056, 4046, 4020, 4052, 4053, 4042, 4043,
};

static const UnkDiablonModelDesc_80501B38 s_modelDesc = {
    2, 10, s_motions, 23, s_frameIds, 21,
};

/* Creates the other parts at the matrices of the model's nodes (indices into s_frameIds), then
 * the effects and the colliders. diablon must be live. */
Body::Body(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *rootMatrix)
    : ModelBase(parent, "Body", diablon, &s_modelDesc, rootMatrix) {
    field_0x1C = 1;
    fn_802D82F0(this, diablon, fn_802DA7B8(0), fn_802DA7B8(6));
    fn_802D80A0(this, diablon, fn_802DA7B8(1));
    fn_802D8044(this, diablon, fn_802DA7B8(2));
    fn_802D86B4(this, diablon, fn_802DA7B8(3));
    fn_802D86B4(this, diablon, fn_802DA7B8(4));
    fn_802D7B64(this, diablon, fn_802DA7B8(7));
    fn_802E8938(this, diablon, fn_802DA7B8(7));
    StartEffects();
    CreateColliders();
}

/* The effect element behind field_0x48 is used only while it has not expired, and its locked
 * pointer is trusted to be non-null then (unchecked). */
Body::~Body() {
    StopEffects();
    if (!field_0x48.expired()) {
        field_0x48.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
}

/* m_diablon must be live, as must the bit flags that fn_802DA7AC returns. */
void Body::Update(float dt) {
    if (m_flags.Test(0)) {
        /* The angle to the target, as a fraction of 60 degrees, limited to 0.05 from the current
         * ratio and to at most 1. fn_802D9570 returns the dot product of the forward vector and
         * the unit vector to the target (0 when the target is at the boss's horizontal position,
         * where that vector is zero), which std::acos expects in [-1, 1] (unchecked). */
        float angle = std::acos(fn_802D9570(m_diablon.get()));
        float ratio = angle / DegreesToRadians(60.0f);
        m_blendRatio = Clamp(ratio, m_blendRatio - 0.05f, m_blendRatio + 0.05f);
        m_blendRatio = Min(m_blendRatio, 1.0f);
        fn_802DA80C(m_blendRatio);
    }

    ModelBase::Update(dt);
    if (fn_802DA7AC()->Test(3)) {
        m_diablon->field_0x88.Set(4);
    } else {
        m_diablon->field_0x88.Clear(4);
    }
    UpdateColliders();
    HandleMotionEvents();

    UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
    Line segment;
    segment.start = Fn8040Vector3(m_diablon->m_position.x, 10.0f, m_diablon->m_position.z);
    segment.end = Fn8040Vector3(m_diablon->m_position.x, -10.0f, m_diablon->m_position.z);
    CollisionResult *hit = fn_80021E24(probeWorld, &segment, 1, 0xC, 0, 0);
    if (hit != 0) {
        Fn8040Vector3 position(m_diablon->m_position.x, 0.2f, m_diablon->m_position.z);
        Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
        fn_80356400(position, up, 10.0f);
        delete hit;
    }
}

/* Plays the motion of most action kinds; kind 12 requests effect 0x228 and sound 0x7E42 instead.
 * The casts trust m_type: kind 1 must be an ActionMove and kind 11 an ActionDamage (unchecked).
 * m_diablon, its m_params and m_controller must be live, and kinds 11 and 12 read the second float
 * behind the diablon's field_0x60, which must point at live storage. */
void Body::OnAction(const Action &action) {
    /* 0 while bit 0 of the diablon's field_0x88 is set and 1 while it is clear: selects one motion
     * of each pair below. */
    int variant = m_diablon->field_0x88.Test(0) ? 0 : 1;
    m_flags.Reset(0);

    switch (action.m_type) {
    case 0:
        fn_802DA880(variant, 20.0f);
        break;
    case 1:
        switch (static_cast<const ActionMove &>(action).m_direction) {
        case 0:
            fn_802DA880(2, 30.0f);
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E3A,
                        &m_diablon->m_position, 0, 1);
            break;
        case 1:
            fn_802DA880(3, 30.0f);
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E3B,
                        &m_diablon->m_position, 0, 1);
            break;
        case 2:
            fn_802DA838(variant, variant + 4, 10.0f);
            m_flags.Set(0);
            m_blendRatio = 0.0f;
            break;
        default:
            fn_802DA838(variant, variant + 6, 10.0f);
            m_flags.Set(0);
            m_blendRatio = 0.0f;
            break;
        }
        break;
    case 2:
        fn_802DA880(8, 10.0f);
        break;
    case 3:
        fn_802DA880(9, 0.0f);
        break;
    case 4:
        fn_802DA880(10, 0.0f);
        break;
    case 5:
        fn_802DA880(variant + 11, 10.0f);
        fn_8031C5C4(this, m_diablon, fn_802DA7B8(5));
        break;
    case 6:
        fn_802DA880(variant + 13, 0.0f);
        break;
    case 7:
        fn_802DA880(variant, 32.0f);
        break;
    case 8:
        fn_802DA880(variant + 15, 10.0f);
        fn_8031DB34(this, m_diablon, fn_802DA7B8(8));
        break;
    case 9:
        fn_802DA880(variant + 17, 0.0f);
        break;
    case 10:
        fn_802DA880(variant, 32.0f);
        break;
    case 11:
        fn_802DA85C(22, 4030);
        fn_802D96B0(m_diablon.get(), -static_cast<const ActionDamage &>(action).m_damage);
        if (!m_diablon->field_0x88.Test(6)) {
            m_diablon->field_0x88.Set(6);
            UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
            fn_801FAF00(manager, m_diablon->m_params->field_0x94, 0, 1, 0);
            fn_801FAF00(manager, m_diablon->m_params->field_0x98, 0, 0, 0);
        }
        fn_80336888(m_diablon->m_controller, &m_diablon->field_0x98, 1.0f, 0.0f, 0.0f, 1.0f);
        break;
    case 12:
        field_0x48 = fn_801D2C28(0, fn_802DA7B8(8), 0x228, m_diablon->GetField0x60() + 1);
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E42, &m_diablon->m_position,
                    0, 1);
        break;
    case 15:
        fn_802DA880(19, 0.0f);
        break;
    case 16:
        fn_802DA880(20, 0.0f);
        ReplaceColliders();
        break;
    case 17:
        fn_802DA880(21, 0.0f);
        break;
    }
}

/* Handles the events of the model's motion: event 0xD000 selects the attack group (the int its
 * payload points to; -1 when no such event arrives this update), and event 0x5003 requests the
 * sounds and effects of the step that its payload selects. The payload of those two events must
 * point at a readable int (unchecked), and fn_802DA7F4 must return a live play work. */
void Body::HandleMotionEvents() {
    _stMtnPlayWork *control = fn_802DA7F4();
    int group = -1;
    unsigned short eventId;
    void *payload;
    while (fn_80415854(control, 0, &eventId, &payload, 0)) {
        /* A null control continues with the same player's next event. */
        control = 0;
        switch (eventId) {
        case 0xD000:
            group = *static_cast<const int *>(payload);
            break;
        case 0x5003:
            switch (*static_cast<const int *>(payload)) {
            case 0x1D:
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E41,
                            &m_diablon->m_position, 0, 1);
                fn_8034DF48(12, -2);
                break;
            case 0x1F:
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E36,
                            &m_diablon->m_position, 0, 1);
                fn_8034DE08(8, &m_diablon->m_position, -2);
                break;
            case 0x20:
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E37,
                            &m_diablon->m_position, 0, 1);
                break;
            case 0x21:
                fn_8034DF48(12, -2);
                break;
            }
            break;
        }
    }
    SetAttackGroup(group);
}

/* m_diablon and its m_effect must be live. */
void Body::StartEffects() {
    for (int i = 0; i < 4; i++) {
        Fn8040Matrix34 *matrix = fn_802DA7B8(i + 9);
        m_effects[i] = m_diablon->m_effect->fn_802DC998(matrix, 0x10);
    }
    m_sound = fn_801D3DC8(0x7E38, &m_diablon->m_position, this);
}

/* As in the destructor, a locked effect that has not expired is trusted to be non-null. */
void Body::StopEffects() {
    for (int i = 0; i < 4; i++) {
        if (!m_effects[i].expired()) {
            m_effects[i].lock()->RequestStop();
            m_effects[i].reset();
        }
    }
    m_sound.fn_801D455C();
}

/* Moves each existing collider to the matrix of its node. */
void Body::UpdateColliders() {
    /* The original fetches the world here without using it. */
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    for (int i = 0; i < 8; i++) {
        if (m_colliders[i].get() != 0) {
            Fn8040Matrix34 *matrix = fn_802DA7B8(i + 13);
            Fn8040Vector3 position = fn_8040FB08(matrix);
            m_colliders[i]->SetPosition(position);
        }
    }
}

/* m_diablon must be live: it becomes each collider's owner. */
void Body::CreateColliders() {
    /* The original fetches the resource manager here without using it. */
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    for (int i = 0; i < 8; i++) {
        m_colliders[i] = fn_800C7EA8(world, lbl_805E07A0, s_colliders[i].radius, 0x202, 4, 0,
                                     boost::weak_ptr<CharInfo>(m_diablon), lbl_805E07A0);
        if (m_colliders[i].get() != 0) {
            m_colliders[i]->SetField0x2C(1);
            m_attacks[i] = CreateAttack(m_colliders[i], s_colliders[i]);
        }
    }
}

/* Replaces the sphere collider of each entry whose field_0x4 is set with the probe that
 * fn_800C799C creates (rotated a quarter turn about x, offset by 80 along z, with 80 and the
 * entry's radius as its dimensions), and its attack object. */
void Body::ReplaceColliders() {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    for (int i = 0; i < 8; i++) {
        if (s_colliders[i].field_0x4) {
            m_colliders[i] = fn_800C799C(
                world, lbl_805E07A0,
                UnkRotation3(DegreesToRadians(90.0f), DegreesToRadians(0.0f),
                             DegreesToRadians(0.0f)),
                0, 0x202, 4, 0, boost::weak_ptr<CharInfo>(m_diablon),
                Fn8040Vector3(0.0f, 0.0f, 80.0f), &lbl_805E07B8, 0, 80.0f, s_colliders[i].radius);
            if (m_colliders[i].get() != 0) {
                m_colliders[i]->SetField0x2C(1);
                m_attacks[i] = CreateAttack(m_colliders[i], s_colliders[i]);
            }
        }
    }
}

/* Creates the attack object of collider and returns it. When the attack exists, an entry whose
 * receivesDamage is set reports hits to OnDamage, and both entries get the two empty callbacks
 * and m_diablon as the attack's owner. The callbacks hold the raw this pointer: the attack must
 * not invoke them after the Body is destroyed. */
boost::weak_ptr<CharaColliAttack>
Body::CreateAttack(const boost::shared_ptr<CharaColliBase> &collider, const ColliderDesc &desc) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    boost::weak_ptr<CharaColliAttack> attack = fn_800C4374(world, collider);
    boost::shared_ptr<CharaColliAttack> locked = attack.lock();
    if (locked.get() != 0) {
        if (desc.receivesDamage) {
            locked->fn_80096B64(1, AttackCallback(boost::bind(&Body::OnDamage, this, _1)));
        }
        locked->fn_80054DD0(1, 1.0f, 1, AttackCallback(boost::bind(&Body::fn_802D6440, this, _1)),
                            AttackCallback(boost::bind(&Body::fn_802D643C, this, _1)));
        locked->m_owner = m_diablon;
    }
    return attack;
}

/* Gives the attack of each collider whose entry's attackGroup is group the value 4 in its
 * field_0x38, and the others 1. A locked attack that has not expired is trusted to be non-null
 * (unchecked). */
void Body::SetAttackGroup(int group) {
    for (int i = 0; i < 8; i++) {
        if (!m_attacks[i].expired()) {
            boost::shared_ptr<CharaColliAttack> attack = m_attacks[i].lock();
            if (s_colliders[i].attackGroup == group) {
                attack->field_0x38 = 4;
            } else {
                attack->field_0x38 = 1;
            }
        }
    }
}

void Body::fn_802D6440(AttackCallbackParam &param) {}

void Body::fn_802D643C(AttackCallbackParam &param) {}

/* Broadcasts the hit's damage (field_0x50) to the parts as an ActionDamage through fn_802D9E4C
 * when the diablon's field_0x68 is set, marks the hit (field_0x54 = 1), starts the hit effect at
 * the hit's position, calls fn_8020642C with 0x70 for the owner of the attacking object when both
 * still exist, and plays the hit sound. The damage is converted to s32, so it must be in s32's
 * range; m_diablon must be live, with field_0x60 pointing at at least two live floats (the second
 * goes to the hit effect), and a locked attack that has not expired is trusted to be non-null
 * (unchecked). */
void Body::OnDamage(AttackCallbackParam &param) {
    if (m_diablon->field_0x68 != 0) {
        fn_802D9E4C(m_diablon->field_0x68, ActionDamage(static_cast<s32>(param.field_0x50)));
    }
    param.field_0x54 = 1;
    fn_801D2AFC(0, param.field_0x18, &param.field_0x24, 0x225, m_diablon->GetField0x60() + 1);
    if (!param.field_0x0.expired()) {
        boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();
        boost::shared_ptr<CharInfo> owner = attack->m_owner.lock();
        if (owner.get() != 0) {
            fn_8020642C(owner, 0x70);
        }
    }
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E3C, &m_diablon->m_position, 0,
                1);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802D6214(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *rootMatrix) {
    return new Boss::Diablon::Parts::Body(parent, diablon, rootMatrix);
}
