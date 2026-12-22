/* Vehicle::TVehicleBase, the base class of the vehicles, with its implementation object
 * Vehicle::VehicleBaseImpl and Vehicle::VehicleTask, the task that runs a vehicle (class names
 * from RTTI and from the type name of the boost::bind object in VehicleBaseImpl's constructor;
 * the original file name is unknown and this unit is named after TVehicleBase). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). Member names are
 * placeholders or inferred from behaviour. */
#include "Game/TVehicleBase.h"

#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/VehicleEffect.h"
#include "Game/VehicleTask.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The time without a rider after which Vehicle::VehicleTask's update calls the vehicle's
 * fn_801B6220 (lbl_805E84D8) and after which it finishes the task (lbl_805E84DC), in the units of
 * the update's dt (placeholder names). Both are writable small data, so the original declares them
 * as variables, not constants; no other file refers to them. */
static float lbl_805E84D8 = 25.0f;
static float lbl_805E84DC = 30.0f;

namespace Vehicle {

/* The object that a vehicle keeps at 0x98: the vehicle type, two floats that fn_801B6510 keeps
 * the second of between 0 and the first, the vehicle, its two collision probes, its command unit
 * and the time without a rider (names inferred). The constructor leaves m_vehicle and m_idleTime
 * unset. fn_801B6958 stores the vehicle. The task's update reads the time only when bit 2 of the
 * vehicle's field_0x70 is set and there is no rider, so the time must be cleared before such an
 * update runs: fn_801B6254 sets bit 2 and then clears the time in the same call, and any other code
 * that sets bit 2 has to clear the time as well. */
class VehicleBaseImpl {
  public:
    explicit VehicleBaseImpl(int type);
    ~VehicleBaseImpl();

    /* Remove the probe at 0x18 from the world when there is one (0x801B6CF0), and create it from
     * the resource for the vehicle's m_self with 10 (0x801B6D30). The same for the probe at 0x10
     * with 2 (0x801B6E14 and 0x801B6E54). */
    void fn_801B6CF0();
    void fn_801B6D30(TVehicleBase *vehicle, void *resource);
    void fn_801B6E14();
    void fn_801B6E54(TVehicleBase *vehicle, void *resource);
    /* The command unit's handler: passes the command to the vehicle's OnCommand (0x801B6EDC). */
    void OnCommand(CharCommand &command);
    void fn_801B6F0C(boost::shared_ptr<CharaColliBase> probe);
    boost::shared_ptr<CharaColliBase> fn_801B6F30();
    void fn_801B6F54(boost::shared_ptr<CharaColliBase> probe);
    boost::shared_ptr<CharaColliBase> fn_801B6F78();
    /* Passes the command to fn_801D9C0C with the command unit (0x801B6F9C). */
    void fn_801B6F9C(CharCommand *command);
    /* Stores the vehicle (name inferred).
     * Matching workaround: an inline member. fn_801B6958 calls the scoped pointer's operator-> out
     * of line where it stores the vehicle (the copy at 0x801B69B8, right after it), which this
     * compiler does only for the object of an inline call that is a whole statement; a plain
     * member store expands operator-> in place (fn_801B6958 0x5C bytes against 0x60). The direct
     * forms through operator->, get(), operator* and a named operator->() result all give 0x5C
     * and no out-of-line copy. CharInfo::SetField0x60 is an inline setter of the same kind.
     * Revisit if the original setter is identified. */
    void SetVehicle(TVehicleBase *vehicle) {
        m_vehicle = vehicle;
    }

