/* Vehicle::CharaColliMove (USA (GUPE8P) 0x80334DA8..0x803357B0): the vehicle's copy of
 * Player::CharaColliMove (PlayerCharaColliMove.cpp). It keeps the collision-move record of the
 * surface the vehicle rides and moves the vehicle with that surface each frame. The file name
 * follows the class; DefaultCallback and the Impl class and member names are inferred from what
 * they do, as in the player's file. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Vehicle/VehicleCharaColliMove.h"

#include "Game/System/Callback.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/NearZero.h"
#include "Game/Vehicle/VehicleBase.h"
#include "boost/bind.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

namespace {

/* The default move callback: applies the ridden surface's change of transform since the last frame
 * to the vehicle's position and yaw, and copies the new position to the vehicle's
 * m_previousPosition. args.m_owner must hold a TVehicleBase (Impl's constructor stores the vehicle
 * there). */
void DefaultCallback(CharaColliMoveArgs &args) {
    Matrix34 matrix;
    matrix = Matrix34::Translation(args.m_currentPose.m_position);
    matrix =
        GetRotatedMatrix(matrix, &args.m_currentPose.m_rotation, args.m_currentPose.m_rotateOrder);
    matrix = GetInverseRotatedMatrix(&matrix, &args.m_prevPose.m_rotation,
                                     args.m_prevPose.m_rotateOrder);
    matrix.Translate(-args.m_prevPose.m_position);

    args.m_owner->m_position = matrix * args.m_owner->m_position;
    args.m_owner->m_rotation.y += args.m_currentPose.m_rotation.y - args.m_prevPose.m_rotation.y;

    boost::shared_ptr<TVehicleBase> vehicle =
        boost::static_pointer_cast<TVehicleBase>(args.m_owner);
    vehicle->m_previousPosition = args.m_owner->m_position;
}

} // namespace

class CharaColliMove::Impl {
  public:
    explicit Impl(const boost::shared_ptr<TVehicleBase> &vehicle);
    ~Impl();
    void Update();

    /* 0x00 */ boost::shared_ptr<TVehicleBase> m_vehicle;
    /* 0x08 */ CallbackHolder<void, CharaColliMoveArgs &> m_callback;
    /* 0x14 */ CharaColliMovePose m_prevPose;
    /* 0x30 */ CharaColliMoveArgs m_args;
    /* 0x74 */ CharaColliMoveRecord m_record;
    /* 0x8C */ Vector3 m_deltaPos;
    /* 0x98 */ Vector3 m_velocity;
};
CHECK_SIZEOF_GC(CharaColliMove::Impl, 0xA4);
CHECK_SIZEOF_PS2(CharaColliMove::Impl, 0xD0);

CharaColliMove::Impl::Impl(const boost::shared_ptr<TVehicleBase> &vehicle) : m_vehicle(vehicle) {
    m_args.m_owner = m_vehicle;
    m_deltaPos.Clear();
    m_velocity.Clear();
}

CharaColliMove::Impl::~Impl() {}

/* m_vehicle->m_frameTime must not be null (TVehicleBase keeps it set); when its time is near zero
 * the velocity keeps its cleared value. */
void CharaColliMove::Impl::Update() {
    m_deltaPos.Clear();
    m_velocity.Clear();
    if (m_record.IsValid()) {
        Vector3 prevPos = m_vehicle->m_position;
        if (m_callback) {
            m_args.m_record = &m_record;
            m_args.m_prevPose = m_prevPose;
            m_args.m_currentPose.Sample(m_record);
            m_prevPose = m_args.m_currentPose;
            m_callback(m_args);
        }
        m_deltaPos = m_vehicle->m_position - prevPos;
        if (!IsNearZero(m_vehicle->GetFrameTime()->time)) {
            m_velocity = m_deltaPos / m_vehicle->GetFrameTime()->time;
        }
    }
}

/* vehicle must not be null: the constructor registers the task in the vehicle's m_colliMove, and
 * the destructor clears it again. */
CharaColliMove::CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle)
    : Task(parent), m_impl(new Impl(vehicle)) {
    m_name = "CharaColliMove";
    m_impl->m_vehicle->m_colliMove = this;
    ResetCallback();
}

CharaColliMove::~CharaColliMove() {
    m_impl->m_vehicle->m_colliMove = NULL;
}

void CharaColliMove::Update(float) {
    m_impl->Update();
}

void CharaColliMove::SetCallback(const CharaColliMoveCallback &callback) {
    m_impl->m_callback = callback;
}

void CharaColliMove::ResetCallback() {
    m_impl->m_callback = boost::bind(&DefaultCallback, _1);
}

void CharaColliMove::SetRecord(const CharaColliMoveRecord &record) {
    if (m_impl->m_record.m_charInfo.lock() == record.m_charInfo.lock()) {
        if (m_impl->m_record != record) {
            m_impl->m_record = record;
            if (!m_impl->m_record.m_charInfo.expired()) {
                m_impl->m_prevPose.Sample(m_impl->m_record);
            }
        }
    } else {
        if (!m_impl->m_record.m_charInfo.expired()) {
            boost::shared_ptr<CharInfo> prev = m_impl->m_record.m_charInfo.lock();
            prev->ReceiveCommand(
                new LeaveCommand(m_impl->m_vehicle, m_impl->m_vehicle->m_position));
        }
        m_impl->m_record = record;
        if (!m_impl->m_record.m_charInfo.expired()) {
            boost::shared_ptr<CharInfo> next = m_impl->m_record.m_charInfo.lock();
            next->ReceiveCommand(new RideCommand(m_impl->m_vehicle, m_impl->m_vehicle->m_position));
            m_impl->m_prevPose.Sample(m_impl->m_record);
        }
    }
}

void CharaColliMove::ClearRecord() {
    SetRecord(CharaColliMoveRecord());
}

CharaColliMoveRecord *CharaColliMove::GetRecord() {
    return &m_impl->m_record;
}

Vector3 CharaColliMove::GetVelocity() const {
    return m_impl->m_velocity;
}

} // namespace Vehicle
