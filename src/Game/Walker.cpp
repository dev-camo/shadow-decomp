/* The Walker vehicle (class described in Game/Walker.h), which also serves the WalkerCannon
 * type. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The callbacks it hands to its attack part and to the CharaColliMove task are boost::function
 * objects built with boost::bind(&Walker::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them. TNumEdit.h comes first, in the order their names appear in the unit's .rodata
 * and .sdata (USA (GUPE8P) 0x804CCE48 and 0x804CCE54). Revisit when the original inline functions
 * or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include <cmath>
#include <cstdio>
#include "Game/Walker.h"
#include "Game/AngleConversion.h"
#include "Game/BirdBase.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/VehicleEffect.h"
#include "Game/VehicleResource.h"
#include "Game/VehicleTask.h"
#include "Game/fn_80221BA8.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8006_resource_list.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Player::SetLookAtPositionCommand;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* Two lengths stored at startup (placeholder names; meanings inferred from their uses):
 * lbl_805EF77C is the height of m_position above the model (fn_801ACAB0) and part of the radius
 * of the probe sphere (fn_801ADB50), lbl_805EF780 the radius of the attack probe
 * (fn_801B62C4).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats. The original's static initialiser (__sinit_Walker_cpp) stores both
 * to .sbss; a constant initialiser would give initialised data and no stores. Revisit when the
 * original initialiser expression is found. */
static UnkStartupFloat_800E2570 lbl_805EF77C(7.0f);
static UnkStartupFloat_800E2570 lbl_805EF780(10.0f);

namespace Vehicle {

Walker::Walker(int type) : TVehicleBase(type), m_cannon(0), m_model(0) {
    field_0xA4.fn_801B4DD0(this);
    fn_8040CE60(&field_0xF8);
    field_0xEC = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    field_0x108 = 0.0f;
    field_0xA8 = new UnkObject_8033377C(this);
}

Walker::~Walker() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
    if (m_cannon != 0) {
        delete m_cannon;
        m_cannon = 0;
    }
    if (field_0xA8 != 0) {
        delete field_0xA8;
    }
}

void Walker::GetPosition(Fn8040Vector3 *position, UnkRotation3 *rotation) {
    if (m_model != 0) {
        Fn8040Matrix34 *frame = m_model->fn_8020E1F4(1);

        if (position != 0) {
            *position = fn_8040FB08(frame);
        }
        if (rotation != 0) {
            Fn8040Vector3 up = fn_8040B618(*frame, Fn8040Vector3(0.0f, 1.0f, 0.0f));
            Fn8040Vector3 forward = fn_8040B618(*frame, Fn8040Vector3(0.0f, 0.0f, 1.0f));

            *rotation = fn_8040F5F4(&forward, &up, 2);
        }
    }
}

void Walker::fn_801B634C() {
    if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
        fn_801B6570(40.0f);
        fn_801B6504(40.0f);
    } else {
        fn_801B6570(8.0f);
        fn_801B6504(8.0f);
    }
    fn_801ACB94();
    field_0x104.Set(0);
    field_0x104.Set(1);
    fn_801ADCA8();
    fn_801B61DC(boost::bind(&Walker::fn_801AD8F4, this, _1));
    ChangeState(0);
}

void Walker::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 1: /* AccelerateInputCommand */
        AddVector(&field_0xF8, static_cast<AccelerateInputCommand *>(command)->m_vector);
        command->m_flags |= 2;
        break;
    case 2: /* SetPositionCommand */ {
        SetPositionCommand *setPosition = static_cast<SetPositionCommand *>(command);

        field_0x64 = setPosition->m_position;
        m_position = setPosition->m_position;
        field_0x104.Set(7);
        command->m_flags |= 2;
        break;
    }
    case 3: /* SetAngleCommand */
        m_rotation.y = static_cast<SetAngleCommand *>(command)->m_angles.y;
        command->m_flags |= 2;
        break;
    case 4:
    case 5:
        command->fn_801D9CFC(GetSelf());
        command->m_flags |= 2;
        break;
    case 7: /* DamageCommand */ {
        DamageCommand *damage = static_cast<DamageCommand *>(command);

        fn_801AD7DC(damage->field_0x14, &m_position, &damage->field_0x18);
        command->m_flags |= 2;
        break;
    }
    case 0x15: /* ControlVehicleCommand */
        switch (static_cast<ControlVehicleCommand *>(command)->m_control) {
        case 1:
            fn_801B6030(0);
            command->m_flags |= 2;
            break;
        case 2:
            if (field_0xA8->fn_80333518()) {
                field_0x104.Set(5);
            } else {
                field_0x104.Set(6);
            }
            break;
        case 3:
            field_0x104.Reset(2);
            field_0x104.Reset(3);
            break;
        case 4:
            field_0x104.Set(4);
            command->m_flags |= 2;
            break;
        case 6:
            if (m_cannon != 0) {
                m_cannon->fn_8034790C();
            }
            break;
        case 7:
            if (m_cannon != 0) {
                m_cannon->fn_803478E0();
            }
            break;
        }
        break;
    }

    if (!(command->m_flags & 2)) {
        fn_801B6860(command);
    }
}

