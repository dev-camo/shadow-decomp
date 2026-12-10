/* The AirSaucer vehicle (class described in Game/AirSaucer.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The callbacks it hands to the attack object, to its attack part and to the CharaColliMove task
 * are boost::function objects built with boost::bind(&AirSaucer::method, this, _1); their
 * manager, invoker and copy functions come from the boost headers.
 *
 * Residuals (the unit is NonMatching for them): the stack slots of the quaternion results in
 * fn_801B04AC, fn_801B05FC and Update, the compare trees of fn_801AF8E8 and fn_801AFF80 (see
 * each function), and one .sdata2 literal: the original pools -1.0f, which only Update uses,
 * between fn_801B04AC's 7.5f and fn_801B05FC's 5.0f (USA (GUPE8P) 0x805F5974), as a literal of
 * a function defined between those two and since dead-stripped would be; here it follows
 * Update's other literals. The other 75 functions and the rest of the data match. */
#include <cmath>
#include <cstdio>
#include "Game/AirSaucer.h"
#include "Game/AngleConversion.h"
#include "Game/BirdBase.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/VehicleEffect.h"
#include "Game/VehicleResource.h"
#include "Game/VehicleTask.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8007A34C.h"
#include "Game/fn_8040C874.h"
#include "Game/fn_8040C908.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Player::SetLookAtPositionCommand;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;

const char *Vehicle::AirSaucer::s_name = "AirSaucer";

/* Three lengths stored at startup (placeholder names; meanings inferred from their uses):
 * lbl_805EF7A8 is the height above the ground probe's point at which fn_801B0154 places the
 * saucer and part of the radius of its probe sphere (fn_801B115C), lbl_805EF7AC the distance
 * within which fn_801B03A8 lets it land. Nothing in this file reads lbl_805EF7A4. */
static UnkStartupFloat_800E2570 lbl_805EF7A4(7.25f);
static UnkStartupFloat_800E2570 lbl_805EF7A8(7.0f);
static UnkStartupFloat_800E2570 lbl_805EF7AC(8.0f);

/* The weapon model description that fn_801AFF80 builds m_model from (layout in
 * Game/UnkWeaponModel_800631FC.h; placeholder names). Initialize adds the numbers 0x16, 3, 0x5C
 * and 0x3E that it names to the resource list. */
static const UnkWeaponModelSubPart_80063828 lbl_804CD08C[1] = {
    {0x5C, 0, 0},
};
static const UnkWeaponModelPart_8006465C lbl_804CD098[2] = {
    {-1, -1, 0x16, 3, lbl_804CD08C, 1},
    {0x2329, 0x232B, 0x3E, -1, 0, 0},
};
static const int lbl_805F5920[1] = {0x2328};
static const UnkWeaponModelDesc_8006465C lbl_804CD0C8 = {lbl_804CD098, 2, lbl_805F5920, 1};

/* Turns from towards to by at most maxAngle about their common perpendicular, and returns to
 * itself when the two are parallel (the cross product is shorter than 0.01; behaviour from the
 * body, name a placeholder). The rotation is built from half the angle (fn_8040FD8C with
 * 0.5 * angle). */
static Fn8040Vector3 fn_801B29C4(const Fn8040Vector3 &from, const Fn8040Vector3 &to,
                                 float maxAngle) {
    Fn8040Vector3 axis;
    axis = fn_8040CFB8(from, to);
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z < 0.0001f) {
        return to;
    }

    float angle = fn_8040F8FC(&from, &to);
    if (angle > maxAngle) {
        angle = maxAngle;
    }

    Fn8040Matrix34 rotation;
    rotation = fn_8040FD8C(fn_8040CEE8(axis), 0.5f * angle);
    return rotation * from;
}

namespace Vehicle {

AirSaucer::AirSaucer(int type) : TVehicleBase(type), m_model(0), field_0x118(0.0f, 0.0f, 0.0f) {
    field_0xD0.fn_801B4DD0(this);
    fn_8040CE60(&field_0x18);
    fn_8040E970(&field_0x118);
    fn_8040C908(&field_0x124);
    fn_8040C908(&field_0x134);
    fn_8040CE60(&field_0x10C);
    field_0x154 = 0.0f;
    field_0xDC.Set(0.0f, 1.0f, 0.0f);
    field_0x104 = 0.0f;
    field_0x15C = 0.0f;
    field_0x9C = new UnkObject_8033377C(this);
    m_state = 0;
}

AirSaucer::~AirSaucer() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
    if (field_0x9C != 0) {
        delete field_0x9C;
    }
    field_0x160.fn_801D455C();
}