    /* 0x00 */ int m_type;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ TVehicleBase *m_vehicle;
    /* 0x10 */ boost::shared_ptr<CharaColliBase> field_0x10;
    /* 0x18 */ boost::shared_ptr<CharaColliBase> field_0x18;
    /* 0x20 */ boost::shared_ptr<CharCommandUnit> m_unit;
    /* 0x28 */ float m_idleTime;
};
CHECK_SIZEOF(Vehicle::VehicleBaseImpl, 0x2C);

/* The command unit is dereferenced right after its allocation, which must succeed. Its handler
 * holds this object's raw pointer, so the unit must not dispatch a command after this object is
 * destroyed (copies of m_unit included), and fn_801B6958 must have stored the vehicle before the
 * first dispatch (see OnCommand). */
VehicleBaseImpl::VehicleBaseImpl(int type) : m_type(type), field_0x4(0.0f), field_0x8(0.0f) {
    m_unit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_unit->m_handler = CharCommandHandler(boost::bind(&VehicleBaseImpl::OnCommand, this, _1));
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<VehicleBaseImpl> out of
 * line in scoped_ptr::~scoped_ptr under -inline noauto (same pattern as BirdModelBase.cpp).
 * Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
VehicleBaseImpl::~VehicleBaseImpl() {}
#pragma auto_inline reset

void VehicleBaseImpl::fn_801B6F9C(CharCommand *command) {
    fn_801D9C0C(m_unit, command);
}

boost::shared_ptr<CharaColliBase> VehicleBaseImpl::fn_801B6F78() {
    return field_0x18;
}

void VehicleBaseImpl::fn_801B6F54(boost::shared_ptr<CharaColliBase> probe) {
    field_0x18 = probe;
}

boost::shared_ptr<CharaColliBase> VehicleBaseImpl::fn_801B6F30() {
    return field_0x10;
}

void VehicleBaseImpl::fn_801B6F0C(boost::shared_ptr<CharaColliBase> probe) {
    field_0x10 = probe;
}

/* m_vehicle is read unchecked: it must have been stored by fn_801B6958 before the command unit
 * dispatches a command (Vehicle::VehicleTask's constructor calls fn_801B6958 right after it
 * starts the vehicle's task). */
void VehicleBaseImpl::OnCommand(CharCommand &command) {
    m_vehicle->OnCommand(&command);
}

/* vehicle must be live; resource is passed on unchecked. */
void VehicleBaseImpl::fn_801B6E54(TVehicleBase *vehicle, void *resource) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    field_0x10 = fn_800C81F4(world, boost::weak_ptr<CharInfo>(vehicle->m_self), resource, 2, 0);
}

void VehicleBaseImpl::fn_801B6E14() {
    if (field_0x10) {
        fn_800C78B0(WorldSingleton::Instance(), &field_0x10);
    }
}

void VehicleBaseImpl::fn_801B6D30(TVehicleBase *vehicle, void *resource) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    field_0x18 = fn_800C81F4(world, boost::weak_ptr<CharInfo>(vehicle->m_self), resource, 10, 0);
}

void VehicleBaseImpl::fn_801B6CF0() {
    if (field_0x18) {
        fn_800C78B0(WorldSingleton::Instance(), &field_0x18);
    }
}

/* The VehicleBaseImpl allocation is not checked: every function in this file that goes through
 * field_0x98 dereferences it. */
TVehicleBase::TVehicleBase(int type) : CharInfo(0x33), field_0x98(new VehicleBaseImpl(type)) {
    field_0x5C = 6;
    field_0x74 = 0;
    field_0x78 = 0;
    field_0x7C = 0;
    field_0x30 = 2;
}

TVehicleBase::~TVehicleBase() {}

void TVehicleBase::fn_801DC980(CharCommand *command) {
    field_0x98->fn_801B6F9C(command);
}

bool TVehicleBase::fn_80078B2C() {
    if (field_0x80.expired()) {
        return false;
    }
    return field_0x80.lock()->fn_80078B2C();
}

bool TVehicleBase::fn_80078B34() {
    if (field_0x80.expired()) {
        return false;
    }
    return field_0x80.lock()->fn_80078B34();
}

bool TVehicleBase::fn_80078B3C() {
    return false;
}

bool TVehicleBase::fn_80078B44() {
    return false;
}

bool TVehicleBase::fn_80078B4C() {
    if (field_0x80.expired()) {
        return false;
    }
    return field_0x80.lock()->fn_80078B4C();
}

