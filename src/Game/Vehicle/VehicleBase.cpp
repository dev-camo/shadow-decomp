/* Vehicle::TVehicleBase, the base class of the vehicles, with its implementation object
 * Vehicle::VehicleBaseImpl and Vehicle::VehicleTask, the task that runs a vehicle (class names from
 * RTTI and from the type name of the boost::bind object in VehicleBaseImpl's constructor). The file
 * name is inferred from TVehicleBase, without its T (see VehicleCar.cpp). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The names of the
 * functions and members are inferred. */
#include "Game/Vehicle/VehicleBase.h"

#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MinMax.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/VehicleCharaColliMove.h"
#include "Game/Vehicle/VehicleEffect.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Vehicle/VehicleTask.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* The seconds without a driver after which VehicleTask::Update lets a vehicle blink and after which
 * it removes the vehicle (names inferred). Both are writable small data, so the original declares
 * them as variables, not constants; no other file refers to them. */
static float s_blinkTime = 25.0f;
static float s_idleTimeLimit = 30.0f;

namespace Vehicle {

/* The object behind TVehicleBase's m_impl. The constructor leaves m_vehicle and m_idleTime unset.
 * TVehicleBase::Start stores the vehicle. VehicleTask::Update reads the time only when the vehicle
 * has FLAG_WAS_DRIVEN and no driver, so the time must be cleared before such an update runs:
 * TVehicleBase::StopDriving sets the flag and then clears the time in the same call, and any other
 * code that sets the flag has to clear the time as well. */
class VehicleBaseImpl {
  public:
    explicit VehicleBaseImpl(Kind::Id kind);
    ~VehicleBaseImpl();

    /* The functions of the same names in TVehicleBase call these. The Create functions pass the
     * vehicle's m_self on as the owner of the collision object. */
    void ReleaseHitColli();
    void CreateHitColli(TVehicleBase *vehicle, void *resource);
    void ReleaseRideColli();
    void CreateRideColli(TVehicleBase *vehicle, void *resource);
    /* The command unit's handler: passes the command to the vehicle's OnCommand. */
    void OnCommand(CharCommand &command);
    void SetRideColli(boost::shared_ptr<CharaColliBase> colli);
    boost::shared_ptr<CharaColliBase> GetRideColli();
    void SetHitColli(boost::shared_ptr<CharaColliBase> colli);
    boost::shared_ptr<CharaColliBase> GetHitColli();
    /* Passes the command to SendCommand with the command unit. */
    void ReceiveCommand(CharCommand *command);
    /* Stores the vehicle (name inferred).
     * Matching workaround: an inline member. TVehicleBase::Start (USA (GUPE8P) 0x801B6958) calls
     * the scoped pointer's operator-> out of line where it stores the vehicle (the copy at
     * 0x801B69B8, right after it), which this compiler does only for the object of an inline call
     * that is a whole statement; a plain member store expands operator-> in place (Start then has
     * 0x5C bytes instead of 0x60). The direct forms through operator->, get(), operator* and a
     * named operator->() result all give 0x5C and no out-of-line copy. CharInfo::SetFrameTime is an
     * inline setter of the same kind. Revisit if the original setter is identified. */
    void SetVehicle(TVehicleBase *vehicle) {
        m_vehicle = vehicle;
    }