void AirSaucer::fn_801B634C() {
    fn_801B6570(10.0f);
    fn_801B6504(10.0f);
    fn_801AFF80();
    fn_801AFB50();
    fn_801B12EC();
    fn_801B61DC(boost::bind(&AirSaucer::fn_801B0CD4, this, _1));
}

void AirSaucer::OnCommand(CharCommand *command) {
    if (field_0x144.Test(3)) {
        fn_8040CE60(&field_0x18);
        field_0x144.Reset(0);
    } else {
        field_0x144.Set(0);
    }

    switch (command->m_type) {
    case 1: /* AccelerateInputCommand */
        AddVector(&field_0x10C, static_cast<AccelerateInputCommand *>(command)->m_vector);
        command->m_flags |= 2;
        break;
    case 2: /* SetPositionCommand */ {
        SetPositionCommand *setPosition = static_cast<SetPositionCommand *>(command);

        field_0x64 = setPosition->m_position;
        m_position = setPosition->m_position;
        field_0x144.Set(6);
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
        field_0x9C->fn_80333568();
        command->m_flags |= 2;
        break;
    case 7: /* DamageCommand */ {
        DamageCommand *damage = static_cast<DamageCommand *>(command);

        fn_801AFA1C(damage->field_0x14, &m_position, &damage->field_0x18);
        command->m_flags |= 2;
        break;
    }
    case 0x15: /* ControlVehicleCommand */
        switch (static_cast<ControlVehicleCommand *>(command)->m_control) {
        case 1:
            fn_801B6030(0);
            command->m_flags |= 2;
            break;
        case 2: {
            UnkCharaColliMoveRecord_803334A4 *record = fn_801B6150();

            if (record != 0 && record->fn_803333E8()) {
                boost::shared_ptr<CharInfo> character = record->field_0x4.lock();

                /* Character type 0x37 (meaning unknown) is handed the saucer to use. */
                if (character->field_0x50 == 0x37) {
                    character->fn_801DC980(new UseCommand(GetSelf()));
                    command->m_flags |= 2;
                    break;
                }
            }
            field_0x144.Set(4);
            command->m_flags |= 2;
            break;
        }
        case 4:
            if (field_0x144.Test(1)) {
                field_0x144.Set(5);
            } else {
                fn_801B6030(0);
            }
            command->m_flags |= 2;
            break;
        }
        break;
    }

    if (!(command->m_flags & 2)) {
        fn_801B6860(command);
    }
}

void AirSaucer::fn_801B6348(const UnkProbeIterator_80027374 &hit) {
    UnkProbeHit_8001E9BC *probeHit;
    UnkWorld_80021B08 *world = fn_80021B08();
    probeHit = hit.node->hit;
    Fn8040Vector3 normal(*fn_800266D4(probeHit));
    Fn8040Vector3 point(*fn_8001E9BC(probeHit));

    if (m_attack.get() != 0 && fn_800C3ED4(world, hit.node) && !fn_801B67C4().expired()) {
        /* The payload is the hit's normal, which the saucer's callbacks (fn_801AF8E8,
         * fn_801AF940) read from AttackCallbackParam::field_0x58 while this call runs. */
        fn_800C40C4(world, m_attack, hit.node, &normal);
    } else {
        fn_801AF7B8(2.0f, &point, &normal);
    }
}

void AirSaucer::SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    TVehicleBase::SetPosition(position, rotation);
    fn_800632E8(m_model, position, rotation);
    fn_8040CE60(&field_0x18);
    field_0x64 = m_position;
    field_0x118 = m_rotation;
    fn_8040C908(&field_0x124);
    fn_8040C908(&field_0x134);
    field_0x148 = m_position + Fn8040Vector3(0.0f, 5.0f, 0.0f);
    field_0x144.Set(6);
}

} // namespace Vehicle

/* Matching workaround: the original's 4-float copy follows Update, its first caller, as the
 * out-of-line copy of an inline function does; the 4-float vector's copy members are not modelled
 * (see Game/fn_8040_vector_types.h), and the other callers call it by this name. It is defined
 * here as an ordinary function, after Update in this reverse-ordered file, which gives the same
 * address. The whole-struct assignment calls the vector's implicit assignment, an inline function,
 * so the copy stays out of line; a member-by-member body is inlined into Update. Revisit when the
 * vector's copy members are modelled. */
extern "C" void fn_801B1DD4(Fn8040Vector4 *destination, const Fn8040Vector4 &source) {
    *destination = source;
}