void Walker::fn_801B6348(const UnkProbeIterator_80027374 &hit) {}

void Walker::SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    TVehicleBase::SetPosition(position, rotation);
    fn_801ACAB0(0.0f);
    field_0x64 = m_position;
    field_0x104.Set(7);
}

void Walker::Update(float dt) {
    if (field_0x108 > 0.0f) {
        m_model->fn_8020E190();
        if (m_cannon != 0) {
            m_cannon->fn_8034785C();
        }
        field_0x108 -= dt;
        if (field_0x108 <= 0.0f) {
            field_0x108 = 0.0f;
            m_model->fn_8020E16C();
            if (m_cannon != 0) {
                m_cannon->fn_8034781C();
            }
        }
    }

    if (field_0xA8 != 0) {
        field_0xA8->fn_80333708(dt);
    }

    if (field_0xA8->fn_80333518()) {
        if (field_0x104.Test(5)) {
            ChangeState(1);
        }
    } else if (field_0x104.Test(6)) {
        ChangeState(5);
    }

    bool canLeave = false;
    switch (m_state) {
    case 0:
        fn_801AD59C(dt);
        canLeave = true;
        break;
    case 1:
        fn_801AD3BC(dt);
        break;
    case 2:
        fn_801AD338(dt);
        break;
    case 3:
        fn_801AD2AC(dt);
        canLeave = true;
        break;
    case 4:
        fn_801AD228(dt);
        if (field_0xA8->fn_80333518()) {
            canLeave = true;
        }
        break;
    case 5:
        fn_801AD158(dt);
        break;
    }
    if (canLeave && field_0x104.Test(4)) {
        fn_801B6030(0);
    }

    fn_801ACC84(dt);
    fn_801ACE34(dt);
    fn_801ADA88(dt);
    fn_801ACAB0(dt);

    {
        UnkContainer_80097D98 ignored;

        ignored.push_back(fn_801B6380());
        ignored.push_back(fn_801B6350());
        fn_800935B4(&field_0xAC, m_position, Fn8040Vector3(0.0f, -1.0f, 0.0f) * 200.0f, &ignored);
        field_0x104.Reset(7);
    }
    fn_803563D0(&field_0xAC, 8.0f);

    fn_801C067C(this, field_0xA4.fn_801B4D84());
    field_0x10C.fn_80355260(1);
    field_0x10C.fn_8035511C();

    fn_8040CE60(&field_0x24);
    fn_8040CE60(&field_0xF8);
    field_0x64 = m_position;
    field_0x104.Reset(4);
    field_0x104.Reset(5);
    field_0x104.Reset(6);

    if (fn_801B64F8() <= 0.0f) {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x2053, 0, 0);
        if (field_0x74 != 0) {
            /* The vehicle's field_0x74 always holds its Vehicle::Effect task (see
             * TVehicleBase). */
            static_cast<Effect *>(field_0x74)->fn_8034F1D0(m_model->fn_8020E1F4(0));
        }
        if (fn_801B6938() == 6) {
            fn_80221BA8(m_position + Fn8040Vector3(0.0f, 10.0f, 0.0f), m_rotation,
                        Fn8040Vector3(0.0f, 20.0f, 0.0f), 4, -1);
        }
        fn_801B6030(0);
        fn_801B6944();
    }

    if (field_0xA8->fn_803334F0()) {
        fn_801B5FA4();
    }
}