void TVehicleBase::fn_801B6958(const boost::weak_ptr<TVehicleBase> &self) {
    field_0x70.Clear();
    m_self = self;
    field_0x98->SetVehicle(this);
    fn_801B634C();
}

/* Requires the Vehicle::VehicleTask at 0x78: its constructor stores it and its destructor clears
 * it. */
void TVehicleBase::fn_801B6944() {
    field_0x78->m_flags |= 1;
}

int TVehicleBase::fn_801B6938() {
    return field_0x98->m_type;
}

/* command must be non-null. */
void TVehicleBase::fn_801B6860(CharCommand *command) {
    switch (command->m_type) {
    case 0xB:
    case 0xC:
    case 0x101:
    case 0x121:
    case 0x122:
    case 0x12B:
    case 0x12C:
        command->m_flags |= 2;
        break;
    }

    if ((command->m_flags & 2) == 0 && !field_0x80.expired()) {
        field_0x80.lock()->fn_801DC97C(command);
        command->m_flags |= 2;
    }
}

bool TVehicleBase::fn_801B67CC(const boost::weak_ptr<CharInfo> &character) {
    if (field_0x80.expired()) {
        field_0x80 = character;
        field_0x88.reset();
        if (!field_0x80.expired()) {
            SetField0x60(field_0x80.lock()->GetField0x60());
        }
        return true;
    }
    return false;
}

const boost::weak_ptr<CharInfo> &TVehicleBase::fn_801B67C4() const {
    return field_0x80;
}

void TVehicleBase::fn_801B6718(const boost::weak_ptr<CharInfo> &character) {
    if (field_0x80.lock() == character.lock()) {
        field_0x80.reset();
        field_0x88.reset();
        field_0x60 = &lbl_8057D6A0.field_0xC.field_0x14;
    }
}

void TVehicleBase::fn_801B66F4(const boost::weak_ptr<CharInfo> &owner) {
    field_0x88 = owner;
}

const boost::weak_ptr<CharInfo> &TVehicleBase::fn_801B66EC() const {
    return field_0x88;
}

void TVehicleBase::fn_801B66AC(bool value) {
    if (value) {
        field_0x70.Set(4);
    } else {
        field_0x70.Reset(4);
    }
}

bool TVehicleBase::fn_801B6684() {
    return field_0x70.Test(4);
}

void TVehicleBase::SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    m_position = *position;
    m_rotation = *rotation;
}

void TVehicleBase::fn_801B65DC(Fn8040Vector3 *position, UnkRotation3 *rotation) const {
    if (position != 0) {
        *position = m_position;
    }
    if (rotation != 0) {
        *rotation = m_rotation;
    }
}

void TVehicleBase::GetPosition(Fn8040Vector3 *position, UnkRotation3 *rotation) {
    if (position != 0) {
        *position = m_position;
    }
    if (rotation != 0) {
        rotation->x = m_rotation.x;
        rotation->y = m_rotation.y;
        rotation->z = m_rotation.z;
    }
}

void TVehicleBase::fn_801B6570(float value) {
    field_0x98->field_0x4 = value;
}

float TVehicleBase::fn_801B6564() {
    return field_0x98->field_0x4;
}

/* Clamp gets the bounds 0 and field_0x4 unchecked. */
void TVehicleBase::fn_801B6510(float value) {
    field_0x98->field_0x8 += value;
    field_0x98->field_0x8 = Clamp(field_0x98->field_0x8, 0.0f, field_0x98->field_0x4);
}

void TVehicleBase::fn_801B6504(float value) {
    field_0x98->field_0x8 = value;
}

float TVehicleBase::fn_801B64F8() {
    return field_0x98->field_0x8;
}

void TVehicleBase::fn_801B64E8() {
    field_0x98->field_0x8 = field_0x98->field_0x4;
}

void TVehicleBase::fn_801B64B8(void *resource) {
    field_0x98->fn_801B6D30(this, resource);
}

void TVehicleBase::fn_801B6470(boost::shared_ptr<CharaColliBase> probe) {
    field_0x98->fn_801B6F54(probe);
}

