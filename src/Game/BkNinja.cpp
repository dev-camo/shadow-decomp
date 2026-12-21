/* BkNinja, the BK_NINJA enemy (class names from RTTI); original filename unknown. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BkNinja.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/TVehicleBase.h"
#include "Game/EnemyRender.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/VehicleTask.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_random.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace BkNinja {

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F87B8[1] = {
    {1, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F87C0[1] = {
    {1, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F87C8[1] = {
    {2, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F87D0[1] = {
    {3, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F87D8[1] = {
    {4, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F87E0[1] = {
    {12, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804FCE58[2] = {
    {8, -1, -1, 30, 2},
    {9, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FCE68[3] = {
    {14, 10, -1, 20, 0},
    {14, 10, -1, 30, 0},
    {13, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FCE80[4] = {
    {6, -1, 14, 0, 0},
    {6, 14, 15, 0, 2},
    {6, 15, -1, 0, 0},
    {10, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FCEA0[4] = {
    {7, -1, 14, 0, 0},
    {7, 14, 15, 0, 2},
    {7, 15, -1, 0, 0},
    {11, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FCEC0[3] = {
    {6, -1, 14, 0, 0},
    {6, 14, 15, 0, 2},
    {6, 15, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804FCED8[3] = {
    {7, -1, 14, 0, 0},
    {7, 14, 15, 0, 2},
    {7, 15, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804FCEF0[12] = {
    {lbl_805F87B8, 1, -3}, {lbl_805F87C0, 1, -3}, {lbl_805F87C8, 1, -3}, {lbl_805F87D0, 1, -3},
    {lbl_805F87D8, 1, -3}, {lbl_805F87E0, 1, -3}, {lbl_804FCE58, 2, -3}, {lbl_804FCE68, 3, -3},
    {lbl_804FCE80, 4, -3}, {lbl_804FCEA0, 4, -3}, {lbl_804FCEC0, 3, -3}, {lbl_804FCED8, 3, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F87E8 = {lbl_804FCEF0, 12};

/* The model part and the model resource index. */
const Unk801A35ACEntry lbl_805F87F0[1] = {
    {3, -1},
};

/* The values fn_802AC9A4 returns for wait types 0 to 3. */
const int lbl_804FCF50[4] = {1, 2, 3, 4};

/* Motion node callback for node 21 (the head, name inferred): while fn_802AC26C holds, turns the
 * node towards the position that the AI's fn_80196628(-1.0f) (slot 0x1C) returns, by at most 30
 * degrees about y and 10 degrees about x, easing the stored angles with 0.2 of the frame time.
 * That position is the targeted player's, moved 30 or 50 units sideways when the enemy is off
 * screen in the player's view, or the enemy's own position when there is no player or view
 * (a negative radius adds no random offset). */
/* Not matching (registers): yaw and pitch take f30 and f31 the other way round, and ours loads the
 * two angles from fn_8040F760's result into scratch registers and copies them, where the original
 * loads them straight into f30 and f31. */
static void fn_802ADAF0(_stMtnCallbackParam *data) {
    /* fn_801919C0 registers this callback with the ninja as its argument. */
    BkNinja *ninja = static_cast<BkNinja *>(data->argument);
    Fn8040Matrix34 node;
    fn_80016370(&node, data->matrix);
    Fn8040Vector3 position(fn_8040FB08(&node));
    float yaw = 0.0f;
    float pitch = 0.0f;
    Fn8040Matrix34 body;
    body = fn_8018F870(fn_8017C684(ninja), 0);
    if (ninja->fn_802AC26C()) {
        Fn8040Vector3 target(ninja->m_control->fn_80196628(-1.0f));
        fn_8040FA20(&body, position);
        Fn8040Vector3 local(fn_8040B67C(fn_8040BEF8(&body), target));
        Fn8040Vector3 direction(fn_8040CEE8(local));
        Fn8040Vector2 angles = fn_8040F760(direction);
        yaw = angles.x;
        pitch = angles.y;
        float limit = 30.0f * (lbl_805FAD38 / 180.0f);
        if (yaw > limit) {
            yaw = limit;
        } else if (yaw < -limit) {
            yaw = -limit;
        }
        limit = 10.0f * (lbl_805FAD38 / 180.0f);
        if (pitch > limit) {
            pitch = limit;
        } else if (pitch < -limit) {
            pitch = -limit;
        }
    }
    ninja->field_0x31C.x = fn_8040F314(ninja->field_0x31C.x, yaw, 0.2f * fn_8018F860(ninja));
    ninja->field_0x31C.y = fn_8040F314(ninja->field_0x31C.y, pitch, 0.2f * fn_8018F860(ninja));
    Fn8040Matrix34 turn;
    fn_8040B6F8(&turn);
    fn_8040B848(&turn, ninja->field_0x31C.y + fn_8017C684(ninja)->y);
    fn_8040B884(&turn, ninja->field_0x31C.x);
    fn_8040BAC4(&turn, fn_8040BEF8(&body));
    node = fn_8001E044(turn, node);
    fn_8040FA20(&node, position);
    fn_800163F4(data->matrix, &node);
}

