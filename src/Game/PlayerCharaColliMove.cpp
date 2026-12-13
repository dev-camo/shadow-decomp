/* Player::CharaColliMove (USA (GUPE8P) 0x80094088..0x800959B0).
 * Definitions are ordered in reverse address order for MWCC -inline deferred.
 * Matching workaround: fn_800979E8.h (<list>) is included before PlayerCharaColliMove.h
 * (boost/function.hpp) so MWCC emits std::list's out-of-class template members before
 * boost::function1::operator() (0x8009593C).
 */
// clang-format off
#include "Game/fn_800979E8.h"
#include "Game/PlayerCharaColliMove.h"
// clang-format on

#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/fn_8000A950_near_zero.h"
#include "boost/bind.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {

namespace {

/* Behavior-inferred names below: DefaultCallback and CharaColliMove::Impl's class and member
 * names. */
void DefaultCallback(CharaColliMoveArgs &args) {
    Fn8040Matrix34 matrix;
    matrix = fn_8040B034(args.field_0xC.field_0x0);
    matrix = fn_8040FFBC(matrix, &args.field_0xC.field_0xC, args.field_0xC.field_0x18);
    matrix = fn_8040FEBC(&matrix, &args.field_0x28.field_0xC, args.field_0x28.field_0x18);
    fn_8040B59C(&matrix, fn_80016284(args.field_0x28.field_0x0));

    args.field_0x4->m_position = matrix * args.field_0x4->m_position;
    args.field_0x4->m_rotation.y += args.field_0xC.field_0xC.y - args.field_0x28.field_0xC.y;

    boost::shared_ptr<PlayerBase> player = boost::static_pointer_cast<PlayerBase>(args.field_0x4);
    UnkBitFlagArray<3> savedFlags = player->field_0xA8;
    UnkContainer_80097D98 ignored;
    if (args.field_0x0 != NULL && args.field_0x0->fn_803333E8() &&
        !args.field_0x0->field_0xC.expired()) {
        ignored.push_back(args.field_0x0->field_0xC.lock());
    }
    fn_8009728C(player, &ignored);
    player->field_0xD0 = args.field_0x4->m_position;
    player->field_0xA8 = savedFlags;
}

} // namespace

class CharaColliMove::Impl {
  public:
    explicit Impl(const boost::shared_ptr<PlayerBase> &owner);
    ~Impl();
    void Update();

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ UnkMoveCallback_80094F64<CharaColliMoveArgs &> m_callback;
    /* 0x14 */ UnkPose_80094F50 m_prevPose;
    /* 0x30 */ CharaColliMoveArgs m_args;
    /* 0x74 */ Vehicle::UnkCharaColliMoveRecord_803334A4 m_record;
    /* 0x8C */ Fn8040Vector3 m_deltaPos;
    /* 0x98 */ Fn8040Vector3 m_velocity;
};
CHECK_SIZEOF(CharaColliMove::Impl, 0xA4);

CharaColliMove::Impl::Impl(const boost::shared_ptr<PlayerBase> &owner) : m_player(owner) {
    m_args.field_0x4 = m_player;
    fn_8040CE60(&m_deltaPos);
    fn_8040CE60(&m_velocity);
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with stock GC/2.7 and -inline noauto
 * that needs auto_inline here (same pattern as WeaponStickBaseImpl::~WeaponStickBaseImpl).
 * Revisit if another compiler build reproduces this without the pragma. */
#pragma auto_inline on
CharaColliMove::Impl::~Impl() {}
#pragma auto_inline reset

void CharaColliMove::Impl::Update() {
    fn_8040CE60(&m_deltaPos);
    fn_8040CE60(&m_velocity);
    if (m_record.fn_803333E8()) {
        Fn8040Vector3 prevPos = m_player->m_position;
        if (m_callback) {
            m_args.field_0x0 = &m_record;
            m_args.field_0x28 = m_prevPose;
            fn_80333098(&m_args.field_0xC, &m_record);
            m_prevPose = m_args.field_0xC;
            m_callback(m_args);
        }
        m_deltaPos = m_player->m_position - prevPos;
        if (!fn_8000A950(*m_player->field_0x60)) {
            m_velocity = m_deltaPos * (1.0f / *m_player->field_0x60);
        }
    }
}

CharaColliMove::CharaColliMove(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new Impl(player)) {
    m_name = "CharaColliMove";
    m_impl->m_player->field_0x228 = this;
    fn_800946BC();
}

CharaColliMove::~CharaColliMove() {
    m_impl->m_player->field_0x228 = NULL;
}

void CharaColliMove::Update(float) {
    m_impl->Update();
}

void CharaColliMove::fn_800949E4(const CharaColliMoveCallback &callback) {
    m_impl->m_callback = callback;
}

void CharaColliMove::fn_800946BC() {
    m_impl->m_callback = boost::bind(&DefaultCallback, _1);
}

void CharaColliMove::fn_8009414C(const Vehicle::UnkCharaColliMoveRecord_803334A4 &record) {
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
            prev->fn_801DC980(new LeaveCommand(m_impl->m_player, m_impl->m_player->m_position));
        }
        m_impl->m_record = record;
        if (!m_impl->m_record.field_0x4.expired()) {
            boost::shared_ptr<CharInfo> next = m_impl->m_record.field_0x4.lock();
            next->fn_801DC980(new RideCommand(m_impl->m_player, &m_impl->m_player->m_position));
            fn_80333098(&m_impl->m_prevPose, &m_impl->m_record);
        }
    }
}

void CharaColliMove::fn_80094104() {
    fn_8009414C(Vehicle::UnkCharaColliMoveRecord_803334A4());
}

Vehicle::UnkCharaColliMoveRecord_803334A4 *CharaColliMove::fn_800940F8() {
    return &m_impl->m_record;
}

Fn8040Vector3 CharaColliMove::fn_800940D0() const {
    return m_impl->m_velocity;
}

} // namespace Player

extern "C" void fn_80094088(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player) {
    new Player::CharaColliMove(parent, player);
}
