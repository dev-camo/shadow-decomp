/* Vehicle::BirdBase::BirdBase, the base class of the flying vehicles (class described in
 * Game/BirdBase.h). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to its attack object and its attack part are boost::function objects
 * built with boost::bind(&BirdBase::method, this, _1); their manager, invoker and copy functions
 * come from the boost headers. */
#include <cmath>
#include "Game/BirdBase.h"
#include "Game/AirWingCamera.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectElement.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleEffect.h"
#include "Game/VehicleResource.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_801BFC28.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerCommands.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace Vehicle {
namespace BirdBase {

BirdBase::BirdBase(int type, const UnkBirdBaseParams_8053B5E8 *params)
    : TVehicleBase(type), field_0xB0(0.0f, 0.0f, 0.0f), m_params(params) {
    m_model = 0;
    field_0x100 = 0;
    field_0x108.fn_801B4DD0(this);
    fn_8040E970(&field_0xB0);
    fn_8040CE60(&field_0xBC);
    fn_8040CE60(&field_0xC8);
    fn_8040CE60(&field_0xD4);
    field_0x11C = 0.0f;
    field_0x118 = 0.0f;
    field_0xFC = 0;
    field_0xF8 = 0;
}

BirdBase::~BirdBase() {
    if (field_0x100 != 0) {
        delete field_0x100;
        field_0x100 = 0;
    }
}

void BirdBase::OnCommand(CharCommand *command) {
    if (!(command->m_flags & 2)) {
        switch (command->m_type) {
        case 1: /* AccelerateInputCommand */
            if (field_0x9C.Test(3) && !field_0x9C.Test(9)) {
                AddVector(&field_0xE0, static_cast<AccelerateInputCommand *>(command)->m_vector);
                field_0x9C.Set(1);
                field_0x9C.Reset(7);
                command->m_flags |= 2;
            }
            break;
        case 4: /* ClrVelocityCommand */
            fn_8040CE60(&field_0xC8);
            command->m_flags |= 2;
            break;
        case 5: /* SetVelocityCommand: the velocity is given in the path's frame */
            field_0xC8 =
                fn_8040B67C(fn_802CA4C0(), static_cast<SetVelocityCommand *>(command)->m_velocity);
            command->m_flags |= 2;
            break;
        case 7: /* DamageCommand */ {
            DamageCommand *damage = static_cast<DamageCommand *>(command);

            fn_802CAC14(damage->field_0x14, &m_position, &damage->field_0x18);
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
                field_0x9C.Set(2);
                command->m_flags |= 2;
                break;
            case 3:
                field_0x9C.Reset(2);
                command->m_flags |= 2;
                break;
            case 4:
                fn_801B6030(0);
                command->m_flags |= 2;
                break;
            }
            break;
        }

        if (!(command->m_flags & 2)) {
            fn_801B6860(command);
        }
    }
}

void BirdBase::fn_801B6348(const UnkProbeIterator_80027374 &hit) {
    UnkProbeHit_8001E9BC *probeHit;
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    probeHit = hit.node->GetHit();
    Fn8040Vector3 normal(*fn_800266D4(probeHit));
    Fn8040Vector3 point(*fn_8001E9BC(probeHit));

    if (field_0x10C.get() != 0 && fn_800C3ED4(world, hit.node)) {
        /* The payload is the hit's normal, which fn_802CAB54 and fn_802CAAF8 read from
         * AttackCallbackParam::field_0x58 while this call runs. */
        fn_800C40C4(world, field_0x10C, hit.node, &normal);
    } else {
        fn_802CA9F8(m_params->field_0x50, &point, &normal);
    }
}

void BirdBase::SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    TVehicleBase::SetPosition(position, rotation);
    m_model->fn_802C9000(position, rotation);
    field_0xA4 = m_position;
}