void Walker::fn_801B62C4(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::fn_801B62C4(character);
    ChangeState(0);

    /* The local pointer releases its reference before the sound call, as in the original. The
     * attack part keeps its own copy (fn_801B4DAC), which fn_801B6254 releases (fn_801B4D60). */
    {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        boost::shared_ptr<CharaColliBase> probe;
        probe = fn_800C7DEC(world, boost::weak_ptr<CharInfo>(GetSelf()), lbl_805EF780.value, 0, 2,
                            0, &lbl_805E07A0);
        field_0xA4.fn_801B4DAC(probe);
        field_0xA4.fn_801B4D3C(boost::bind(&Walker::fn_801AD700, this, _1),
                               boost::bind(&Walker::fn_801AD6FC, this, _1));
        field_0xA4.fn_801B4D18(boost::bind(&Walker::fn_801AD61C, this, _1));
    }

    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x204A, 0, 0);
    if (m_cannon != 0) {
        m_cannon->fn_803478B4();
    }
    fn_801ADB50();
}

void Walker::fn_801B6254() {
    TVehicleBase::fn_801B6254();
    field_0x104.Reset(2);
    field_0x104.Reset(3);
    field_0xA4.fn_801B4CF4();
    field_0xA4.fn_801B4D60();
    if (m_cannon != 0) {
        m_cannon->fn_80347888();
        m_cannon->fn_803478E0();
    }
    fn_801ADCA8();
}

bool Walker::fn_801B622C() {
    return true;
}

float Walker::fn_801B6224() {
    return m_model->fn_8020E1BC();
}

void Walker::fn_801B6220() {
    m_model->fn_8020E190();
    if (m_cannon != 0) {
        m_cannon->fn_8034785C();
    }
}

void Walker::fn_801B621C() {
    m_model->fn_8020E16C();
    if (m_cannon != 0) {
        m_cannon->fn_8034781C();
    }
}

bool Walker::fn_801B6214() {
    return m_model->fn_8020E140();
}

void Walker::fn_801B6210() {
    m_model->fn_8020E0EC();
    if (m_cannon != 0) {
        m_cannon->fn_803477F8();
    }
}

void Walker::fn_801B620C() {
    m_model->fn_8020E090();
    if (m_cannon != 0) {
        m_cannon->fn_803477D4();
    }
}

void Walker::fn_801B6208(const Unk801A35ACParameters *parameters) {
    m_model->fn_8020E068(parameters);
    if (m_cannon != 0) {
        m_cannon->fn_80347770(parameters);
    }
}

void Walker::fn_801ADCA8() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();

    void *collision = resources->GetData(RESOURCE_VEHICLE, 0x2E);

    fn_801B641C(collision);
    fn_801B64B8(resources->GetData(RESOURCE_VEHICLE, 0x2F));
}

void Walker::fn_801ADB50() {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    boost::shared_ptr<CharaColliBase> probe =
        fn_800C7DEC(world, boost::weak_ptr<CharInfo>(GetSelf()), 0.51f + lbl_805EF77C.value,
                    0x80302, 2, 0, &lbl_805E07A0);

    fn_801B6470(probe);
    fn_801B63D4(boost::shared_ptr<CharaColliBase>());
}

void Walker::fn_801ADA88(float dt) {
    Fn8040Vector3 movement = m_position - field_0x64;
    Fn8040Vector3 position = field_0x64;

    field_0xA8->fn_80333590(&position, &movement, 1, 0);
    if (field_0xA8->fn_80333518() && !fn_8000A950(dt)) {
        field_0x18 = movement * (1.0f / dt);
    }
    m_position = position;
}