void TVehicleBase::fn_801B644C() {
    field_0x98->fn_801B6CF0();
}

void TVehicleBase::fn_801B641C(void *resource) {
    field_0x98->fn_801B6E54(this, resource);
}

void TVehicleBase::fn_801B63D4(boost::shared_ptr<CharaColliBase> probe) {
    field_0x98->fn_801B6F0C(probe);
}

void TVehicleBase::fn_801B63B0() {
    field_0x98->fn_801B6E14();
}

boost::shared_ptr<CharaColliBase> TVehicleBase::fn_801B6380() const {
    return field_0x98->fn_801B6F78();
}

boost::shared_ptr<CharaColliBase> TVehicleBase::fn_801B6350() const {
    return field_0x98->fn_801B6F30();
}

void TVehicleBase::fn_801B634C() {}

void TVehicleBase::fn_801B6348(const UnkProbeIterator_80027374 &hit) {}

void TVehicleBase::fn_801B62C4(const boost::weak_ptr<CharInfo> &) {
    field_0x70.Set(0);
    field_0x70.Reset(3);
    if (!field_0x80.expired()) {
        fn_8007A4CC(field_0x80.lock()->field_0x54);
    }
}

void TVehicleBase::fn_801B6254() {
    field_0x70.Reset(0);
    field_0x70.Set(2);
    field_0x70.Set(3);
    field_0x98->m_idleTime = 0.0f;
    fn_8007A4CC(-1);
}

bool TVehicleBase::fn_801B624C() {
    return false;
}

bool TVehicleBase::fn_801B6244() {
    return false;
}

bool TVehicleBase::fn_801B623C() {
    return true;
}

bool TVehicleBase::fn_801B6234() {
    return false;
}

bool TVehicleBase::fn_801B622C() {
    return false;
}

float TVehicleBase::fn_801B6224() {
    return 0.0f;
}

void TVehicleBase::fn_801B6220() {}

void TVehicleBase::fn_801B621C() {}

bool TVehicleBase::fn_801B6214() {
    return false;
}

void TVehicleBase::fn_801B6210() {}

void TVehicleBase::fn_801B620C() {}

void TVehicleBase::fn_801B6208(const Unk801A35ACParameters *parameters) {}

void TVehicleBase::fn_801B61DC(const CharaColliMoveCallback &callback) {
    if (field_0x7C != 0) {
        field_0x7C->fn_80335264(callback);
    }
}

void TVehicleBase::fn_801B61B0(const UnkCharaColliMoveRecord_803334A4 &record) {
    if (field_0x7C != 0) {
        field_0x7C->fn_80334E24(record);
    }
}

void TVehicleBase::fn_801B6184() {
    if (field_0x7C != 0) {
        field_0x7C->fn_80334DDC();
    }
}

UnkCharaColliMoveRecord_803334A4 *TVehicleBase::fn_801B6150() const {
    if (field_0x7C != 0) {
        return field_0x7C->fn_80334DD0();
    }
    return 0;
}

Fn8040Vector3 TVehicleBase::fn_801B6108() const {
    if (field_0x7C != 0) {
        return field_0x7C->fn_80334DA8();
    }
    return lbl_805E07A0;
}

void TVehicleBase::fn_801B6030(const Fn8040Vector3 *direction) {
    boost::shared_ptr<CharInfo> character = field_0x80.lock();

    if (character) {
        if (direction != 0) {
            character->fn_801DC980(new Player::StartJumpCommand(*direction, 4));
        } else {
            character->fn_801DC980(new Player::StartJumpCommand(4));
        }
    }
}

void TVehicleBase::fn_801B5FA4() {
    boost::shared_ptr<CharInfo> character = field_0x80.lock();

    if (character) {
        character->fn_801DC980(new DeadCommand(4));
    }
}

/* Compares squared distances (fn_8040D180) with radius squared. fn_80010244 must return a
 * readable vector for the first player, and for the second when the flag is set. */