    /* 0x00 */ Kind::Id m_kind;
    /* 0x04 */ float m_maxHealth;
    /* 0x08 */ float m_health;
    /* 0x0C */ TVehicleBase *m_vehicle;
    /* 0x10 */ boost::shared_ptr<CharaColliBase> m_rideColli;
    /* 0x18 */ boost::shared_ptr<CharaColliBase> m_hitColli;
    /* 0x20 */ boost::shared_ptr<CharCommandUnit> m_unit;
    /* 0x28 */ float m_idleTime;
};
CHECK_SIZEOF(Vehicle::VehicleBaseImpl, 0x2C);

/* The command unit is dereferenced right after its allocation, which must succeed. Its handler
 * holds this object's raw pointer, so the unit must not dispatch a command after this object is
 * destroyed (copies of m_unit included), and TVehicleBase::Start must have stored the vehicle
 * before the first dispatch (see OnCommand). */
VehicleBaseImpl::VehicleBaseImpl(Kind::Id kind) : m_kind(kind), m_maxHealth(0.0f), m_health(0.0f) {
    m_unit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_unit->m_handler = CharCommandHandler(boost::bind(&VehicleBaseImpl::OnCommand, this, _1));
}

VehicleBaseImpl::~VehicleBaseImpl() {}

void VehicleBaseImpl::ReceiveCommand(CharCommand *command) {
    SendCommand(m_unit, command);
}

boost::shared_ptr<CharaColliBase> VehicleBaseImpl::GetHitColli() {
    return m_hitColli;
}

void VehicleBaseImpl::SetHitColli(boost::shared_ptr<CharaColliBase> colli) {
    m_hitColli = colli;
}

boost::shared_ptr<CharaColliBase> VehicleBaseImpl::GetRideColli() {
    return m_rideColli;
}

void VehicleBaseImpl::SetRideColli(boost::shared_ptr<CharaColliBase> colli) {
    m_rideColli = colli;
}

/* m_vehicle is read unchecked: TVehicleBase::Start must have stored it before the command unit
 * dispatches a command (VehicleTask's constructor calls Start). */
void VehicleBaseImpl::OnCommand(CharCommand &command) {
    m_vehicle->OnCommand(&command);
}

/* vehicle must be live; resource is passed on unchecked. */
void VehicleBaseImpl::CreateRideColli(TVehicleBase *vehicle, void *resource) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    m_rideColli = manager->Create(vehicle->m_self, resource, CULLING_GROUP_PLAYER, 0);
}

void VehicleBaseImpl::ReleaseRideColli() {
    if (m_rideColli) {
        CharaColliManagerSingleton::Instance()->Release(&m_rideColli);
    }
}

void VehicleBaseImpl::CreateHitColli(TVehicleBase *vehicle, void *resource) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    m_hitColli = manager->Create(vehicle->m_self, resource, CULLING_GROUP_TRIGGER, 0);
}

void VehicleBaseImpl::ReleaseHitColli() {
    if (m_hitColli) {
        CharaColliManagerSingleton::Instance()->Release(&m_hitColli);
    }
}

/* The VehicleBaseImpl allocation is not checked: every function in this file that goes through
 * m_impl dereferences it. */
TVehicleBase::TVehicleBase(Kind::Id kind)
    : CharInfo(ID_VEHICLE), m_impl(new VehicleBaseImpl(kind)) {
    m_category = CATEGORY_VEHICLE;
    m_vehicleEffect = 0;
    m_task = 0;
    m_colliMove = 0;
    m_rotateOrder = ROTATE_ORDER_ZXY;
}

TVehicleBase::~TVehicleBase() {}

void TVehicleBase::ReceiveCommand(CharCommand *command) {
    m_impl->ReceiveCommand(command);
}

bool TVehicleBase::IsPlayerOrNpc() {
    if (m_driver.expired()) {
        return false;
    }
    return m_driver.lock()->IsPlayerOrNpc();
}

bool TVehicleBase::CanGetItem() {
    if (m_driver.expired()) {
        return false;
    }
    return m_driver.lock()->CanGetItem();
}

bool TVehicleBase::IsPlayerOrNpcCharacter() {
    return false;
}

bool TVehicleBase::IsPlayerCharacter() {
    return false;
}

bool TVehicleBase::IsPlayer() {
    if (m_driver.expired()) {
        return false;
    }
    return m_driver.lock()->IsPlayer();
}

void TVehicleBase::Start(const boost::weak_ptr<TVehicleBase> &self) {
    m_vehicleFlags.Clear();
    m_self = self;
    m_impl->SetVehicle(this);
    OnStart();
}