namespace Vehicle {

/* Residual (NonMatching): the quaternion temporaries' stack slots, as in fn_801B04AC. */
void AirSaucer::Update(float dt) {
    if (field_0x15C > 0.0f) {
        fn_800631D0(m_model);
        field_0x15C -= dt;
        if (field_0x15C <= 0.0f) {
            field_0x15C = 0.0f;
            fn_800631AC(m_model);
        }
    }

    if (field_0x9C != 0) {
        field_0x9C->fn_80333700(fn_8040CF2C(field_0x18) > 100.0f);
        field_0x9C->fn_80333708(dt);
    }

    switch (m_state) {
    case 0:
        fn_801B0B64(dt);
        fn_801B0E8C(dt);
        fn_801B0910(dt);
        fn_801B073C(dt, &field_0x10C);
        fn_801B05FC(dt);
        fn_801B04AC(dt);
        fn_801B0014(dt);
        if (!fn_801B67C4().expired()) {
            m_state = 1;
        }
        break;
    case 1:
        if (fn_801B67C4().expired()) {
            m_state = 0;
            break;
        }
        fn_801B0B64(dt);
        fn_801B0E8C(dt);
        fn_801B0910(dt);
        fn_801B073C(dt, &field_0x10C);
        fn_801B05FC(dt);
        fn_801B04AC(dt);
        if (field_0x9C->fn_80333518() && field_0x144.Test(4)) {
            m_state = 2;
            break;
        }
        if (fn_801B03A8(dt)) {
            m_state = 5;
        }
        break;
    case 2:
        fn_8040F990(0, &field_0x18, field_0x18, field_0xDC);
        AddVector(&field_0x18, field_0x9C->field_0xC * 100.0f);
        field_0x9C->fn_80333568();
        fn_801D54F4(fn_80053164(), 0x2044, &m_position, 0, 1);
        m_state = 3;
        /* fall through */
    case 3:
        if (field_0x144.Test(4)) {
            fn_8040F990(0, &field_0x18, field_0x18, field_0xDC);
            AddVector(&field_0x18, field_0xDC * 100.0f);
            fn_801D54F4(fn_80053164(), 0x2045, &m_position, 0, 1);
            m_state = 4;
        }
        /* fall through */
    case 4:
        fn_801B0B64(dt);
        fn_801B0E8C(dt);
        fn_801B0910(dt);
        fn_801B073C(dt, &field_0x10C);
        fn_801B05FC(dt);
        fn_801B04AC(dt);
        if (fn_801B03A8(dt)) {
            m_state = 5;
            break;
        }
        if (field_0x9C->fn_80333518()) {
            m_state = 1;
        }
        break;
    case 5:
        field_0x100 = fn_8040CF50(field_0x18);
        field_0xF4 = Fn8040Vector3(0.0f, 1.0f, 0.0f);
        field_0xA0.fn_80334480(0, &field_0xE8, 0);
        field_0x104 = 0.25f;
        field_0x108 = 0.0f;
        field_0x144.Set(1);
        field_0x144.Set(2);
        m_state = 6;
        /* fall through */
    case 6:
        if (field_0x144.Test(5) && 0.0f == field_0x108) {
            field_0x100 += 50.0f;
            field_0x108 = 0.5f;
        }
        if (field_0xA0.fn_803344A4(dt * field_0x100)) {
            fn_801B0154(dt);
            fn_801B006C(dt);
        } else {
            field_0x144.Reset(1);
            m_state = 1;
            break;
        }
        fn_801B0910(dt);
        fn_801B073C(dt, &field_0xE8);
        fn_801B05FC(dt);
        fn_801B04AC(dt);
        if (field_0x144.Test(4)) {
            field_0x144.Reset(1);
            m_state = 2;
            break;
        }
        if (!fn_8000A950(dt)) {
            field_0x18 = (m_position - field_0x64) * (1.0f / dt);
        }
        break;
    }

    Fn8040Matrix34 matrix;
    matrix = lbl_805E0720;

    Fn8040Vector4 rotation;
    fn_801B1DD4(&rotation, fn_8040CA10(&field_0x134, &field_0x124));
    fn_8040B8C0(&matrix, &rotation);

    /* Keep the saucer within 50 degrees of upright. */
    Fn8040Vector3 up = matrix * Fn8040Vector3(0.0f, 1.0f, 0.0f);
    float cosine = Dot(up, Fn8040Vector3(0.0f, 1.0f, 0.0f));
    if (cosine < std::cos(DegreesToRadians(50.0f))) {
        float angle = std::acos(cosine);
        Fn8040Vector4 limited;

        fn_8040C3EC(&limited, &lbl_805E0790, &rotation, DegreesToRadians(50.0f) / angle);
        fn_8007A34C(&rotation, &limited);
        matrix = lbl_805E0720;
        fn_8040B8C0(&matrix, &rotation);
    }

    fn_8040B848(&matrix, field_0x118.y);
    fn_8040B884(&matrix, field_0x118.x);
    fn_8040B80C(&matrix, field_0x118.z);
    m_rotation = fn_8040F364(matrix * Fn8040Vector3(0.0f, 0.0f, -1.0f),
                             matrix * Fn8040Vector3(0.0f, 1.0f, 0.0f));

    fn_800632E8(m_model, &m_position, &m_rotation);
    fn_800632A0(m_model, dt);

    {
        UnkContainer_80097D98 ignored;

        ignored.fn_8009514C(fn_801B6380());
        ignored.fn_8009514C(fn_801B6350());
        fn_800935B4(&field_0xA4, m_position, Fn8040Vector3(0.0f, -1.0f, 0.0f) * 100.0f, &ignored);
        field_0x144.Reset(6);
    }
    fn_803563D0(&field_0xA4, 6.0f);

    if (fn_801B64F8() <= 0.0f) {
        fn_801D54F4(fn_80053164(), 0x2049, &m_position, 0, 1);
        if (field_0x74 != 0) {
            /* The vehicle's field_0x74 always holds its Vehicle::Effect task (see
             * TVehicleBase). */
            static_cast<Effect *>(field_0x74)->fn_8034F1D0(fn_80063234(m_model, 0));
        }
        fn_801B6030(0);
        fn_801B6944();
    }

    fn_801C067C(this, field_0xD0.fn_801B4D84());

    if (!field_0x144.Test(1) && field_0x9C->fn_80333540() && !fn_801B67C4().expired()) {
        fn_8034DF48(10, fn_801B67C4().lock()->field_0x54);
    }
    if (field_0x9C->fn_803334F0()) {
        fn_801B5FA4();
    }

    fn_8040CE60(&field_0x24);
    fn_8040CE60(&field_0x10C);
    field_0x64 = m_position;
    field_0x144.Reset(4);
    field_0x144.Reset(5);
}

void AirSaucer::fn_801B62C4() {
    TVehicleBase::fn_801B62C4();
    field_0x160.fn_801D455C();
    field_0x160 = fn_801D3DC8(0x2043, &m_position, this);
    fn_801B115C();
}

void AirSaucer::fn_801B6254() {
    TVehicleBase::fn_801B6254();
    field_0x160.fn_801D455C();
    fn_801B12EC();
}

void AirSaucer::fn_801B6220() {
    fn_800631D0(m_model);
}

void AirSaucer::fn_801B621C() {
    fn_800631AC(m_model);
}

bool AirSaucer::fn_801B6214() {
    return fn_80063178(m_model);
}

void AirSaucer::fn_801B6210() {
    fn_80063154(m_model);
    field_0xD0.fn_801B4C4C();
}

void AirSaucer::fn_801B620C() {
    fn_80063130(m_model);
    field_0xD0.fn_801B4CA0();
}

void AirSaucer::fn_801B6208(const Unk801A35ACParameters *parameters) {
    fn_8006310C(m_model, parameters);
}

void AirSaucer::fn_801B12EC() {
    UnkResourceManager_800122D4 *resources = fn_800122D4();

    void *collision = fn_8001277C(resources, 3, 0x51);

    fn_801B641C(collision);
    fn_801B64B8(fn_8001277C(resources, 3, 0x52));
    field_0xD0.fn_801B4CF4();
    field_0xD0.fn_801B4D60();
}

void AirSaucer::fn_801B115C() {
    UnkWorld_80021B08 *world = fn_80021B08();
    boost::shared_ptr<CharaColliBase> probe =
        fn_800C7DEC(world, boost::weak_ptr<CharInfo>(GetSelf()), 0x302, 2, 0, &lbl_805E07A0,
                    0.51f + lbl_805EF7A8.value);

    fn_801B6470(probe);
    fn_801B63D4(boost::shared_ptr<CharaColliBase>());
    field_0xD0.fn_801B4DAC(probe);
    field_0xD0.fn_801B4D18(boost::bind(&AirSaucer::fn_801AF750, this, _1));
}

void AirSaucer::fn_801B0E8C(float dt) {
    if (!field_0x144.Test(3)) {
        Fn8040Vector3 movement = m_position - field_0x64;
        Fn8040Vector3 position = field_0x64;

        field_0x9C->fn_80333590(&position, &movement, 1, 0);
        if (field_0x9C->fn_80333518() && !fn_8000A950(dt)) {
            field_0x18 = movement * (1.0f / dt);
        }
        m_position = position;
    }
}

void AirSaucer::fn_801B0CD4(CharaColliMoveArgs &args) {
    /* The transform from the old position and rotation (field_0x28, field_0x34) to the new ones
     * (field_0xC, field_0x18): the rider moves and turns with the saucer. */
    Fn8040Matrix34 matrix;
    matrix = fn_8040B034(args.field_0xC);
    matrix = fn_8040FFBC(matrix, &args.field_0x18, args.field_0x24);
    matrix = fn_8040FEBC(&matrix, &args.field_0x34, args.field_0x40);
    fn_8040B59C(&matrix, fn_80016284(args.field_0x28));

    args.field_0x4->m_position = matrix * args.field_0x4->m_position;
    args.field_0x4->m_rotation.y += args.field_0x18.y - args.field_0x34.y;

    if (field_0x144.Test(3)) {
        field_0x64 = m_position;
    } else {
        Fn8040Vector3 movement = m_position - field_0x64;
        Fn8040Vector3 position = field_0x64;
        UnkContainer_80097D98 ignored;

        if (args.field_0x0 != 0 && args.field_0x0->fn_803333E8() &&
            !args.field_0x0->field_0xC.expired()) {
            ignored.fn_8009514C(args.field_0x0->field_0xC.lock());
        }
        field_0x9C->fn_80333590(&position, &movement, 0, &ignored);
        m_position = position;
        field_0x64 = position;
    }
}

void AirSaucer::fn_801B0B64(float dt) {
    float push;
    float damping;
    float verticalDamping;
    float acceleration;

    if (field_0x9C->fn_80333518()) {
        acceleration = 270.0f;
        push = -1300.0f;
        damping = 0.98f;
        verticalDamping = 0.75f;
    } else {
        acceleration = 220.0f;
        push = -320.0f;
        damping = 3.0f;
        verticalDamping = 1.0f;
    }

    if (field_0x144.Test(0)) {
        AddVector(&field_0x24, field_0xDC * push);
    }
    AddVector(&field_0x24, field_0x10C * acceleration);

    /* Split the velocity and the acceleration into their parts along field_0xDC and across it,
     * and advance each pair with its own damping. */
    Fn8040Vector3 velocityAcross;
    Fn8040Vector3 velocityAlong;
    Fn8040Vector3 accelerationAcross;
    Fn8040Vector3 accelerationAlong;
    fn_8040F990(&velocityAlong, &velocityAcross, field_0x18, field_0xDC);
    fn_8040F990(&accelerationAlong, &accelerationAcross, field_0x24, field_0xDC);
    fn_800938CC(&m_position, &velocityAcross, &accelerationAcross, damping, dt);
    fn_800938CC(&m_position, &velocityAlong, &accelerationAlong, verticalDamping, dt);
    field_0x18 = velocityAcross + velocityAlong;
}

void AirSaucer::fn_801B0910(float dt) {
    AddVector(&field_0x148, fn_801B6108() * dt);

    float target = 0.96875f * (1.0f - fn_8040CF50(field_0x18) / 100.0f);
    if (!(field_0x10C.x * field_0x10C.x + field_0x10C.y * field_0x10C.y +
              field_0x10C.z * field_0x10C.z <
          0.0001f) &&
        target > field_0x154) {
        target = field_0x154;
    }

    static const float kMaxBlend = 0.96875f;
    field_0x154 += 0.1f * (target - field_0x154);
    field_0x154 = fn_80070460(field_0x154, 0.0f, kMaxBlend);

    Fn8040Vector3 goal = m_position + Fn8040Vector3(0.0f, 5.0f, 0.0f) + field_0x18 * 0.0078125f;
    float blend = (1.0f - field_0x154) * (60.0f * dt);
    blend = fn_80070460(blend, 0.0f, 1.0f);
    AddVector(&field_0x148, (goal - field_0x148) * blend);

    float height = Dot(goal - field_0x148, Fn8040Vector3(0.0f, 1.0f, 0.0f));
    if (height > 2.0f) {
        AddVector(&field_0x148, Fn8040Vector3(0.0f, 1.0f, 0.0f) * (height - 2.0f));
    } else if (height < -2.0f) {
        AddVector(&field_0x148, Fn8040Vector3(0.0f, 1.0f, 0.0f) * (2.0f + height));
    }
}

void AirSaucer::fn_801B073C(float dt, const Fn8040Vector3 *input) {
    if (input->x * input->x + input->y * input->y + input->z * input->z < 0.0001f) {
        return;
    }

    Fn8040Vector2 angles = fn_8040F664(fn_80016284(*input));
    float turn = dt * DegreesToRadians(250.0f);
    float rate = turn / fn_8000A980(fn_8040E99C(field_0x118.y - angles.y));
    rate *= 1.0f - field_0x154;
    rate = fn_80070460(rate, 0.0f, 0.1f);
    field_0x118.y = fn_8040F314(field_0x118.y, angles.y, rate);
    field_0x118.y = fn_8040E99C(field_0x118.y);

    if (!fn_801B67C4().expired()) {
        boost::shared_ptr<CharInfo> rider(fn_801B67C4().lock());

        if (rider->field_0x5C == 1) {
            Fn8040Vector3 lookAt = m_position + fn_8040CEE8(*input) * 300.0f;

            rider->fn_801DC980(new SetLookAtPositionCommand(lookAt, 0.05f));
        }
    }
}

/* Residual (NonMatching): the quaternion temporaries' stack slots, as in fn_801B04AC. */
void AirSaucer::fn_801B05FC(float dt) {
    Fn8040Vector3 up;
    Fn8040Vector3 towardsTarget;
    up = fn_8040CEE8(Fn8040Vector3(0.0f, 5.0f, 0.0f));
    towardsTarget = fn_8040CEE8(field_0x148 - m_position);
    Fn8040Vector3 axis = fn_8040CEE8(fn_8040CFB8(up, towardsTarget));

    Fn8040Vector4 target;
    float cosine = Dot(up, towardsTarget);
    if (cosine >= 0.9998f) {
        fn_8007A34C(&target, &lbl_805E0790);
    } else {
        Fn8040Vector4 turn;
        fn_8040C874(&turn, &axis, fn_80015D68(cosine));
        fn_8007A34C(&target, &turn);
    }

    float rate = 15.0f * dt;
    rate = fn_800704AC(rate, 1.0f);
    Fn8040Vector4 blended;
    fn_8040C3EC(&blended, &field_0x124, &target, rate);
    fn_8007A34C(&field_0x124, &blended);
}

/* Residual (NonMatching): 16 of the function's 84 words differ, all stack offsets. The original
 * keeps fn_8040C874's and fn_8040C3EC's quaternion results in compiler temporaries, after the
 * named locals, as by-value results passed straight to fn_8007A34C would be. Both take an output
 * pointer here, because their callers in other files (fn_8040EFA4.cpp, EffectLocus.cpp,
 * PlayerShadowMotion.cpp, EffectLocusRW3.cpp) compile to the original only with it, so the
 * results are named locals and take the first slots. fn_801B05FC (18 of 80 words) and Update
 * (31 of 557) differ the same way. An inline helper that computes into a local and copies it
 * changes the code further. */
void AirSaucer::fn_801B04AC(float dt) {
    Fn8040Vector3 up;
    Fn8040Vector3 normal;
    up = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    if (field_0x9C->fn_80333518()) {
        normal = field_0x9C->field_0xC;
    } else {
        normal = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    }
    Fn8040Vector3 axis = fn_8040CEE8(fn_8040CFB8(up, normal));

    Fn8040Vector4 target;
    float cosine = Dot(up, normal);
    if (cosine >= 0.9998f) {
        fn_8007A34C(&target, &lbl_805E0790);
    } else {
        Fn8040Vector4 turn;
        fn_8040C874(&turn, &axis, fn_80015D68(cosine));
        fn_8007A34C(&target, &turn);
    }

    float rate = 7.5f * dt;
    rate = fn_800704AC(rate, 1.0f);
    Fn8040Vector4 blended;
    fn_8040C3EC(&blended, &field_0x134, &target, rate);
    fn_8007A34C(&field_0x134, &blended);
}

bool AirSaucer::fn_801B03A8(float dt) {
    if (field_0x104 >= 0.0f) {
        field_0x104 -= dt;
        return false;
    }
    if (field_0xA0.fn_803344C8(&m_position, &field_0x18)) {
        Fn8040Vector3 point;
        Fn8040Vector3 forward;
        Fn8040Vector3 normal;
        field_0xA0.fn_80334480(&point, &forward, &normal);
        Fn8040Vector3 offset = point - m_position;
        if (Dot(normal, offset) >= 0.0f) {
            return false;
        }
        if (Dot(field_0x18, normal) > 0.01f) {
            return false;
        }
        return !(fn_8040CF2C(offset) > lbl_805EF7AC.value * lbl_805EF7AC.value);
    }
    return false;
}

void AirSaucer::fn_801B0154(float dt) {
    bool settled = true;
    Fn8040Vector3 point;
    Fn8040Vector3 forward;
    Fn8040Vector3 normal;
    field_0xA0.fn_80334480(&point, &forward, &normal);

    float maxTurn = dt * DegreesToRadians(360.0f);
    field_0xF4 = fn_801B29C4(field_0xF4, normal, maxTurn);
    field_0xE8 = fn_801B29C4(field_0xE8, forward, maxTurn);
    Fn8040Vector3 side = fn_8040CFB8(field_0xE8, field_0xF4);
    fn_8040CE74(&field_0xF4);
    field_0xE8 = fn_8040CEE8(fn_8040CFB8(field_0xF4, side));

    AddVector(&point, field_0xF4 * lbl_805EF7A8.value);
    m_position = point;

    float timer = field_0x108;
    if (timer > 0.0f) {
        m_position = fn_800930AC(point, point, field_0xF4 * -100.0f, timer / 0.5f);
        field_0x108 -= dt;
        if (field_0x108 <= 0.0f) {
            field_0x108 = 0.0f;
        }
        settled = false;
    }
    m_rotation = fn_8040F364(field_0xE8, field_0xF4);

    if (settled) {
        if (!field_0x144.Test(2)) {
            field_0x144.Set(2);
            if (!fn_801B67C4().expired()) {
                fn_8034DF48(10, fn_801B67C4().lock()->field_0x54);
            }
        }
    } else {
        field_0x144.Reset(2);
    }
}

void AirSaucer::fn_801B006C(float dt) {
    float slope = Dot(Fn8040Vector3(0.0f, 1.0f, 0.0f), field_0xE8);
    if (slope >= 0.0f) {
        field_0x100 -= dt * (100.0f * slope);
    } else {
        field_0x100 -= dt * (40.0f * slope);
    }

    if (field_0x100 > 360.0f) {
        field_0x100 -= 100.0f * dt;
        field_0x100 = field_0x100 > 360.0f ? field_0x100 : 360.0f;
    }
    field_0x100 = field_0x100 > 10.0f ? field_0x100 : 10.0f;
}

bool AirSaucer::fn_801B0014(float dt) {
    if (fn_801B67C4().expired() && field_0x9C->fn_80333518()) {
        fn_8040CE38(&field_0x18, 0.7f);
    }
    return false;
}

/* Residual (NonMatching): the original (USA (GUPE8P) 0x801AFF80, 0x94 bytes) branches twice on
 * the null test of m_model (beq at 0x801AFF9C and 0x801AFFA0), as a second test of the same
 * pointer, for example in a deleting helper, would compile; this compiles one branch (0x90
 * bytes). The rest of the function matches. */
void AirSaucer::fn_801AFF80() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
    m_model = new UnkWeaponModel_800631FC(3, &lbl_804CD0C8);
    if (field_0x74 != 0) {
        fn_8034F250(field_0x74, fn_80063234(m_model, 0));
    }
}

