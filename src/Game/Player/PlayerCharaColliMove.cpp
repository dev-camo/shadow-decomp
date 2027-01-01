/* Player::CharaColliMove (USA (GUPE8P) 0x80094088..0x800959B0). Definitions are ordered in reverse
 * address order for MWCC -inline deferred.
 * Matching workaround: CharaColliList.h (<list>) is included before PlayerCharaColliMove.h
 * (boost/function.hpp) so MWCC emits std::list's out-of-class template members before
 * boost::function1::operator() (0x8009593C). */
// clang-format off
#include "Game/Collision/CharaColliList.h"
#include "Game/Player/PlayerCharaColliMove.h"
// clang-format on

#include "Game/System/Callback.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "boost/bind.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {

namespace {

/* Behavior-inferred names below: DefaultCallback and CharaColliMove::Impl's class and member
 * names. */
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

    boost::shared_ptr<PlayerBase> player = boost::static_pointer_cast<PlayerBase>(args.m_owner);
    PlayerStatusFlags savedStatus = player->m_status;
    CharaColliList ignored;
    if (args.m_record && args.m_record->IsValid() && !args.m_record->m_colli.expired()) {
        ignored.push_back(args.m_record->m_colli.lock());
    }
    MoveWithCollision(player, &ignored);
    player->m_previousPosition = args.m_owner->m_position;
    player->m_status = savedStatus;
}

} // namespace

class CharaColliMove::Impl {
  public:
    explicit Impl(const boost::shared_ptr<PlayerBase> &owner);
    ~Impl();
    void Update();

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ CallbackHolder<void, CharaColliMoveArgs &> m_callback;
    /* 0x14 */ CharaColliMovePose m_prevPose;
    /* 0x30 */ CharaColliMoveArgs m_args;
    /* 0x74 */ CharaColliMoveRecord m_record;
    /* 0x8C */ Vector3 m_deltaPos;
    /* 0x98 */ Vector3 m_velocity;
};
CHECK_SIZEOF_GC(CharaColliMove::Impl, 0xA4);
CHECK_SIZEOF_PS2(CharaColliMove::Impl, 0xD0);

CharaColliMove::Impl::Impl(const boost::shared_ptr<PlayerBase> &owner) : m_player(owner) {
    m_args.m_owner = m_player;
    m_deltaPos.Clear();
    m_velocity.Clear();
}

CharaColliMove::Impl::~Impl() {}

void CharaColliMove::Impl::Update() {
    m_deltaPos.Clear();
    m_velocity.Clear();
    if (m_record.IsValid()) {
        Vector3 prevPos = m_player->m_position;
        if (m_callback) {
            m_args.m_record = &m_record;
            m_args.m_prevPose = m_prevPose;
            m_args.m_currentPose.Sample(m_record);
            m_prevPose = m_args.m_currentPose;
            m_callback(m_args);
        }
        m_deltaPos = m_player->m_position - prevPos;
        if (!IsNearZero(m_player->GetFrameTime()->time)) {
            m_velocity = m_deltaPos / m_player->GetFrameTime()->time;
        }
    }
}

CharaColliMove::CharaColliMove(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new Impl(player)) {
    m_name = "CharaColliMove";
    m_impl->m_player->m_charaColliMove = this;
    ResetCallback();
}

CharaColliMove::~CharaColliMove() {
    m_impl->m_player->m_charaColliMove = NULL;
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
            prev->ReceiveCommand(new LeaveCommand(m_impl->m_player, m_impl->m_player->m_position));
        }
        m_impl->m_record = record;
        if (!m_impl->m_record.m_charInfo.expired()) {
            boost::shared_ptr<CharInfo> next = m_impl->m_record.m_charInfo.lock();
            next->ReceiveCommand(new RideCommand(m_impl->m_player, m_impl->m_player->m_position));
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

void CharaColliMove::Create(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    new CharaColliMove(parent, player);
}

} // namespace Player
