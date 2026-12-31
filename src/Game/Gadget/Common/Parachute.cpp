/* The parachute of the ROCKET gadget's rider (class described in Parachute.h). File name
 * inferred from the namespace. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The character info's command handler is a boost::function object built with
 * boost::bind(&Parachute::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Common/Parachute.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/VehicleCollision.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

namespace Parachute {

/* The model file, which is the ROCKET gadget's (name inferred). */
static const char *s_modelFile = "ROCKET.BIN";

const float Parachute::s_driftRadius = 200.0f;

/* How far below the parachute UpdateMotion looks for the ground (name inferred). */
static const float s_groundDistance = MetersToUnits(2.0f);
/* Two degrees in radians. No code reads it; the start-up function stores it (0x805F0330). */
static const float s_unusedAngle = DegreesToRadians(2.0f);

/* The filter of the query with which UpdateMotion looks for the ground (name inferred): rejects the
 * collision objects in the group of the players or vehicles, in group 1 and in the cameras' group.
 * All others count as ground, and so does the land. */
static bool IsGround(const CollisionFilterRecord *record) {
    const CharaColliBase *target = record->target;

    if (target) {
        u16 group = target->m_group;

        if (group == CULLING_GROUP_1 || group == CULLING_GROUP_PLAYER ||
            group == CULLING_GROUP_CAMERA) {
            return false;
        }
    }
    return true;
}

/* Matching workaround: angles is not const. The original loads each of its components only after
 * storing the previous one (USA (GUPE8P) 0x802934F8-0x8029350C), as this compiler does when the
 * stores may change the source; with a const pointer the y and z loads move ahead of the x and y
 * stores (4 words differ, measured). Rocket::SetTransform has the same form. Revisit with the
 * shared Vector3/Angle3 parameter conventions. */
Parachute::Parachute(Task *parent, const boost::weak_ptr<CharInfo> &rider, const Vector3 *position,
                     Angle3 *angles)
    : Task(parent), m_rider(rider), m_state(STATE_OPENING) {
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_PARACHUTE, CharInfo::CATEGORY_GADGET, "Parachute");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Parachute::OnCommand, this, _1));

    m_charInfo->m_position = *position;
    m_charInfo->m_rotation = *angles;
    m_anchor = m_previousPosition = m_charInfo->m_position;

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, s_modelFile);
    m_model->CreateModel(2, 0);
    m_model->SetupMotion(2);
    m_model->RequestMotion(2);

    if (boost::shared_ptr<CharInfo> info = m_rider.lock()) {
        info->ReceiveCommand(new Player::TouchHangCommand(
            boost::weak_ptr<CharInfo>(m_charInfo), &m_charInfo->m_position, &m_charInfo->m_rotation,
            Player::TouchHangCommand::HANG_CAN_JUMP | Player::TouchHangCommand::HANG_CAN_USE_WEAPON,
            4));
    }

    UpdateModelMatrix();

    m_stateFlags.Clear();
    m_stateFlags.Set(FLAG_MOVING);
    m_sweepFlags.Set(SWEEP_FLAG_BOUNCE);
    AudioManager::Instance()->Play(SE_CN12_PARACHUTE, 0, 0);
}

Parachute::~Parachute() {}

void Parachute::Update(float dt) {
    if (m_stateFlags.Test(FLAG_MOVING)) {
        UpdateMotion(dt);
    }

    UpdateModelMatrix();
    if (m_model) {
        m_model->Update(dt);
    }

    if (!m_stateFlags.Test(FLAG_RELEASED)) {
        if (boost::shared_ptr<CharInfo> rider = m_rider.lock()) {
            rider->ReceiveCommand(
                new Player::TouchHangCommand(boost::weak_ptr<CharInfo>(m_charInfo),
                                             &m_charInfo->m_position, &m_charInfo->m_rotation,
                                             Player::TouchHangCommand::HANG_CAN_JUMP |
                                                 Player::TouchHangCommand::HANG_CAN_USE_WEAPON,
                                             4));
        }
    }

    switch (m_state) {
    case STATE_OPENING:
        if (m_model->IsMotionEnd(2)) {
            m_stateFlags.Set(FLAG_MOVING);
            m_state = STATE_DESCENDING;
        }
        break;

    case STATE_DESCENDING:
        break;

    case STATE_RELEASE:
        if (boost::shared_ptr<CharInfo> rider = m_rider.lock()) {
            rider->ReceiveCommand(new Player::CancelBehaviorCommand(4));
        }
        m_state = STATE_FINISHED;
        break;

    case STATE_FINISHED:
        Finish();
        break;
    }
}

void Parachute::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

void Parachute::UpdateMotion(float dt) {
    IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &m_charInfo->m_acceleration,
                    1.0f, dt);
    m_charInfo->m_position.y -= 66.0f * dt;

    Vector3 movement = m_charInfo->m_position - m_previousPosition;
    Vector3 position = m_previousPosition;

    /* The original fetches the manager here and does not use it (see VehicleCollision.h). */
    CharaColliManagerSingleton::Instance();
    if (MoveSphereWithCollision(0, &position, &movement, &m_sweepFlags, 10.0f, 0)) {
        m_charInfo->m_position = position;
        m_charInfo->m_velocity = movement * (1.0f / dt);
        m_charInfo->m_velocity.y = 0.0f;
    }

    m_previousPosition = m_charInfo->m_position;
    m_charInfo->m_acceleration.Clear();

    Vector3 start = m_charInfo->m_position;
    Vector3 end = start;

    end.y -= s_groundDistance;

    Line segment(start, end);
    CollisionResult *hit = CollisionManagerSingleton::Instance()->FindNearestHit(
        &segment, COLLISION_QUERY_ALL, CULLING_GROUP_8, IsGround, 0);

    if (hit) {
        if (hit->GetDetail()) {
            m_stateFlags.Set(FLAG_RELEASED);
            m_stateFlags.Reset(FLAG_MOVING);
            m_state = STATE_RELEASE;
        }
        delete hit;
    }

    Vector3 drift = m_charInfo->m_position - m_anchor;

    drift.y = 0.0f;

    float distance = drift.Length();

    if (distance > s_driftRadius) {
        distance = s_driftRadius;
    }
    drift = drift.Normalized() * distance;
    m_charInfo->m_position.x = m_anchor.x + drift.x;
    m_charInfo->m_position.z = m_anchor.z + drift.z;

    AudioManager::Instance()->Play(SE_CN13_GOINGDOWN, 0, this, SE_OPTION_RENEW, 0, 2);
}

void Parachute::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_LEAVE:
        m_stateFlags.Set(FLAG_RELEASED);
        m_state = STATE_RELEASE;
        break;

    case CharCommand::TYPE_ACCELERATE_INPUT: {
        AccelerateInputCommand *accelerate = static_cast<AccelerateInputCommand *>(&command);

        m_charInfo->m_acceleration = accelerate->m_input * 80.0f;
        m_charInfo->m_acceleration.y = 0.0f;
        break;
    }
    }
}

} // namespace Parachute

void CreateParachute(const boost::weak_ptr<CharInfo> &rider, const Vector3 *position,
                     Angle3 *angles) {
    /* The parent has a variable of its own: the original keeps the pointer in a scratch register
     * across the load of the allocation size (USA (GUPE8P) 0x80292A8C-0x80292A94); written as the
     * constructor's argument, the function is one instruction shorter (measured). */
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new Parachute::Parachute(parent, rider, position, angles);
}