/* m_task must not be null: VehicleTask's constructor stores it and its destructor clears it. */
void TVehicleBase::Finish() {
    m_task->Finish();
}

Kind::Id TVehicleBase::GetKind() {
    return m_impl->m_kind;
}

/* command must be non-null. */
void TVehicleBase::ForwardCommandToDriver(CharCommand *command) {
    switch (command->m_type) {
    case Player::PlayerCommand::TYPE_CANCEL_BEHAVIOR:
    case Player::PlayerCommand::TYPE_LAUNCH:
    case Player::PlayerCommand::TYPE_START_EXTERNAL_CONTROL:
    case Player::PlayerCommand::TYPE_END_EXTERNAL_CONTROL:
    case Player::PlayerCommand::TYPE_STREAM:
    case CharCommand::TYPE_RIDE:
    case CharCommand::TYPE_LEAVE:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }

    if ((command->m_flags & CharCommand::FLAG_RECEIVED) == 0 && !m_driver.expired()) {
        m_driver.lock()->ExecuteCommand(command);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
    }
}

bool TVehicleBase::SetDriver(const boost::weak_ptr<CharInfo> &character) {
    if (m_driver.expired()) {
        m_driver = character;
        m_shotOwner.reset();
        if (!m_driver.expired()) {
            SetFrameTime(m_driver.lock()->GetFrameTime());
        }
        return true;
    }
    return false;
}

const boost::weak_ptr<CharInfo> &TVehicleBase::GetDriver() const {
    return m_driver;
}

void TVehicleBase::ReleaseDriver(const boost::weak_ptr<CharInfo> &character) {
    if (m_driver.lock() == character.lock()) {
        m_driver.reset();
        m_shotOwner.reset();
        m_frameTime = &g_gameState.frameTime.character;
    }
}

void TVehicleBase::SetShotOwner(const boost::weak_ptr<CharInfo> &owner) {
    m_shotOwner = owner;
}

const boost::weak_ptr<CharInfo> &TVehicleBase::GetShotOwner() const {
    return m_shotOwner;
}

void TVehicleBase::SetInputIgnored(bool ignored) {
    if (ignored) {
        m_vehicleFlags.Set(FLAG_IGNORE_INPUT);
    } else {
        m_vehicleFlags.Reset(FLAG_IGNORE_INPUT);
    }
}

bool TVehicleBase::IsInputIgnored() {
    return m_vehicleFlags.Test(FLAG_IGNORE_INPUT);
}

void TVehicleBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_position = *position;
    m_rotation = *rotation;
}

void TVehicleBase::GetTransform(Vector3 *position, Angle3 *rotation) const {
    if (position) {
        *position = m_position;
    }
    if (rotation) {
        *rotation = m_rotation;
    }
}

void TVehicleBase::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (position) {
        *position = m_position;
    }
    if (rotation) {
        rotation->x = m_rotation.x;
        rotation->y = m_rotation.y;
        rotation->z = m_rotation.z;
    }
}

void TVehicleBase::SetMaxHealth(float maxHealth) {
    m_impl->m_maxHealth = maxHealth;
}

float TVehicleBase::GetMaxHealth() {
    return m_impl->m_maxHealth;
}

/* Clamp gets the bounds 0 and m_maxHealth unchecked. */
void TVehicleBase::AddHealth(float amount) {
    m_impl->m_health += amount;
    m_impl->m_health = Clamp(m_impl->m_health, 0.0f, m_impl->m_maxHealth);
}

void TVehicleBase::SetHealth(float health) {
    m_impl->m_health = health;
}

float TVehicleBase::GetHealth() {
    return m_impl->m_health;
}

void TVehicleBase::RestoreHealth() {
    m_impl->m_health = m_impl->m_maxHealth;
}

void TVehicleBase::CreateHitColli(void *resource) {
    m_impl->CreateHitColli(this, resource);
}

void TVehicleBase::SetHitColli(boost::shared_ptr<CharaColliBase> colli) {
    m_impl->SetHitColli(colli);
}