void BirdBase::Update(float dt) {
    if (field_0x118 > 0.0f) {
        m_model->fn_802C8F60();
        field_0x118 -= dt;
        if (field_0x118 <= 0.0f) {
            field_0x118 = 0.0f;
            m_model->fn_802C8F3C();
        }
    }

    switch (field_0xFC) {
    case 0:
        field_0x9C.Reset(7);
        break;
    case 1:
        fn_802CB3F4(dt);
        break;
    case 2:
        fn_802CB210(dt);
        break;
    case 3:
        fn_802CB190(dt);
        break;
    case 4:
        switch (field_0xF8) {
        case 0:
            if (field_0x74 != 0) {
                /* The vehicle's field_0x74 always holds its Vehicle::Effect task (see
                 * TVehicleBase). */
                static_cast<Effect *>(field_0x74)->fn_8034F1D0(m_model->fn_802C8FC4(0));
            }
            field_0x9C.Reset(0);
            field_0x9C.Reset(5);
            field_0xF8++;
            break;
        case 1:
            fn_801B6944();
            break;
        }
        break;
    }

    fn_802C977C();
    if (field_0x9C.Test(5)) {
        fn_802CA11C(dt);
    }
    fn_802C98F4(dt);
    if (field_0x9C.Test(0xA)) {
        fn_802CA594(dt);
    } else {
        fn_802CA898(dt);
    }

    if (field_0x9C.Test(0)) {
        Fn8040Vector3 position(field_0xA4);
        Fn8040Vector3 movement(m_position - field_0xA4);
        if (fn_801BFC28(this, &position, &movement, &field_0x114, 0, m_params->field_0x00)) {
            m_position = position;
            if (!fn_8000A950(dt)) {
                field_0x18 = movement * (1.0f / dt);
            }
            if (field_0x9C.Test(0xA)) {
                fn_802CA378();
            }
            if (field_0x9C.Test(8)) {
                field_0xFC = 4;
                field_0xF8 = 0;
            }
        } else {
            m_position = position;
        }
    }

    m_model->fn_802C9000(&m_position, &m_rotation);
    m_model->fn_802C9068(dt);
    fn_801C067C(this, field_0x108.fn_801B4D84());
    fn_8040CE60(&field_0xD4);
    fn_8040CE60(&field_0x24);
    fn_8040CE60(&field_0xE0);
    field_0xA4 = m_position;
    field_0x9C.Reset(1);
    field_0x9C.Set(7);
}

void BirdBase::fn_801B62C4(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::fn_801B62C4(character);
    field_0xFC = 1;
    field_0xF8 = 0;
    field_0x9C.Set(6);
    field_0x9C.Set(0);

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    boost::shared_ptr<CharaColliBase> probe;
    probe = fn_800C7DEC(world, boost::weak_ptr<CharInfo>(GetSelf()), 0, 1, 0, &lbl_805E07A0,
                        m_params->field_0x04);
    field_0x108.fn_801B4DAC(probe);
    field_0x108.fn_801B4D18(boost::bind(&BirdBase::fn_802CA990, this, _1));
}

void BirdBase::fn_801B6254() {
    TVehicleBase::fn_801B6254();
    field_0x108.fn_801B4CF4();
    field_0x108.fn_801B4D60();
    field_0x9C.Reset(0xA);
    field_0x9C.Reset(3);
    field_0x9C.Reset(4);
    field_0x9C.Reset(6);
    if (field_0xFC == 1 || field_0xFC == 2) {
        field_0xFC = 3;
        field_0xF8 = 0;
    }
    if (field_0x100 != 0) {
        delete field_0x100;
        field_0x100 = 0;
    }
}

bool BirdBase::fn_801B6244() {
    return true;
}

bool BirdBase::fn_801B622C() {
    return true;
}

float BirdBase::fn_801B6224() {
    return m_model->fn_802C8F98();
}

void BirdBase::fn_801B6208(const Unk801A35ACParameters *parameters) {
    m_model->fn_802C8F14(parameters);
}

void BirdBase::fn_802CB3F4(float dt) {
    field_0x9C.Set(7);
    if (field_0x104.IsAttached() && field_0x100 == 0) {
        field_0x100 = new AirWingCamera(&m_position, &field_0x104);
    }

    switch (field_0xF8) {
    case 0:
        field_0x9C.Reset(8);
        field_0xF0 = m_params->field_0x0C;
        if (field_0x104.AttachNearest(m_position)) {
            m_model->fn_802C9044(1);
            field_0x9C.Set(5);
            field_0xF8++;
        }
        break;
    case 1: {
        field_0x104.AttachAtPosition(&m_position);
        Fn8040Vector3 point;
        field_0x104.GetPose(&point, 0, 0);
        if (fn_8040D1B4(&m_position, &point) < m_params->field_0x34 && field_0x100 != 0) {
            field_0xF8++;
        }
        break;
    }
    case 2:
        fn_802CA378();
        field_0x9C.Set(3);
        field_0x9C.Set(4);
        field_0x9C.Reset(5);
        field_0xFC = 2;
        field_0xF8 = 0;
        break;
    }
}