void AirSaucer::fn_801AFB50() {
    m_attack = fn_801C08F0(GetSelf(), boost::bind(&AirSaucer::fn_801AF940, this, _1),
                           boost::bind(&AirSaucer::fn_801AF8E8, this, _1));
}

void AirSaucer::fn_801AFA1C(float damage, const Fn8040Vector3 *position,
                            const Fn8040Vector3 *direction) {
    int vibration = -1;

    if (damage >= 1.0f) {
        fn_801D2AFC(0, position, direction, 0x17, 0);
        if (field_0x15C <= 0.0f) {
            fn_801B6510(-std::floor(damage));
            field_0x15C = 2.0f;
            fn_801D54F4(fn_80053164(), 0x2048, &m_position, 0, 1);
            vibration = 4;
        }
    } else if (damage > 0.3f) {
        vibration = 1;
    }

    if (vibration != -1 && !fn_801B67C4().expired()) {
        fn_8034DF48(vibration, fn_801B67C4().lock()->field_0x54);
    }
}

void AirSaucer::fn_801AF940(AttackCallbackParam &param) {
    static const float kMaxDamage = 2.0f;
    float speed = fn_8040CF50(field_0x18);
    /* The original stores the zero before the quotient replaces it (USA (GUPE8P) 0x801AF974): the
     * variable is kept in memory, as fn_800704AC takes it by reference. */
    float damage = 0.0f;
    damage = speed / 100.0f;
    damage = fn_800704AC(damage, kMaxDamage);
    param.field_0x50 = damage;

    /* The payload is the hit normal that fn_801B6348 passes. */
    const Fn8040Vector3 *normal = static_cast<const Fn8040Vector3 *>(param.field_0x58);
    if (normal != 0) {
        float facing = -Dot(fn_8040CEE8(field_0x18), *normal);
        if (facing <= 0.0f) {
            param.field_0x50 = 0.0f;
        } else {
            param.field_0x50 *= facing;
        }
    }
    param.field_0x50 = std::floor(param.field_0x50);
}