void TVehicleBase::ReleaseHitColli() {
    m_impl->ReleaseHitColli();
}

void TVehicleBase::CreateRideColli(void *resource) {
    m_impl->CreateRideColli(this, resource);
}

void TVehicleBase::SetRideColli(boost::shared_ptr<CharaColliBase> colli) {
    m_impl->SetRideColli(colli);
}

void TVehicleBase::ReleaseRideColli() {
    m_impl->ReleaseRideColli();
}

boost::shared_ptr<CharaColliBase> TVehicleBase::GetHitColli() const {
    return m_impl->GetHitColli();
}

boost::shared_ptr<CharaColliBase> TVehicleBase::GetRideColli() const {
    return m_impl->GetRideColli();
}

void TVehicleBase::OnStart() {}

void TVehicleBase::OnCollision(CollisionEventArgs &args) {}

void TVehicleBase::StartDriving(const boost::weak_ptr<CharInfo> &) {
    m_vehicleFlags.Set(FLAG_DRIVEN);
    m_vehicleFlags.Reset(FLAG_REMOVE_OUT_OF_RANGE);
    if (!m_driver.expired()) {
        SetUserID(m_driver.lock()->GetUserID());
    }
}

void TVehicleBase::StopDriving() {
    m_vehicleFlags.Reset(FLAG_DRIVEN);
    m_vehicleFlags.Set(FLAG_WAS_DRIVEN);
    m_vehicleFlags.Set(FLAG_REMOVE_OUT_OF_RANGE);
    m_impl->m_idleTime = 0.0f;
    SetUserID(-1);
}

bool TVehicleBase::HasWeapon() {
    return false;
}

bool TVehicleBase::UsesInputWithoutCamera() {
    return false;
}

bool TVehicleBase::IsMobile() {
    return true;
}

bool TVehicleBase::DisappearsWhenIdle() {
    return false;
}

bool TVehicleBase::ProvidesDriverMotionFrame() {
    return false;
}

float TVehicleBase::GetDriverMotionFrame() {
    return 0.0f;
}

void TVehicleBase::StartBlink() {}

void TVehicleBase::StopBlink() {}

bool TVehicleBase::IsBlinking() {
    return false;
}

void TVehicleBase::Hide() {}

void TVehicleBase::Show() {}

void TVehicleBase::SetMaterialParam(const MaterialParam *parameters) {}

void TVehicleBase::SetMoveCallback(const CharaColliMoveCallback &callback) {
    if (m_colliMove) {
        m_colliMove->SetCallback(callback);
    }
}

void TVehicleBase::SetMoveRecord(const CharaColliMoveRecord &record) {
    if (m_colliMove) {
        m_colliMove->SetRecord(record);
    }
}

void TVehicleBase::ClearMoveRecord() {
    if (m_colliMove) {
        m_colliMove->ClearRecord();
    }
}

CharaColliMoveRecord *TVehicleBase::GetMoveRecord() const {
    if (m_colliMove) {
        return m_colliMove->GetRecord();
    }
    return 0;
}

Vector3 TVehicleBase::GetVelocity() const {
    if (m_colliMove) {
        return m_colliMove->GetVelocity();
    }
    return g_zeroVector;
}

void TVehicleBase::MakeDriverJump(const Vector3 *direction) {
    boost::shared_ptr<CharInfo> character = m_driver.lock();

    if (character) {
        if (direction) {
            character->ReceiveCommand(new Player::StartJumpCommand(*direction, 4));
        } else {
            character->ReceiveCommand(new Player::StartJumpCommand(4));
        }
    }
}

void TVehicleBase::KillDriver() {
    boost::shared_ptr<CharInfo> character = m_driver.lock();

    if (character) {
        character->ReceiveCommand(new DeadCommand(4));
    }
}

/* Compares the squares of the distances. The camera manager must have unit 0, and unit 1 too while
 * two players play. */