void BirdBase::fn_802CB210(float dt) {
    if (field_0x9C.Test(2)) {
        field_0xEC += dt * (m_params->field_0x10 - m_params->field_0x0C) / m_params->field_0x14;
    } else {
        field_0xEC += dt * (m_params->field_0x0C - m_params->field_0x10) / m_params->field_0x18;
    }
    field_0xEC = fn_80070460(field_0xEC, m_params->field_0x0C, m_params->field_0x10);
    field_0xF0 = m_params->field_0x1C;

    if (field_0x9C.Test(1) || field_0x9C.Test(2)) {
        field_0x9C.Reset(5);
        field_0x11C = 0.0f;
    } else if (m_params->field_0x58 >= 0.0f) {
        Fn8040Vector3 point;
        field_0x104.GetPose(&point, 0, 0);
        if (fn_8040D1B4(&m_position, &point) < m_params->field_0x34) {
            field_0x9C.Reset(5);
        } else {
            field_0x11C += dt;
            if (field_0x11C >= m_params->field_0x58) {
                field_0x11C = m_params->field_0x58;
                field_0x9C.Set(5);
            }
        }
    }

    if (fn_801B64F8() <= 0.0f) {
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x205B, &m_position, 0, 1);
        fn_801B6030(0);
        field_0xFC = 4;
        field_0xF8 = 0;
    }
}

void BirdBase::fn_802CB190(float dt) {
    switch (field_0xF8) {
    case 0:
        field_0x9C.Reset(0xA);
        field_0x9C.Set(8);
        field_0x9C.Reset(5);
        field_0xF8++;
        break;
    case 1:
        break;
    }
    field_0xEC = m_params->field_0x0C;
}

void BirdBase::fn_802CAD5C() {}

void BirdBase::fn_802CAD60() {
    field_0x10C = fn_801C08F0(GetSelf(), boost::bind(&BirdBase::fn_802CAB54, this, _1),
                              boost::bind(&BirdBase::fn_802CAAF8, this, _1));
}

void BirdBase::fn_802CAC14(float damage, const Fn8040Vector3 *position,
                           const Fn8040Vector3 *direction) {
    int vibration = -1;

    if (damage >= 1.0f) {
        /* position must be non-null (unchecked, inferred precondition): fn_801D2AFC takes it by
         * reference. */
        fn_801D2AFC(0, *position, direction, 0x17, 0);
        if (field_0x118 <= 0.0f) {
            m_model->fn_802C9044(3);
            fn_801B6510(-std::floor(damage));
            field_0x118 = m_params->field_0x54;
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x205A, &m_position, 0, 1);
            vibration = 4;
        }
    } else if (damage >= 0.3f) {
        vibration = 1;
    }

    if (vibration != -1 && !fn_801B67C4().expired()) {
        fn_8034DF48(vibration, fn_801B67C4().lock()->field_0x54);
    }
}