void Walker::fn_801AD8F4(CharaColliMoveArgs &args) {
    /* The transform from the old pose (field_0x28: position field_0x0, rotation field_0xC) to the
     * new pose (field_0xC): the rider moves and turns with the walker. */
    Fn8040Matrix34 matrix;
    matrix = fn_8040B034(args.field_0xC.field_0x0);
    matrix = fn_8040FFBC(matrix, &args.field_0xC.field_0xC, args.field_0xC.field_0x18);
    matrix = fn_8040FEBC(&matrix, &args.field_0x28.field_0xC, args.field_0x28.field_0x18);
    fn_8040B59C(&matrix, fn_80016284(args.field_0x28.field_0x0));

    args.field_0x4->m_position = matrix * args.field_0x4->m_position;
    args.field_0x4->m_rotation.y += args.field_0xC.field_0xC.y - args.field_0x28.field_0xC.y;

    Fn8040Vector3 movement = m_position - field_0x64;
    Fn8040Vector3 position = field_0x64;
    UnkContainer_80097D98 ignored;

    if (args.field_0x0 != 0 && args.field_0x0->fn_803333E8() &&
        !args.field_0x0->field_0xC.expired()) {
        ignored.push_back(args.field_0x0->field_0xC.lock());
    }
    field_0xA8->fn_80333590(&position, &movement, 0, &ignored);
    m_position = position;
    field_0x64 = position;
}

void Walker::fn_801AD7DC(float damage, const Fn8040Vector3 *position,
                         const Fn8040Vector3 *direction) {
    if (damage >= 1.0f) {
        /* position must be non-null (unchecked, inferred precondition): fn_801D2AFC takes it by
         * reference. */
        fn_801D2AFC(0, *position, direction, 0x17, 0);
        if (field_0x108 <= 0.0f) {
            ChangeState(4);
            fn_801B6510(-damage);
            field_0x108 = 2.0f;
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x2052, 0, 0);
            if (!fn_801B67C4().expired()) {
                fn_8034DF48(4, fn_801B67C4().lock()->field_0x54);
            }
        }
    }
}

void Walker::fn_801AD700(AttackCallbackParam &param) {
    if (!param.field_0x8.expired()) {
        if (field_0x10C.fn_803553E8(param.field_0x8)) {
            param.field_0x30 = 1;
        }
        field_0x10C.fn_803552DC(param.field_0x8);
        if (param.field_0x30 != 0) {
            return;
        }
    }

    if (m_state != 2) {
        param.field_0x30 = 1;
        return;
    }
    if (param.field_0x18.y >= m_position.y) {
        param.field_0x30 = 1;
        return;
    }
    param.field_0x50 = 4.0f;
    param.field_0x4C = fn_8040CF50(field_0x18);
    param.field_0x34 = Fn8040Vector3(0.0f, -1.0f, 0.0f);
}

void Walker::fn_801AD6FC(AttackCallbackParam &param) {}

void Walker::fn_801AD61C(AttackCallbackParam &param) {
    if (!param.field_0x0.expired() && m_state == 2) {
        bool strong = param.field_0x0.lock()->field_0x38 >= 1;

        if (strong && param.field_0x18.y < m_position.y) {
            param.field_0x54 = 5;
            return;
        }
    }

    fn_801AD7DC(param.field_0x50, &param.field_0x18, &param.field_0x24);
    if (fn_801B64F8() <= 0.0f) {
        param.field_0x54 = 3;
    } else {
        param.field_0x54 = 1;
    }
}

void Walker::fn_801AD59C(float dt) {
    switch (m_step) {
    case 0:
        m_model->fn_8020E2BC(0);
        m_step++;
        break;
    }
    field_0xE0 = 2400.0f;
    if (!field_0xA8->fn_80333518()) {
        ChangeState(2);
    }
}

void Walker::fn_801AD3BC(float dt) {
    switch (m_step) {
    case 0:
        m_model->fn_8020E2BC(3);
        field_0x104.Set(2);
        field_0xE0 = 0.0f;
        m_step++;
        return;
    case 1:
        if (m_model->fn_8020E034()->Test(3)) {
            field_0xA8->fn_80333568();
            AddVector(&field_0x18, field_0xEC * (fn_801B6938() == 5 ? 400.0f : 200.0f));
            field_0xE0 = 2400.0f;
            m_step++;
        }
        return;
    case 2:
        if (field_0x104.Test(2)) {
            AddVector(&field_0x24, field_0xEC * (fn_801B6938() == 5 ? 500.0f : 250.0f));
            field_0xDC += dt;
            if (field_0xDC >= 1.25f) {
                field_0x104.Reset(2);
            }
        } else {
            m_step++;
        }
        break;
    }

    if (fn_8040CF90(field_0x18, field_0xEC) <= 0.0f) {
        ChangeState(2);
    } else if (field_0xA8->fn_80333518()) {
        ChangeState(3);
    }
}

