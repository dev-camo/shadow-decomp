/* Vehicle::BirdBase::AirBolt (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/AirBolt.h"
#include "Game/AirBoltModel.h"
#include "Game/AngleConversion.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/VehicleTask.h"
#include "Game/WeaponAirBolt.h"
#include "Game/fn_8006_resource_list.h"

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the dynamic startup initializers of
 * the first two float fields (15.0f and 14.0f) of lbl_80557F58. Plain float literals fold into
 * static .data without emitting the stfsu/stfs stores in __sinit_AirBolt_cpp (0x14 vs 0x28 bytes).
 * Revisit when the original startup initializer expression or type is recovered. */
static UnkBirdBaseParams_8053B5E8 lbl_80557F58 = {
    UnkStartupFloat_800E2570(15.0f).value,
    UnkStartupFloat_800E2570(14.0f).value,
    5.0f,
    500.0f,
    1900.0f,
    0.125f,
    2.0f,
    150.0f,
    1.0f,
    2.0f,
    30.0f,
    60.0f,
    1.0f,
    10.0f,
    130.0f,
    1.0f,
    100.0f,
    2.0f,
    200.0f,
    3.0f,
    2.0f,
    2.0f,
    1.0f,
};

const char *Vehicle::BirdBase::AirBolt::s_name = "AirBolt";

namespace Vehicle {
namespace BirdBase {

AirBolt::AirBolt(int type) : BirdBase(type, &lbl_80557F58) {}

AirBolt::~AirBolt() {
    fn_802CAD5C();
    DeleteModel();
    fn_802CC364();
}

void AirBolt::GetPosition(Fn8040Vector3 *position, UnkRotation3 *rotation) {
    if (m_model != 0) {
        Fn8040Matrix34 *matrix = m_model->fn_802C8FC4(0);
        if (position != 0) {
            *position = fn_8040FB08(matrix);
        }
        if (rotation != 0) {
            Fn8040Vector3 up(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 1.0f, 0.0f)));
            Fn8040Vector3 forward(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, -1.0f)));
            *rotation = fn_8040F5F4(&forward, &up, 2);
        }
    }
}

void AirBolt::fn_801B634C() {
    fn_801B6570(20.0f);
    fn_801B6504(20.0f);
    CreateModel();
    fn_802CAD60();
    field_0x9C.Clear();
    field_0xEC = 0.0f;

    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    void *collision = resources->GetData(RESOURCE_VEHICLE, 0x53);

    fn_801B641C(collision);
    fn_801B64B8(resources->GetData(RESOURCE_VEHICLE, 0x54));
}

void AirBolt::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 0x15: /* ControlVehicleCommand */
        switch (static_cast<ControlVehicleCommand *>(command)->m_control) {
        case 6:
            m_weaponFlags.Set(0);
            command->m_flags |= 2;
            break;
        case 7:
            m_weaponFlags.Reset(0);
            command->m_flags |= 2;
            break;
        }
        break;
    }
    BirdBase::OnCommand(command);
}

void AirBolt::Update(float dt) {
    BirdBase::Update(dt);
    fn_802CC588(dt);
}

void AirBolt::fn_801B62C4(const boost::weak_ptr<CharInfo> &character) {
    BirdBase::fn_801B62C4(character);
    fn_802CC400();
    fn_801B63B0();
    fn_801B644C();
}

void AirBolt::fn_801B6254() {
    BirdBase::fn_801B6254();
    fn_802CC364();
}

bool AirBolt::fn_801B624C() {
    return true;
}

void AirBolt::CreateModel() {
    if (m_model != 0) {
        DeleteModel();
    }
    m_model = new AirBoltModel(this);
    m_model->fn_802C9044(0);
    if (field_0x74 != 0) {
        fn_8034F250(field_0x74, m_model->fn_802C8FC4(0));
    }
}

void AirBolt::fn_802CC588(float dt) {
    if (m_weapon.get() != 0) {
        switch (m_weaponState) {
        case 0:
            if (m_cooldown > 0.0f) {
                m_cooldown -= dt;
                if (m_cooldown <= 0.0f) {
                    m_cooldown = 0.0f;
                }
            } else if (m_weaponFlags.Test(0)) {
                m_weapon->fn_8005FA68();
                m_weaponState++;
            }
            break;
        case 1:
            if (!m_weaponFlags.Test(0)) {
                m_weapon->fn_8005FA38();
                m_cooldown = m_weapon->fn_8005FA98();
                m_weaponState++;
            }
            break;
        case 2:
            if (m_weapon->fn_8005F9C8() <= 0) {
                m_weaponState = 100;
            }
            break;
        case 100:
            m_weaponState = 0;
            break;
        }
        if (m_weapon->fn_8005F9A0() > 0 && !fn_801B67C4().expired()) {
            fn_8034DF48(2, fn_801B67C4().lock()->field_0x54);
        }
        fn_802CC464();
        m_weapon->Update(dt);
    }
}

void AirBolt::fn_802CC464() {
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);

    fn_801B65DC(0, &rotation);

    Fn8040Vector3 position(fn_8040FB08(m_model->fn_802C8FC4(0)));

    m_weaponMatrices[6] = fn_8040FFBC(fn_8040B034(position), &rotation, 2);
    fn_8040B848(&m_weaponMatrices[6], DegreesToRadians(180.0f));
    if (m_weapon.get() != 0 && m_weapon->fn_8005F9C8() <= 0) {
        for (int i = 0; i < 6; ++i) {
            m_weaponMatrices[i] = m_weaponMatrices[6];
        }
    } else {
        for (int i = 0; i < 6; ++i) {
            m_weaponMatrices[i] = *m_model->fn_802C8FC4(i + 1);
        }
    }
}

void AirBolt::fn_802CC400() {
    m_weapon = Weapon::AirBolt::AirBolt::Create(fn_801B66EC(), m_weaponMatrices);
    m_weaponState = 0;
    m_cooldown = 0.0f;
}

void AirBolt::fn_802CC364() {
    if (m_weapon.get() != 0) {
        m_weapon.reset();
    }
}

void AirBolt::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_801B4850(9);
    fn_802C96A0();
    fn_8006B50C(0x53, 0);
    fn_8006B50C(0x54, 0);
}

void AirBolt::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *AirBolt::Create(int type) {
    return new AirBolt(type);
}

} // namespace BirdBase
} // namespace Vehicle

/* name inferred */
GadgetTypeInfo g_airBoltGadgetTypeInfo = {
    Vehicle::BirdBase::AirBolt::s_name,
    Vehicle::BirdBase::AirBolt::Initialize,
    Vehicle::BirdBase::AirBolt::Finalize,
    0,
    0,
    0x80,
    0x4E,
    4,
    0,
    0,
    0,
};

Vehicle::VehicleTypeInfo lbl_805EC0E4 = {
    Vehicle::BirdBase::AirBolt::s_name,
    Vehicle::BirdBase::AirBolt::Create,
};