/* Residual (NonMatching): the original (USA (GUPE8P) 0x801AF8E8, 0x58 bytes) tests field_0x54
 * with a compare tree that also branches on 2 (cmpwi 2, beq, bge, cmpwi 1, bge, b, b), as a
 * switch with a second case label whose body only breaks compiles; this one-case switch compiles
 * to a single compare (0x48 bytes). Nothing here shows what a case 2 would be, so it is not
 * written. */
void AirSaucer::fn_801AF8E8(AttackCallbackParam &param) {
    float damage = 1.0f;

    switch (param.field_0x54) {
    case 1:
        damage = 2.0f;
        break;
    }
    /* The payload is the hit normal that fn_801B6348 passes. */
    const Fn8040Vector3 *normal = static_cast<const Fn8040Vector3 *>(param.field_0x58);
    if (normal != 0) {
        fn_801AF7B8(damage, &param.field_0x18, normal);
    }
}

void AirSaucer::fn_801AF7B8(float damage, const Fn8040Vector3 *position,
                            const Fn8040Vector3 *normal) {
    if (fn_8000A980(Dot(*normal, Fn8040Vector3(0.0f, 1.0f, 0.0f))) > 0.087f) {
        return;
    }

    Fn8040Vector3 across;
    fn_8040F990(0, &across, fn_8040CEE8(field_0x18), Fn8040Vector3(0.0f, 1.0f, 0.0f));
    if (fn_8040CF2C(across) < 0.1f) {
        return;
    }

    static const float kMaxSpeedFactor = 3.0f;
    float speed = fn_8040CF50(field_0x18);
    /* Stored as zero first, as in fn_801AF940 (USA (GUPE8P) 0x801AF874). */
    float speedFactor = 0.0f;
    speedFactor = speed / 200.0f;
    speedFactor = fn_800704AC(speedFactor, kMaxSpeedFactor);
    damage *= speedFactor;

    float facing = -Dot(across, *normal);
    if (facing <= 0.0f) {
        damage = 0.0f;
    } else {
        damage *= facing;
    }
    fn_801AFA1C(damage, position, normal);
}

