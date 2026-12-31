/* Vehicle::BirdBase::AirBolt (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Vehicle/AirBolt.h"
#include "Game/Vehicle/AirBoltModel.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Vehicle/VehicleEffect.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Weapon/WeaponAirBolt.h"
#include "Game/Resource/ResourceRequest.h"

const char *Vehicle::BirdBase::AirBolt::s_name = "AirBolt";

/* The parameters of this bird type (layout in BirdBase.h; name inferred). */
static Vehicle::BirdBase::BirdBaseParams s_params = {
    MetersToUnits(1.5f),
    MetersToUnits(1.4f),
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

namespace Vehicle {
namespace BirdBase {

AirBolt::AirBolt(Kind::Id kind) : BirdBase(kind, &s_params) {}

AirBolt::~AirBolt() {
    Cleanup();
    DeleteModel();
    ReleaseWeapon();
}

void AirBolt::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (m_model) {
        Matrix34 *matrix = m_model->GetFrameMatrix(0);
        if (position) {
            *position = GetTranslation(matrix);
        }
        if (rotation) {
            Vector3 up(matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f)));
            Vector3 forward(matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f)));
            *rotation = ForwardUpToRotation(&forward, &up, ROTATE_ORDER_ZXY);
        }
    }
}

void AirBolt::OnStart() {
    SetMaxHealth(20.0f);
    SetHealth(20.0f);
    CreateModel();
    SetupAttack();
    m_flags.Clear();
    m_forwardAccel = 0.0f;

    ResourceManager *resources = ResourceManager::Instance();
    void *collision = resources->GetData(RESOURCE_VEHICLE, VehicleFile::VH_COL_AIRWING1_CCL);

    CreateRideColli(collision);
    CreateHitColli(resources->GetData(RESOURCE_VEHICLE, VehicleFile::VH_COL_AIRWING2_CCL));
}

void AirBolt::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_CONTROL_VEHICLE:
        switch (static_cast<ControlVehicleCommand *>(command)->m_control) {
        case ControlVehicleCommand::CONTROL_ATTACK_PRESSED:
            m_weaponFlags.Set(FLAG_FIRE);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ATTACK_RELEASED:
            m_weaponFlags.Reset(FLAG_FIRE);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
        break;
    }
    BirdBase::OnCommand(command);
}

void AirBolt::Update(float dt) {
    BirdBase::Update(dt);
    UpdateWeapon(dt);
}

void AirBolt::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    BirdBase::StartDriving(character);
    CreateWeapon();
    ReleaseRideColli();
    ReleaseHitColli();
}

void AirBolt::StopDriving() {
    BirdBase::StopDriving();
    ReleaseWeapon();
}

bool AirBolt::HasWeapon() {
    return true;
}

void AirBolt::CreateModel() {
    if (m_model) {
        DeleteModel();
    }
    m_model = new AirBoltModel(this);
    m_model->ChangeState(BirdModelBase::STATE_IDLE);
    if (m_vehicleEffect) {
        static_cast<Effect *>(m_vehicleEffect)->SetMatrix(m_model->GetFrameMatrix(0));
    }
}

void AirBolt::UpdateWeapon(float dt) {
    if (m_weapon) {
        switch (m_weaponState) {
        case WEAPON_IDLE:
            if (m_cooldown > 0.0f) {
                m_cooldown -= dt;
                if (m_cooldown <= 0.0f) {
                    m_cooldown = 0.0f;
                }
            } else if (m_weaponFlags.Test(FLAG_FIRE)) {
                m_weapon->EnableLockon();
                m_weaponState++;
            }
            break;
        case WEAPON_LOCKING:
            if (!m_weaponFlags.Test(FLAG_FIRE)) {
                m_weapon->DisableLockon();
                m_cooldown = m_weapon->StartFire();
                m_weaponState++;
            }
            break;
        case WEAPON_FIRING:
            if (m_weapon->GetTargetCount() <= 0) {
                m_weaponState = WEAPON_DONE;
            }
            break;
        case WEAPON_DONE:
            m_weaponState = WEAPON_IDLE;
            break;
        }
        if (m_weapon->GetFiredCount() > 0 && !GetDriver().expired()) {
            Vibration::Start(2, GetDriver().lock()->GetUserID());
        }
        UpdateWeaponMatrices();
        m_weapon->Update(dt);
    }
}

void AirBolt::UpdateWeaponMatrices() {
    Angle3 rotation;

    GetTransform(0, &rotation);

    Vector3 position(GetTranslation(m_model->GetFrameMatrix(0)));

    m_weaponMatrices[6] =
        GetRotatedMatrix(Matrix34::Translation(position), &rotation, ROTATE_ORDER_ZXY);
    m_weaponMatrices[6].RotateY(DegreesToRadians(180.0f));
    if (m_weapon && m_weapon->GetTargetCount() <= 0) {
        for (int i = 0; i < 6; ++i) {
            m_weaponMatrices[i] = m_weaponMatrices[6];
        }
    } else {
        for (int i = 0; i < 6; ++i) {
            m_weaponMatrices[i] = *m_model->GetFrameMatrix(i + 1);
        }
    }
}

void AirBolt::CreateWeapon() {
    m_weapon = Weapon::AirBolt::AirBolt::Create(GetShotOwner(), m_weaponMatrices);
    m_weaponState = WEAPON_IDLE;
    m_cooldown = 0.0f;
}

void AirBolt::ReleaseWeapon() {
    if (m_weapon) {
        m_weapon.reset();
    }
}

void AirBolt::Initialize() {
    printf("%s::Initialize\n", s_name);
    SetAvailable(Kind::AirBolt);
    AirBoltModel::LoadResources();
    RequestResourceByIndex(VehicleFile::VH_COL_AIRWING1_CCL, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::VH_COL_AIRWING2_CCL, REQUEST_FILE);
}

void AirBolt::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *AirBolt::Create(Kind::Id kind) {
    return new AirBolt(kind);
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

/* name inferred */
const Vehicle::Description g_airBoltDescription = {
    Vehicle::BirdBase::AirBolt::s_name,
    Vehicle::BirdBase::AirBolt::Create,
};
