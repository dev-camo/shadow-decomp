#ifndef GAME_PLAYERBEHAVIORLINEHANG_H
#define GAME_PLAYERBEHAVIORLINEHANG_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;

namespace Player {
namespace Behavior {

/* InitializeArgs payload for LineHang. No RTTI string is emitted in LineHang because it casts args
 * with static_cast; layout inferred from LineHang::CanInitialize and Initialize. */
class InitializeArgsLineHang : public InitializeArgs {
  public:
    /* Takes line by value: TouchLineCommand::fn_801D9CFC (USA (GUPE8P) 0x8009BF04) copies the
     * weak_ptr into a temporary before calling the constructor at 0x8009C038. */
    InitializeArgsLineHang(const boost::weak_ptr<CharInfo> &charInfo,
                           boost::weak_ptr<Sonicteam::System::Geometry::Line> line)
        : InitializeArgs(Type::LineHang), m_charInfo(charInfo), m_line(line) {}
    virtual ~InitializeArgsLineHang() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x10 */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
};
CHECK_SIZEOF(InitializeArgsLineHang, 0x18);

/* Player::Behavior::LineHang (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the LineHang behaviour (0x5C bytes). m_flags has its name from the debug display of the E3 2005
 * prototype (G9SJ8P, 0x800A516C), which labels it "Flag"; the other names are inferred. */
class LineHang : public Behavior {
  public:
    /* Leaves m_mode, m_anchorPos, m_facing, m_gravity and m_blendTimer uninitialized; Initialize()
     * must run before Update(). */
    LineHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~LineHang();
    /* Tests whether the player can grab the line in args (static_cast to InitializeArgsLineHang,
     * unchecked). Checks cooldown (m_hangWaitTime <= 0), the status bit HoldObject, segment range
     * (fn_8040FB88), and side/approach direction. m_player must be non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters LineHang from args (static_cast to InitializeArgsLineHang, unchecked): stores
     * m_charInfo and m_line, sets player flags, selects hang mode and motion, sends RideCommand
     * when m_charInfo is live, resets m_blendTimer to 0.1f, plays sound 0x14, and triggers
     * vibration 10. m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits LineHang: clears hang flags, sends LeaveCommand when m_charInfo is live, and sets
     * m_player->m_hangWaitTime = 0.5f. m_player must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles commands 0x1 (forwards AccelerateInputCommand to m_charInfo), 0x6 (updates
     * m_gravity), 0x104, 0x106, 0x107, 0x111 (updates m_line when TouchLineCommand matches
     * m_charInfo), and 0x122 (StreamCommand). command must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Updates anchor/facing, runs the active hang mode update (0 or 1), and recomputes player
     * velocity from displacement when dt is non-zero. m_player and referenced sub-tasks must be
     * non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override of Behavior::PrintDebug. */
    virtual void PrintDebug();

    /* Allocates a LineHang for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_8008AF08(float dt);
    void fn_8008AD14(float dt);
    void fn_8008ACCC();
    void fn_8008AC84();
    int fn_8008ABC8(const boost::weak_ptr<Sonicteam::System::Geometry::Line> &line);
    void fn_8008A838();
    Vector3 fn_8008A75C();
    void fn_8008A65C(float dt);

    /* 0x1C */ int m_mode;
    /* 0x20 */ Vector3 m_anchorPos;
    /* 0x2C */ Vector3 m_facing;
    /* 0x38 */ Vector3 m_gravity;
    /* 0x44 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x4C */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
    /* 0x54 */ UnkBitFlags_80014E04 m_flags;
    /* 0x58 */ float m_blendTimer;
};
CHECK_SIZEOF(LineHang, 0x5C);

extern const BehaviorDesc g_lineHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