BkNinja::BkNinja() : EnemyWalkerCommon(11), field_0x2CC(0), field_0x31C(0.0f, 0.0f) {
    field_0x2D0 = 0;
    field_0x2D4 = false;
    m_enemy = this;
    fn_8019B4BC(&lbl_805F87E8);
    field_0x2E0 = false;
    fn_8040B6F8(&field_0x2E4);
    field_0x314 = 0.0f;
    field_0x318 = fn_8040EC80(8.0f, 12.0f);
    fn_8040E988(&field_0x31C);
}

BkNinja::~BkNinja() {
    if (!m_enemy->m_set->fn_8018EBA0()) {
        fn_802AC828();
    }
    if (field_0x2CC != 0) {
        delete field_0x2CC;
        field_0x2CC = 0;
    }
}

/* Not matching: the original copies the three floats as load x, load y, store x, load z; ours loads
 * all three first. The same return form gives the original's order in other units. */
Fn8040Vector3 BkNinja::fn_802AD840(int index) {
    if (index == 0) {
        return Fn8040Vector3(m_setData.pos0X, m_setData.pos0Y, m_setData.pos0Z);
    }
    return Fn8040Vector3(m_setData.pos1X, m_setData.pos1Y, m_setData.pos1Z);
}

/* Not matching: the original schedules the field_0x2D0 load before the link register store. */
Fn8040Vector3 BkNinja::fn_802AD810() {
    return fn_802AD840(field_0x2D0);
}

float BkNinja::fn_802AD7D8(int index) {
    if (index == 0) {
        return DegreesToRadians(m_setData.pos0AngY);
    }
    return DegreesToRadians(m_setData.pos1AngY);
}

/* Not matching: the original schedules the field_0x2D0 load before the link register store. */
float BkNinja::fn_802AD7B4() {
    return fn_802AD7D8(field_0x2D0);
}

float BkNinja::fn_802AD798() {
    if (field_0x2D0 == 0) {
        return m_setData.pos0DisappearTime;
    }
    return m_setData.pos1DisappearTime;
}

/* Not matching (registers only): the original keeps the value in r5 throughout. */
void BkNinja::fn_802AD778() {
    field_0x2D0 = (field_0x2D0 + 1) % 2;
}

/* Not matching: the original calls the EnemyStatusCommon function out of line; ours inlines it.
 * fn_8017B770 below has the same difference. */
unsigned char BkNinja::fn_8017B748() {
    return field_0x2D4 ? 0 : EnemyStatusCommon::fn_8017B748();
}

float BkNinja::fn_8019B4E0() const {
    if (field_0x2D4) {
        return 0.0f;
    }
    return EnemyParamCommon::fn_8019B4E0();
}

unsigned char BkNinja::fn_8017B770() {
    return field_0x2D4 ? 0 : EnemyStatusCommon::fn_8017B770();
}

void BkNinja::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

/* The ground probe's predicate: accepts the records with flag bit 0 or bit 6 set (behaviour from
 * its body). */
static bool fn_802AD62C(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x41) != 0;
}

/* Not matching: ours keeps -radius in a sixth saved float register across the loop, so its frame is
 * 0x10 bytes larger and the float registers are numbered differently. */
