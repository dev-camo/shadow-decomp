/* Vehicle::CharaColliMove (USA (GUPE8P) 0x80334DA8..0x803357B0): the vehicle's copy of
 * Player::CharaColliMove (Game/PlayerCharaColliMove.cpp). It keeps the collision-move record of the
 * surface the vehicle rides and moves the vehicle with that surface each frame. The file name
 * follows the class; DefaultCallback and the Impl class and member names are inferred from what
 * they do, as in the player's file. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/VehicleCharaColliMove.h"

#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/TVehicleBase.h"
#include "Game/fn_8000A950_near_zero.h"
#include "boost/bind.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

namespace {

/* The default move callback: applies the ridden surface's change of transform since the last
 * frame to the vehicle's position and yaw, and copies the new position to the vehicle's
 * field_0x64. args.field_0x4 must hold a TVehicleBase (Impl's constructor stores the vehicle
 * there). */
void DefaultCallback(CharaColliMoveArgs &args) {
    Fn8040Matrix34 matrix;
    matrix = fn_8040B034(args.field_0xC.field_0x0);
    matrix = fn_8040FFBC(matrix, &args.field_0xC.field_0xC, args.field_0xC.field_0x18);
    matrix = fn_8040FEBC(&matrix, &args.field_0x28.field_0xC, args.field_0x28.field_0x18);
    fn_8040B59C(&matrix, fn_80016284(args.field_0x28.field_0x0));

    args.field_0x4->m_position = matrix * args.field_0x4->m_position;
    args.field_0x4->m_rotation.y += args.field_0xC.field_0xC.y - args.field_0x28.field_0xC.y;

    boost::shared_ptr<TVehicleBase> vehicle =
        boost::static_pointer_cast<TVehicleBase>(args.field_0x4);
    vehicle->field_0x64 = args.field_0x4->m_position;
}

} // namespace

class CharaColliMove::Impl {
  public:
    explicit Impl(const boost::shared_ptr<TVehicleBase> &vehicle);
    ~Impl();
    void Update();

    /* 0x00 */ boost::shared_ptr<TVehicleBase> m_vehicle;
    /* 0x08 */ UnkMoveCallback_80094F64<CharaColliMoveArgs &> m_callback;
    /* 0x14 */ UnkPose_80094F50 m_prevPose;
    /* 0x30 */ CharaColliMoveArgs m_args;
    /* 0x74 */ UnkCharaColliMoveRecord_803334A4 m_record;
    /* 0x8C */ Fn8040Vector3 m_deltaPos;
    /* 0x98 */ Fn8040Vector3 m_velocity;
};
CHECK_SIZEOF(CharaColliMove::Impl, 0xA4);

CharaColliMove::Impl::Impl(const boost::shared_ptr<TVehicleBase> &vehicle) : m_vehicle(vehicle) {
    m_args.field_0x4 = m_vehicle;
    fn_8040CE60(&m_deltaPos);
    fn_8040CE60(&m_velocity);
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with stock GC/2.7 and -inline noauto
 * that needs auto_inline here (as for Player::CharaColliMove::Impl). Revisit if another compiler
 * build reproduces this without the pragma. */
#pragma auto_inline on
CharaColliMove::Impl::~Impl() {}
#pragma auto_inline reset

/* m_vehicle->field_0x60 must point to the frame time (TVehicleBase keeps it set); when it is near
 * zero the velocity keeps its cleared value. */
void CharaColliMove::Impl::Update() {
    fn_8040CE60(&m_deltaPos);
    fn_8040CE60(&m_velocity);
    if (m_record.fn_803333E8()) {
        Fn8040Vector3 prevPos = m_vehicle->m_position;
        if (m_callback) {
            m_args.field_0x0 = &m_record;
            m_args.field_0x28 = m_prevPose;
            fn_80333098(&m_args.field_0xC, &m_record);
            m_prevPose = m_args.field_0xC;
            m_callback(m_args);
        }
        m_deltaPos = m_vehicle->m_position - prevPos;
        if (!fn_8000A950(*m_vehicle->field_0x60)) {
            m_velocity = m_deltaPos * (1.0f / *m_vehicle->field_0x60);
        }
    }
}

/* vehicle must not be null: the constructor registers the task in the vehicle's field_0x7C, and
 * the destructor clears it again. */
CharaColliMove::CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle)
    : Task(parent), m_impl(new Impl(vehicle)) {
    m_name = "CharaColliMove";
    m_impl->m_vehicle->field_0x7C = this;
    fn_803350C4();
}

CharaColliMove::~CharaColliMove() {
    m_impl->m_vehicle->field_0x7C = NULL;
}

void CharaColliMove::Update(float) {
    m_impl->Update();
}

void CharaColliMove::fn_80335264(const CharaColliMoveCallback &callback) {
    m_impl->m_callback = callback;
}

void CharaColliMove::fn_803350C4() {
    m_impl->m_callback = boost::bind(&DefaultCallback, _1);
}

void CharaColliMove::fn_80334E24(const UnkCharaColliMoveRecord_803334A4 &record) {
    if (m_impl->m_record.field_0x4.lock() == record.field_0x4.lock()) {
        if (fn_803331B0(&m_impl->m_record, &record)) {
            m_impl->m_record = record;
            if (!m_impl->m_record.field_0x4.expired()) {
                fn_80333098(&m_impl->m_prevPose, &m_impl->m_record);
            }
        }
    } else {
        if (!m_impl->m_record.field_0x4.expired()) {
            boost::shared_ptr<CharInfo> prev = m_impl->m_record.field_0x4.lock();
            prev->fn_801DC980(new LeaveCommand(m_impl->m_vehicle, m_impl->m_vehicle->m_position));
        }
        m_impl->m_record = record;
        if (!m_impl->m_record.field_0x4.expired()) {
            boost::shared_ptr<CharInfo> next = m_impl->m_record.field_0x4.lock();
            next->fn_801DC980(new RideCommand(m_impl->m_vehicle, &m_impl->m_vehicle->m_position));
            fn_80333098(&m_impl->m_prevPose, &m_impl->m_record);
        }
    }
}

void CharaColliMove::fn_80334DDC() {
    fn_80334E24(UnkCharaColliMoveRecord_803334A4());
}

UnkCharaColliMoveRecord_803334A4 *CharaColliMove::fn_80334DD0() {
    return &m_impl->m_record;
}

Fn8040Vector3 CharaColliMove::fn_80334DA8() const {
    return m_impl->m_velocity;
}

} // namespace Vehicle