void BirdBase::fn_802CAB54(AttackCallbackParam &param) {
    float speed = fn_8040CF50(field_0x18);
    float damage = 0.0f;
    damage = speed / m_params->field_0x40;
    damage = fn_800704AC(damage, m_params->field_0x44);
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

void BirdBase::fn_802CAAF8(AttackCallbackParam &param) {
    float damage = 1.0f;

    switch (param.field_0x54) {
    case 2:
        damage = 1.0f;
        break;
    case 1:
        damage = m_params->field_0x50;
        break;
    }
    /* The payload is the hit normal that fn_801B6348 passes. */
    const Fn8040Vector3 *normal = static_cast<const Fn8040Vector3 *>(param.field_0x58);
    if (normal != 0) {
        fn_802CA9F8(damage, &param.field_0x18, normal);
    }
}

void BirdBase::fn_802CA9F8(float damage, const Fn8040Vector3 *position,
                           const Fn8040Vector3 *normal) {
    /* The part of the flight direction along the hit normal. */
    Fn8040Vector3 intoSurface;
    fn_8040F990(&intoSurface, 0, fn_8040CEE8(field_0x18), *normal);
    if (fn_8040CF2C(intoSurface) < 0.1f) {
        return;
    }

    float speed = fn_8040CF50(field_0x18);
    float ratio = 0.0f;
    ratio = speed / m_params->field_0x48;
    float speedFactor = fn_800704AC(ratio, m_params->field_0x4C);

    float facing = -Dot(intoSurface, *normal);
    float scaled = speedFactor * damage;
    if (facing <= 0.0f) {
        scaled = 0.0f;
    } else {
        scaled *= facing;
    }
    fn_802CAC14(scaled, position, normal);
}

void BirdBase::fn_802CA990(AttackCallbackParam &param) {
    fn_802CAC14(param.field_0x50, &param.field_0x18, &param.field_0x24);
    if (fn_801B64F8() <= 0.0f) {
        param.field_0x54 = 3;
    } else {
        param.field_0x54 = 1;
    }
}

void BirdBase::fn_802CA898(float dt) {
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = fn_8040D044(forward, m_rotation.z);
    forward = fn_8040D118(forward, m_rotation.x);
    forward = fn_8040D0AC(forward, m_rotation.y);
    AddVector(&field_0x24, forward * field_0xEC);
    fn_804103E8(&m_position, &field_0x18, &field_0x24, m_params->field_0x08, dt);
    if (field_0x9C.Test(4)) {
        fn_802CA2C0();
    }
}

void BirdBase::fn_802CA594(float dt) {
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = fn_8040D044(forward, field_0xB0.z);
    forward = fn_8040D118(forward, field_0xB0.x);
    forward = fn_8040D0AC(forward, field_0xB0.y);
    AddVector(&field_0xD4, forward * field_0xEC);

    if (field_0x104.IsAttached()) {
        float speed = 1.0f;
        if (fn_801B6684()) {
            speed = fn_8040CF50(field_0xC8);
        }
        fn_804103E8(&field_0xBC, &field_0xC8, &field_0xD4, m_params->field_0x08, dt);
        if (speed >= 0.0f) {
            field_0xC8 = fn_8040CEE8(field_0xC8) * speed;
        }

        if (field_0x9C.Test(4)) {
            if (field_0xBC.x < -m_params->field_0x38) {
                field_0xBC.x = -m_params->field_0x38;
            } else if (field_0xBC.x > m_params->field_0x38) {
                field_0xBC.x = m_params->field_0x38;
            }
            if (field_0xBC.y < -m_params->field_0x38) {
                field_0xBC.y = -m_params->field_0x38;
            } else if (field_0xBC.y > m_params->field_0x38) {
                field_0xBC.y = m_params->field_0x38;
            }
        }

        bool attached = field_0x104.Advance(-field_0xBC.z * m_params->field_0x3C);
        Fn8040Vector3 point;
        Fn8040Vector3 pathForward;
        Fn8040Vector3 pathUp;
        field_0x104.GetPose(&point, &pathForward, &pathUp);
        UnkRotation3 pathRotation = fn_8040F364(pathForward, pathUp);
        Fn8040Vector3 offset(field_0xBC.x, field_0xBC.y, 0.0f);
        offset = fn_8040D044(offset, pathRotation.z);
        offset = fn_8040D118(offset, pathRotation.x);
        offset = fn_8040D0AC(offset, pathRotation.y);
        field_0xBC.z = 0.0f;
        m_position = point + offset;
        if (!attached) {
            fn_801B6030(0);
            return;
        }
        if (!fn_8000A950(dt)) {
            field_0x18 = (m_position - field_0xA4) * (1.0f / dt);
        }
    }
}

Fn8040Matrix34 BirdBase::fn_802CA4C0() {
    field_0x104.AttachAtPosition(&m_position);
    Fn8040Vector3 point;
    Fn8040Vector3 forward;
    Fn8040Vector3 up;
    field_0x104.GetPose(&point, &forward, &up);
    UnkRotation3 rotation = fn_8040F364(forward, up);
    Fn8040Matrix34 frame = lbl_805E0720;
    fn_8040B848(&frame, rotation.y);
    fn_8040B884(&frame, rotation.x);
    fn_8040B80C(&frame, rotation.z);
    return fn_8040BEF8(&frame);
}

void BirdBase::fn_802CA378() {
    field_0x9C.Set(0xA);
    Fn8040Matrix34 toPath(fn_802CA4C0());
    Fn8040Vector3 point;
    field_0x104.GetPose(&point, 0, 0);
    field_0xBC = m_position - point;
    field_0xBC = fn_8040B67C(toPath, field_0xBC);
    field_0xC8 = fn_8040B67C(toPath, field_0x18);
    fn_8040B848(&toPath, m_rotation.y);
    fn_8040B884(&toPath, m_rotation.x);
    fn_8040B80C(&toPath, m_rotation.z);
    field_0xB0 = fn_8040F364(toPath * Fn8040Vector3(0.0f, 0.0f, -1.0f),
                             toPath * Fn8040Vector3(0.0f, 1.0f, 0.0f));
}

void BirdBase::fn_802CA2C0() {
    Fn8040Vector3 point;
    field_0x104.GetPose(&point, 0, 0);
    Fn8040Vector3 offset;
    offset = m_position - point;
    if (fn_8040CF50(offset) > m_params->field_0x38) {
        m_position = fn_8040CEE8(offset) * m_params->field_0x38 + point;
    }
}

void BirdBase::fn_802CA11C(float dt) {
    if (field_0x9C.Test(0xA)) {
        Fn8040Vector3 toward(-field_0xBC.x, -field_0xBC.y, 0.0f);
        toward = fn_8040CEE8(toward) * field_0xF0;
        AddVector(&field_0xD4, toward);
        if (fn_8040CF2C(field_0xD4) > m_params->field_0x0C * m_params->field_0x0C) {
            field_0xD4 = fn_8040CEE8(field_0xD4) * m_params->field_0x0C;
        }
    } else {
        field_0x104.AttachAtPosition(&m_position);
        Fn8040Vector3 point;
        field_0x104.GetPose(&point, 0, 0);
        Fn8040Vector3 toward;
        toward = point - m_position;
        toward = fn_8040CEE8(toward) * field_0xF0;
        AddVector(&field_0x24, toward);
        if (fn_8040CF2C(field_0x24) > m_params->field_0x0C * m_params->field_0x0C) {
            field_0x24 = fn_8040CEE8(field_0x24) * m_params->field_0x0C;
        }
    }
}

void BirdBase::fn_802C98F4(float dt) {
    if (field_0x9C.Test(0xA)) {
        Fn8040Vector3 forward;
        Fn8040Vector3 up;
        field_0x104.GetPose(0, &forward, &up);
        UnkRotation3 pathRotation = fn_8040F364(forward, up);
        Fn8040Matrix34 frame = lbl_805E0720;
        fn_8040B848(&frame, pathRotation.y);
        fn_8040B884(&frame, pathRotation.x);
        fn_8040B80C(&frame, pathRotation.z);

        if (field_0x9C.Test(1)) {
            if (!fn_8000A950(field_0xE0.x)) {
                field_0xB0.y += dt * (-field_0xE0.x * m_params->field_0x24);
            }
            if (!fn_8000A950(field_0xE0.z)) {
                field_0xB0.x += dt * (field_0xE0.z * m_params->field_0x20);
            }
        }

        if (field_0x9C.Test(7)) {
            UnkRotation3 level(0.0f, 0.0f, 0.0f);
            fn_8040E970(&level);
            Fn8040Vector3 heading(0.0f, 0.0f, -1.0f);
            heading = fn_8040D118(heading, field_0xB0.x);
            heading = fn_8040D0AC(heading, field_0xB0.y);
            float angle = fn_80015D68(Dot(heading, Fn8040Vector3(0.0f, 0.0f, -1.0f)));
            float t = DegreesToRadians(m_params->field_0x30) / angle;
            if (t > 0.5f) {
                t = 0.5f;
            }
            field_0xB0 = fn_8040F16C(&field_0xB0, &level, 2, t);
        }

        if (field_0x9C.Test(6)) {
            float yLimit = fn_8000AB90(m_params->field_0x2C);
            float xLimit = fn_8000AB90(m_params->field_0x28);
            Fn8040Vector2 unused(0.0f, 0.0f);
            fn_8040E988(&unused);
            if (field_0xB0.x > xLimit) {
                field_0xB0.x = xLimit;
            } else if (field_0xB0.x < -xLimit) {
                field_0xB0.x = -xLimit;
            }
            if (field_0xB0.y > yLimit) {
                field_0xB0.y = yLimit;
            } else if (field_0xB0.y < -yLimit) {
                field_0xB0.y = -yLimit;
            }
        }

        fn_8040B848(&frame, field_0xB0.y);
        fn_8040B884(&frame, field_0xB0.x);
        fn_8040B80C(&frame, field_0xB0.z);
        m_rotation = fn_8040F364(frame * Fn8040Vector3(0.0f, 0.0f, -1.0f),
                                 frame * Fn8040Vector3(0.0f, 1.0f, 0.0f));
    } else if (field_0x104.IsAttached()) {
        Fn8040Vector3 forward;
        Fn8040Vector3 up;
        field_0x104.GetPose(0, &forward, &up);
        UnkRotation3 pathRotation = fn_8040F364(forward, up);
        Fn8040Matrix34 frame = lbl_805E0720;
        fn_8040B848(&frame, pathRotation.y);
        fn_8040B884(&frame, pathRotation.x);
        fn_8040B80C(&frame, pathRotation.z);

        Fn8040Matrix34 local(fn_8040BEF8(&frame));
        fn_8040B848(&local, m_rotation.y);
        fn_8040B884(&local, m_rotation.x);
        fn_8040B80C(&local, m_rotation.z);
        UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
        rotation = fn_8040F364(local * Fn8040Vector3(0.0f, 0.0f, -1.0f),
                               local * Fn8040Vector3(0.0f, 1.0f, 0.0f));

        if (field_0x9C.Test(1)) {
            Fn8040Vector2 turn(0.0f, 0.0f);
            fn_8040E988(&turn);
            if (!fn_8000A950(field_0xE0.x)) {
                turn.y = dt * (-field_0xE0.x * m_params->field_0x24);
            }
            if (!fn_8000A950(field_0xE0.z)) {
                turn.x = dt * (field_0xE0.z * m_params->field_0x20);
            }
            if (0.0f != turn.x) {
                fn_8040B884(&local, turn.x);
            }
            if (0.0f != turn.y) {
                fn_8040B848(&local, turn.y);
            }
            rotation = fn_8040F364(local * Fn8040Vector3(0.0f, 0.0f, -1.0f),
                                   local * Fn8040Vector3(0.0f, 1.0f, 0.0f));
        }

        if (field_0x9C.Test(7)) {
            UnkRotation3 level(0.0f, 0.0f, 0.0f);
            fn_8040E970(&level);
            Fn8040Vector3 heading(fn_8040B67C(local, Fn8040Vector3(0.0f, 0.0f, -1.0f)));
            float angle = fn_80015D68(Dot(heading, Fn8040Vector3(0.0f, 0.0f, -1.0f)));
            float t = DegreesToRadians(m_params->field_0x30) / angle;
            if (t > 0.5f) {
                t = 0.5f;
            }
            rotation = fn_8040F16C(&rotation, &level, 2, t);
            fn_8040B6F8(&local);
            fn_8040B848(&local, rotation.y);
            fn_8040B884(&local, rotation.x);
            fn_8040B80C(&local, rotation.z);
        }

        if (field_0x9C.Test(6)) {
            float yLimit = fn_8000AB90(m_params->field_0x2C);
            float xLimit = fn_8000AB90(m_params->field_0x28);
            Fn8040Vector2 correction(0.0f, 0.0f);
            fn_8040E988(&correction);
            if (rotation.x > xLimit) {
                correction.x = -(rotation.x - xLimit);
            } else if (rotation.x < -xLimit) {
                correction.x = -(rotation.x + xLimit);
            }
            if (rotation.y > yLimit) {
                correction.y = -(rotation.y - yLimit);
            } else if (rotation.y < -yLimit) {
                correction.y = -(rotation.y + yLimit);
            }
            if (0.0f != correction.x) {
                fn_8040B884(&local, correction.x);
            }
            if (0.0f != correction.y) {
                fn_8040B848(&local, correction.y);
            }
        }

        Fn8040Matrix34 world(fn_8001E044(frame, local));
        m_rotation = fn_8040F364(world * Fn8040Vector3(0.0f, 0.0f, -1.0f),
                                 world * Fn8040Vector3(0.0f, 1.0f, 0.0f));
    }
}

void BirdBase::fn_802C977C() {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    boost::shared_ptr<CharaColliBase> probe = field_0x108.fn_801B4D84();

    field_0x9C.Reset(9);
    if (probe) {
        CollisionResultList *hits = probe->GetHits();
        if (hits != 0) {
            for (UnkProbeIterator_80027374 iterator = hits->fn_8001EE04();
                 iterator != hits->fn_8001EDEC(); fn_80027374(&iterator, 0)) {
                boost::weak_ptr<CharaColliBase> target = fn_800587A0(&iterator.node->target);
                boost::shared_ptr<CharInfo> charInfo = fn_800C4568(world, target).lock();
                if (charInfo) {
                    /* Character type 0x74 (meaning unknown) blocks the steering input. */
                    switch (charInfo->GetField0x50()) {
                    case 0x74:
                        field_0x9C.Set(9);
                        break;
                    }
                }
            }
        }
    }
}

} // namespace BirdBase
} // namespace Vehicle