Fn8040Vector3 BkNinja::fn_802AD404(const Fn8040Vector3 &center, float radius) {
    for (int i = 0; i < 10; i++) {
        Fn8040Vector3 point(0.0f, 0.0f, -radius);
        point = fn_8040D0AC(point, fn_8040EC80(0.0f, 2.0f * lbl_805FAD38));
        fn_8040CFF8(&point, &center);
        if (!m_boundary.fn_801A6944(point)) {
            fn_8040CE04(&point, fn_80198BD8(this));
            point.y = 0.0f;
            fn_8040CE74(&point);
            fn_8040CE38(&point, 0.95f * fn_8018346C(this));
            point.x += field_0x48.x;
            point.y = center.y;
            point.z += field_0x48.z;
        }
        UnkSegment_80020A20 segment(point + Fn8040Vector3(0.0f, 100.0f, 0.0f),
                                    point + Fn8040Vector3(0.0f, -1000.0f, 0.0f));
        CollisionResultList *hits =
            fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 4, fn_802AD62C, 0);
        if (hits != 0) {
            if (hits->Size() != 0) {
                /* The list is not empty, so its first result exists. */
                point.y = fn_8001E9BC(hits->fn_8002735C()->GetHit())->y;
                delete hits;
                return point;
            }
            delete hits;
        }
    }
    return field_0x48;
}

void BkNinja::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_setData, sizeof(m_setData));
    if (m_setData.appearType != 0) {
        fn_8017C690(this)->x += m_setData.pos0X;
        fn_8017C690(this)->y += m_setData.pos0Y;
        fn_8017C690(this)->z += m_setData.pos0Z;
        m_setData.pos0X += field_0x48.x;
        m_setData.pos0Y += field_0x48.y;
        m_setData.pos0Z += field_0x48.z;
        m_setData.pos1X += field_0x48.x;
        m_setData.pos1Y += field_0x48.y;
        m_setData.pos1Z += field_0x48.z;
    }
}

void BkNinja::fn_801A7FA0() {
    if (m_setData.appearType == 1 && !m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        fn_8017B718(1);
        fn_8017B710(0);
        if (field_0x2CC != 0) {
            field_0x2CC->fn_801AA830();
        }
    } else {
        fn_8017B718(0);
        fn_8017B710(1);
        if (field_0x2CC != 0) {
            field_0x2CC->fn_801AA868();
        }
    }
}

void BkNinja::fn_801919C0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = Enemy::field_0x24;
    unsigned int resourceId = resources->GetPackId(key, 4);
    u32 resourceValue = resources->GetMotionId(key, 6);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(lbl_805F87F0, 1), resourceId, resourceValue);
    _stMtnPlayWork *motion = EnemyDispCommon::field_0x14->fn_802CD420();
    if (motion != 0) {
        fn_80415808(motion, 21, fn_802ADAF0, this);
    }
}

void BkNinja::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (field_0x2CC != 0) {
        delete field_0x2CC;
        field_0x2CC = 0;
    }
    field_0x2CC = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)), 27);
    if (field_0x2D8.expired() && m_setData.appearType == 3 && fn_801B4B5C(7)) {
        Vehicle::VehicleTask *task = fn_801B48D4(7);
        if (task != 0) {
            task->fn_801B5D1C(fn_800C9938(m_set->fn_8017D788()));
            task->fn_801B5D24(fn_8017C690(this), fn_8017C684(this));
            field_0x2D8 = task->fn_8018DF2C();
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x2D8.lock();
            if (vehicle) {
                vehicle->fn_801B67CC(boost::weak_ptr<CharInfo>(fn_8017D014(this)));
            }
        }
    }
}

/* Matching workaround: inferred inline helper (name inferred). Moves current towards target by step
 * without passing it. fn_8019B3A8 expands it twice, dividing dt in each branch; open-coding that
 * changes the registers and the step computation. fn_802B0DC8 and fn_8028B0C8 (USA (GUPE8P)) expand
 * the same three-way clamp with a precomputed step. Neither is decompiled yet, so the helper stays in
 * this file; revisit when they are, or when the original helper is identified. */
static inline float Approach(float current, float target, float step) {
    float next;
    if (target > current) {
        next = current + step;
        if (next > target) {
            next = target;
        }
    } else if (target < current) {
        next = current - step;
        if (next < target) {
            next = target;
        }
    } else {
        next = target;
    }
    return next;
}

const Fn8040Matrix34 *BkNinja::fn_8019B3AC() {
    if (field_0x314 <= 0.0f) {
        return 0;
    }
    return &field_0x2E4;
}