bool TVehicleBase::IsOutOfCameraRange(float range) {
    Vector3 camera;

    camera = CameraManager::Instance()->GetEye(0);
    range *= range;
    if (DistanceSquared(camera, m_position) < range) {
        return false;
    }

    if (g_gameState.currentStage.isTwoPlayer) {
        camera = CameraManager::Instance()->GetEye(1);
        if (DistanceSquared(camera, m_position) < range) {
            return false;
        }
    }
    return true;
}

/* vehicle must hold a vehicle: the constructor and every member except RemoveWhenOutOfRange (which
 * tests it) and SetRemovalRange (which only stores the task's own float) dereference m_vehicle
 * unchecked. The Vehicle::Effect is kept by the task tree under this task, not here; when its
 * allocation fails, no effect task is made. field_0x34 is left unset. */
VehicleTask::VehicleTask(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle)
    : Task(parent), m_vehicle(vehicle), m_removalRange(-1.0f) {
    m_name = GetName(m_vehicle->GetKind());
    m_vehicle->m_task = this;
    new Effect(this, m_vehicle);
    m_vehicle->Start(boost::weak_ptr<TVehicleBase>(m_vehicle));
}

/* Clears the vehicle's pointer to this task and marks its CharaColliMove finished. */
VehicleTask::~VehicleTask() {
    m_vehicle->m_task = 0;
    if (m_vehicle->m_colliMove) {
        m_vehicle->m_colliMove->Finish();
    }
}

void VehicleTask::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_vehicle->SetTransform(position, rotation);
}

void VehicleTask::SetRemovalRange(float range) {
    m_removalRange = range;
}

void VehicleTask::RemoveWhenOutOfRange() {
    if (m_vehicle) {
        m_vehicle->m_vehicleFlags.Set(TVehicleBase::FLAG_REMOVE_OUT_OF_RANGE);
    }
}

/* Updates the vehicle with the time of its m_frameTime, which must be readable (see
 * TVehicleBase::SetDriver). Without a driver the task then finishes in two cases:
 * - the vehicle has FLAG_REMOVE_OUT_OF_RANGE, m_removalRange is positive and no camera is nearer;
 * - the vehicle has FLAG_WAS_DRIVEN, disappears when idle and has had no driver for
 *   s_idleTimeLimit. It blinks from s_blinkTime on.
 * With a driver and FLAG_WAS_DRIVEN the vehicle stops blinking, and its time without a driver is
 * 0. */
void VehicleTask::Update(float dt) {
    m_vehicle->Update(m_vehicle->GetFrameTime()->time);

    if (m_vehicle->m_vehicleFlags.Test(TVehicleBase::FLAG_REMOVE_OUT_OF_RANGE) &&
        m_vehicle->GetDriver().expired() && m_removalRange > 0.0f &&
        m_vehicle->IsOutOfCameraRange(m_removalRange)) {
        Finish();
        return;
    }

    if (m_vehicle->m_vehicleFlags.Test(TVehicleBase::FLAG_WAS_DRIVEN)) {
        if (m_vehicle->GetDriver().expired()) {
            if (m_vehicle->DisappearsWhenIdle()) {
                m_vehicle->m_impl->m_idleTime += dt;
                if (m_vehicle->m_impl->m_idleTime >= s_idleTimeLimit) {
                    Finish();
                } else if (m_vehicle->m_impl->m_idleTime >= s_blinkTime) {
                    if (!m_vehicle->IsBlinking()) {
                        m_vehicle->StartBlink();
                    }
                }
            }
        } else {
            if (m_vehicle->IsBlinking()) {
                m_vehicle->StopBlink();
            }
            m_vehicle->m_impl->m_idleTime = 0.0f;
        }
    }
}

Kind::Id VehicleTask::GetKind() {
    return m_vehicle->GetKind();
}

bool VehicleTask::HasDriver() {
    if (!m_vehicle->GetDriver().expired()) {
        return true;
    }
    return false;
}

bool VehicleTask::IsVehicleMobile() {
    return m_vehicle->IsMobile();
}

} // namespace Vehicle