bool TVehicleBase::fn_801B5EE4(float radius) {
    Fn8040Vector3 player;

    player = *fn_80010244(UnkManager_80009548::Instance(), 0);
    radius *= radius;
    if (fn_8040D180(player, m_position) < radius) {
        return false;
    }

    if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
        player = *fn_80010244(UnkManager_80009548::Instance(), 1);
        if (fn_8040D180(player, m_position) < radius) {
            return false;
        }
    }
    return true;
}

/* vehicle must hold a vehicle: the constructor and every member except fn_801B5CE8 (which tests
 * it) and fn_801B5D1C (which only stores the task's own float) dereference m_vehicle unchecked. The Vehicle::Effect is kept by the task tree under this task, not here;
 * when its allocation fails, no effect task is made. field_0x34 is left unset. */
VehicleTask::VehicleTask(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle)
    : Task(parent), m_vehicle(vehicle), field_0x30(-1.0f) {
    m_name = fn_801B4B34(m_vehicle->fn_801B6938());
    m_vehicle->field_0x78 = this;
    new Effect(this, m_vehicle);
    m_vehicle->fn_801B6958(boost::weak_ptr<TVehicleBase>(m_vehicle));
}

/* Clears the vehicle's pointer to this task and marks its CharaColliMove finished. */
VehicleTask::~VehicleTask() {
    m_vehicle->field_0x78 = 0;
    if (m_vehicle->field_0x7C != 0) {
        m_vehicle->field_0x7C->Finish();
    }
}

void VehicleTask::fn_801B5D24(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    m_vehicle->SetPosition(position, rotation);
}

void VehicleTask::fn_801B5D1C(float value) {
    field_0x30 = value;
}

void VehicleTask::fn_801B5CE8() {
    if (m_vehicle) {
        m_vehicle->field_0x70.Set(3);
    }
}

/* Updates the vehicle with the float that its field_0x60 points to, which must be readable (see
 * TVehicleBase::fn_801B67CC). A vehicle with bit 3 set and no rider finishes the task once
 * field_0x30 is positive and no player is within that distance; this exit takes precedence, and
 * only when it is not taken is bit 2 tested. With bit 2 set and no rider, the time without a rider
 * counts while fn_801B6234 allows it: at lbl_805E84DC (30) or more the task is marked finished; from
 * lbl_805E84D8 (25) up to but excluding lbl_805E84DC the vehicle's fn_801B6220 is called unless
 * fn_801B6214 is true. With bit 2 set and a rider, fn_801B621C is called when fn_801B6214 is true
 * and the time is reset. The time must have been cleared before (see VehicleBaseImpl). */
void VehicleTask::Update(float dt) {
    m_vehicle->Update(*m_vehicle->field_0x60);

    if (m_vehicle->field_0x70.Test(3) && m_vehicle->field_0x80.expired() && field_0x30 > 0.0f &&
        m_vehicle->fn_801B5EE4(field_0x30)) {
        m_flags |= 1;
    } else if (m_vehicle->field_0x70.Test(2)) {
        if (m_vehicle->field_0x80.expired()) {
            if (m_vehicle->fn_801B6234()) {
                m_vehicle->field_0x98->m_idleTime += dt;
                if (m_vehicle->field_0x98->m_idleTime >= lbl_805E84DC) {
                    m_flags |= 1;
                } else if (m_vehicle->field_0x98->m_idleTime >= lbl_805E84D8) {
                    if (!m_vehicle->fn_801B6214()) {
                        m_vehicle->fn_801B6220();
                    }
                }
            }
        } else {
            if (m_vehicle->fn_801B6214()) {
                m_vehicle->fn_801B621C();
            }
            m_vehicle->field_0x98->m_idleTime = 0.0f;
        }
    }
}

int VehicleTask::fn_801B5B08() {
    return m_vehicle->fn_801B6938();
}

bool VehicleTask::fn_801B5AD4() {
    return !m_vehicle->field_0x80.expired();
}

bool VehicleTask::fn_801B5AA4() {
    return m_vehicle->fn_801B623C();
}

} // namespace Vehicle