/* Not matching (registers): this and the vehicle test's result swap r30 and r31, two float
 * constants load into each other's registers, and the original copies one call result through r0
 * before passing it on. */
void BkNinja::fn_8019B3A8(float dt) {
    if (field_0x2E0) {
        field_0x314 = Approach(field_0x314, 1.0f, dt / 0.1f);
        if (field_0x314 >= 1.0f && !fn_8017B728()) {
            fn_8017B718(1);
            if (field_0x2CC != 0) {
                field_0x2CC->fn_801AA830();
            }
            if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x2D8.lock()) {
                vehicle->fn_801B6210();
            }
        }
    } else {
        field_0x314 = Approach(field_0x314, 0.0f, dt / 0.1f);
    }
    if (field_0x314 < 1.0f) {
        Fn8040Matrix34 *frame = fn_8019448C(fn_80192B58());
        Fn8040Vector3 position(fn_8040FB08(frame));
        field_0x2E4 = fn_8040B034(position);
        float height = 1.0f - (float)pow(field_0x314, 0.4f);
        fn_8040B720(&field_0x2E4, 1.5f * field_0x314 + 1.0f, height, 1.5f * field_0x314 + 1.0f);
        fn_8040B59C(&field_0x2E4, fn_80016284(position));
    }
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (fn_8017B738() && !fn_8017B760()) {
        fn_8019A954(this, 0x606B, true);
    }
    if (m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        float timer = field_0x318 - dt;
        field_0x318 = timer;
        if (timer < 0.0f) {
            field_0x318 = fn_8040EC80(8.0f, 12.0f);
            fn_8019A954(this, 0x6069, true);
        }
    }
    if (field_0x2CC != 0) {
        field_0x2CC->fn_801AB650(fn_8017CC74()->fn_801A46E4(0x18));
        field_0x2CC->fn_801AA8E4((1.0f - field_0x314) * field_0xEC);
        field_0x2CC->fn_801AB4F4(dt);
    }
}

float BkNinja::fn_8017B8D4() {
    if (m_setData.appearType == 3) {
        return -1.0f;
    }
    return EnemyStatusCommon::fn_8017B8D4();
}

void BkNinja::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = field_0x2CC;
    if (weapon != 0 && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = 0;
        weapon->fn_801AB3F0();
    }
}

bool BkNinja::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 3:
        fn_8019AA40(this, 0x6011, true);
        fn_8017CA2C();
        break;
    case 27:
        fn_8019AA40(this, 0x6065, true);
        break;
    }
    return true;
}

float BkNinja::fn_8019B4E8() const {
    return 16.0f;
}

int BkNinja::fn_8017E14C() const {
    return 0;
}

int BkNinja::fn_8017EE98() {
    return field_0x2D8.expired() ? 5 : 0;
}

int BkNinja::fn_8019B4C8() {
    return 6;
}

int BkNinja::fn_8018019C() const {
    return fn_8017E14C();
}

int BkNinja::fn_8017FA78() {
    return 7;
}

int BkNinja::fn_8019B4D0() {
    return fn_8017B780() == 0 ? 8 : 9;
}

int BkNinja::fn_80180C58() {
    return fn_8017B780() == 0 ? 10 : 11;
}

int BkNinja::fn_802AC9A4() {
    int waitType;
    if (field_0x2D0 == 0) {
        waitType = m_setData.pos0WaitType;
    } else {
        waitType = m_setData.pos1WaitType;
    }
    return lbl_804FCF50[waitType];
}

void BkNinja::fn_801A8020(AttackCallbackParam *param) {
    EnemyStatusCommon::fn_801A8020(param);
}

void BkNinja::fn_801812C8() {
    const Fn8040Matrix34 *matrix = fn_8019448C(fn_80192B58());
    if (matrix != 0) {
        Fn8040Matrix34 raised;
        if (!field_0x2D8.expired()) {
            raised = fn_8040B034(Fn8040Vector3(0.0f, 7.02f, 0.0f));
            fn_8040BAC4(&raised, *matrix);
            matrix = &raised;
        }
        fn_801A1ED8(matrix, 0x1DA);
    }
    fn_8019AA40(this, 0x6067, true);
}

int BkNinja::fn_80191A58() {
    return 0x60;
}