void Walker::fn_801AD338(float dt) {
    switch (m_step) {
    case 0:
        m_model->fn_8020E2BC(4);
        field_0xE0 = 2400.0f;
        m_step++;
        break;
    default:
        if (field_0xA8->fn_80333518()) {
            ChangeState(3);
        }
        break;
    }
}

void Walker::fn_801AD2AC(float dt) {
    switch (m_step) {
    case 0:
        m_model->fn_8020E2BC(5);
        field_0xE0 = 0.0f;
        m_step++;
        break;
    case 1:
        if (m_model->fn_8020E040()) {
            ChangeState(0);
        }
        break;
    }
}

void Walker::fn_801AD228(float dt) {
    switch (m_step) {
    case 0:
        m_model->fn_8020E2BC(1);
        m_step++;
        break;
    case 1:
        if (m_model->fn_8020E298() != 1) {
            ChangeState(0);
        }
        break;
    }
}

void Walker::fn_801AD158(float dt) {
    switch (m_step) {
    case 0:
        m_model->fn_8020E2BC(6);
        field_0x104.Set(3);
        m_step++;
        break;
    case 1:
        if (!field_0x104.Test(3)) {
            ChangeState(2);
        } else if (field_0xA8->fn_80333518()) {
            ChangeState(3);
            field_0x104.Reset(3);
        }
        break;
    }
}

void Walker::fn_801ACE34(float dt) {
    Fn8040Vector3 up(field_0xEC);

    if (field_0x104.Test(0)) {
        float gravity = field_0xA8->fn_80333518() ? -4000.0f : -475.0f;

        /* Within 30 degrees of upright, the ground's normal becomes the up vector. */
        float maxTilt = DegreesToRadians(30.0f);
        float cosine = fn_8040CF90(field_0xA8->field_0xC, Fn8040Vector3(0.0f, 1.0f, 0.0f));
        if (cosine > std::cos(maxTilt)) {
            up = field_0xA8->field_0xC;
        }
        AddVector(&field_0x24, up * gravity);
    }

    if (field_0x104.Test(3) && fn_8040CF90(field_0x18, up) < 0.0f) {
        AddVector(&field_0x24, up * 400.0f);
        field_0xE4 = 300.0f;
        field_0xE8 = 7.0f;
    } else {
        field_0xE4 = 25.0f;
        field_0xE8 = 2.25f;
    }

    if (!(field_0xF8.x * field_0xF8.x + field_0xF8.y * field_0xF8.y + field_0xF8.z * field_0xF8.z <
          0.0001f)) {
        Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = fn_8040D044(forward, m_rotation.z);
        forward = fn_8040D118(forward, m_rotation.x);
        forward = fn_8040D0AC(forward, m_rotation.y);

        float speed = fn_8040CF90(field_0xF8, forward);
        speed = Max(speed, 0.05f);
        if (field_0xA8->fn_80333518()) {
            AddVector(&field_0x24, forward * speed * field_0xE0);
        } else {
            AddVector(&field_0x24, field_0xF8 * speed * field_0xE0);
        }
    }

    Fn8040Vector3 velocityAcross;
    Fn8040Vector3 velocityAlong;
    fn_8040F990(&velocityAlong, &velocityAcross, field_0x18, up);
    Fn8040Vector3 accelerationAcross;
    Fn8040Vector3 accelerationAlong;
    fn_8040F990(&accelerationAlong, &accelerationAcross, field_0x24, up);
    fn_804103E8(&m_position, &velocityAcross, &accelerationAcross, field_0xE4, dt);
    fn_804103E8(&m_position, &velocityAlong, &accelerationAlong, field_0xE8, dt);
    field_0x18 = velocityAcross + velocityAlong;
}