void AirSaucer::fn_801AF750(AttackCallbackParam &param) {
    fn_801AFA1C(param.field_0x50, &param.field_0x18, &param.field_0x24);
    if (fn_801B64F8() <= 0.0f) {
        param.field_0x54 = 3;
    } else {
        param.field_0x54 = 1;
    }
}

void AirSaucer::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_801B4850(7);
    fn_8006B50C(0x16, 0);
    fn_8006B50C(3, 0);
    fn_8006B50C(0x5C, 0);
    fn_8006B50C(0x3F, 0);
    fn_8006B50C(0x3E, 0);
    fn_8006B50C(0x51, 0);
    fn_8006B50C(0x52, 0);
}

void AirSaucer::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *AirSaucer::Create(int type) {
    return new AirSaucer(type);
}

bool AirSaucer::fn_801B6234() {
    return true;
}

} // namespace Vehicle

/* The descriptor of the gadget type "AirSaucer" (layout in GadgetTypeInfo.h). Its name, like the
 * name of the vehicle type record below, is copied in by the static initialiser. */
GadgetTypeInfo lbl_8053B4B0 = {
    Vehicle::AirSaucer::s_name,
    Vehicle::AirSaucer::Initialize,
    Vehicle::AirSaucer::Finalize,
    0,
    0,
    0x80,
    0x4C,
    4,
    0,
    0,
    0,
};

/* The record of vehicle type 7. */
Vehicle::VehicleTypeInfo lbl_805E8440 = {Vehicle::AirSaucer::s_name, Vehicle::AirSaucer::Create};