void BkNinja::fn_802AC828() {
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x2D8.lock()) {
        vehicle->fn_801B6944();
        field_0x2D8.reset();
    }
}

void BkNinja::fn_802AC6D8() {
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x2D8.lock()) {
        vehicle->fn_801B6254();
        vehicle->fn_801B6718(boost::weak_ptr<CharInfo>(fn_8017D014(this)));
        field_0x2D8.reset();
        fn_8017C684(this)->x = 0.0f;
        fn_8017C684(this)->z = 0.0f;
    }
}

void BkNinja::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    fn_8019A954(this, 0x606C, true);
    if (field_0x2CC != 0) {
        float yaw = fn_8017C684(this)->y;
        if (fn_8017B780() == 1) {
            yaw = -yaw;
        }
        Fn8040Vector3 offset = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), yaw);
        field_0x2CC->fn_801AA8A0(offset);
        delete field_0x2CC;
        field_0x2CC = 0;
    }
}

void BkNinja::fn_801A84D4() {
    if (!field_0x2D8.expired()) {
        fn_802AC6D8();
    }
}

void BkNinja::fn_8019B43C(float deltaTime) {
    if (!field_0x2D8.expired()) {
        if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x2D8.lock()) {
            Fn8040Vector3 position;
            UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
            vehicle->fn_801B65DC(&position, &rotation);
            fn_8017C690(this)->y = position.y;
            vehicle->SetPosition(fn_8017C690(this), fn_8017C684(this));
            vehicle->GetPosition(fn_8017C690(this), fn_8017C684(this));
            return;
        }
    }
    EnemyMoveCommon::fn_8019B43C(deltaTime);
}

void BkNinja::fn_802AC368() {
    field_0x2E0 = false;
    fn_8017B718(0);
    fn_8019AAD4(this, 1.0f);
    fn_8017B7FC(true);
    fn_801A7F64(true);
    if (field_0x2CC != 0) {
        field_0x2CC->fn_801AA868();
    }
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = field_0x2D8.lock()) {
        vehicle->fn_801B620C();
    }
    fn_8019AA40(this, 0x6063, true);
}

void BkNinja::fn_802AC2F8() {
    field_0x2E0 = true;
    fn_8017B7FC(false);
    fn_801A7F64(false);
    fn_8019AA40(this, 0x6068, true);
}

bool BkNinja::fn_802AC26C() {
    if (fn_8017B6F8() == fn_8017FA78() && m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        return true;
    }
    return false;
}

BkNinjaTask::BkNinjaTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<BkNinja, BkNinjaAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
}

/* Not matching: the original calls the EnemyTemplate destructor; ours inlines it. Defining that
 * destructor outside the class template fixes this one but changes the order of BkWingSmall's
 * already-matching object, so the class template is left as it is (EggPawn's destructor has the same
 * difference). */
BkNinjaTask::~BkNinjaTask() {}

/* Label callback of the AppearType and later entries: always an empty string. */
extern "C" const char *fn_802ABF6C(UnkParamCursor_800CBC20 *cursor) {
    return "";
}

extern "C" void fn_802ABF0C() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(18, new ResourceOneFile("enemy/BkNinjaData.one", false));
}

extern "C" void fn_802ABEE4() {
    UnkResourceManager_800122D4::Instance()->Remove(18);
}

void BkNinjaTask::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BkNinjaTask(fn_801EB304(fn_8001C4F8(), 14), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_802ABF6C, 0},
    {1, "ShootCount", 1, 1, 65536, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "AttackInterval", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "WaitInterval", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos0_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos0_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos0_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos0_AngY", 0, 0, 0, 0.0f, -180.0f, 180.0f, fn_802ABF6C, 0},
    {1, "Pos0_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_802ABF6C, 0},
    {4, "Pos0_DisappearTime", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos1_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802ABF6C, 0},
    {4, "Pos1_AngY", 0, 0, 0, 0.0f, -180.0f, 180.0f, fn_802ABF6C, 0},
    {1, "Pos1_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_802ABF6C, 0},
    {4, "Pos1_DisappearTime", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_802ABF6C, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80554B40 = {
    "BK_NINJA", fn_802ABF0C, fn_802ABEE4, BkNinjaTask::Create, 0, 0, 0x93, 2, 0, 5, s_paramInfo,
};

const char *BkNinjaTask::s_name = "BkNinja";

} // namespace BkNinja