void Walker::fn_801ACC84(float dt) {
    if (field_0xF8.x * field_0xF8.x + field_0xF8.y * field_0xF8.y + field_0xF8.z * field_0xF8.z <
        0.0001f) {
        return;
    }

    Fn8040Vector2 angles = fn_8040F664(fn_80016284(field_0xF8));
    float turn = dt * DegreesToRadians(125.0f);
    float rate = turn / fn_8000A980(fn_8040E99C(m_rotation.y - angles.y));
    rate = Clamp(rate, 0.0f, 0.5f);
    m_rotation.y = fn_8040F314(m_rotation.y, angles.y, rate);
    m_rotation.y = fn_8040E99C(m_rotation.y);

    if (!fn_801B67C4().expired()) {
        boost::shared_ptr<CharInfo> rider(fn_801B67C4().lock());
        Fn8040Vector3 lookAt = m_position + fn_8040CEE8(field_0xF8) * 300.0f;

        rider->fn_801DC980(new SetLookAtPositionCommand(lookAt, 0.05f));
    }
}

void Walker::fn_801ACB94() {
    if (m_model != 0) {
        /* The original tests m_model a second time here (USA (GUPE8P) 0x801ACBB0 and 0x801ACBB4:
         * two beq on the same compare), so the inner test is kept. */
        if (m_model != 0) {
            delete m_model;
            m_model = 0;
        }
        if (m_cannon != 0) {
            delete m_cannon;
            m_cannon = 0;
        }
    }

    m_model = new WalkerModel(this);
    if (fn_801B6938() == 6) {
        Fn8040Matrix34 *frame = m_model->fn_8020E1F4(3);
        m_cannon = new UnkObject_80347A18(this, frame);
    }
    if (field_0x74 != 0) {
        fn_8034F250(field_0x74, m_model->fn_8020E1F4(0));
    }
}

void Walker::fn_801ACAB0(float dt) {
    Fn8040Matrix34 matrix;
    matrix = lbl_805E0720;
    fn_8040B848(&matrix, m_rotation.y);
    fn_8040B884(&matrix, m_rotation.x);
    fn_8040B80C(&matrix, m_rotation.z);

    Fn8040Vector3 position = m_position + matrix * Fn8040Vector3(0.0f, -lbl_805EF77C.value, 0.0f);

    m_model->fn_8020E22C(&position, &m_rotation);
    m_model->fn_8020E274(dt);
    if (m_cannon != 0) {
        m_cannon->fn_80347938(dt);
    }
}

void Walker::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_801B4850(5);
    WalkerModel::fn_8020DFD0();
    fn_8006B50C(0x2E, 0);
    fn_8006B50C(0x2F, 0);
}

void Walker::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *Walker::Create(int type) {
    return new Walker(type);
}

void WalkerCannon::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_801B4850(6);
    WalkerModel::fn_8020DF48();
    fn_8006B50C(0x2E, 0);
    fn_8006B50C(0x2F, 0);
}

void WalkerCannon::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *WalkerCannon::Create(int type) {
    return new Walker(type);
}

bool Walker::fn_801B6234() {
    return true;
}

bool Walker::fn_801B624C() {
    return fn_801B6938() == 6;
}

const char *Walker::s_name = "Walker";

} // namespace Vehicle

/* The descriptors of the gadget types "Walker" and "WalkerCannon" (layout in GadgetTypeInfo.h)
 * and the records of vehicle types 5 and 6. Their names are copied in by the static
 * initialiser. */
GadgetTypeInfo lbl_8053B2D8 = {
    Vehicle::Walker::s_name,
    Vehicle::Walker::Initialize,
    Vehicle::Walker::Finalize,
    0,
    0,
    0x80,
    0x4A,
    4,
    0,
    0,
    0,
};

Vehicle::VehicleTypeInfo lbl_805E83D8 = {Vehicle::Walker::s_name, Vehicle::Walker::Create};

const char *Vehicle::WalkerCannon::s_name = "WalkerCannon";

GadgetTypeInfo lbl_8053B2FC = {
    Vehicle::WalkerCannon::s_name,
    Vehicle::WalkerCannon::Initialize,
    Vehicle::WalkerCannon::Finalize,
    0,
    0,
    0x80,
    0x4B,
    4,
    0,
    0,
    0,
};

Vehicle::VehicleTypeInfo lbl_805E83E4 = {Vehicle::WalkerCannon::s_name,
                                         Vehicle::WalkerCannon::Create};
