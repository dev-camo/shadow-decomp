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

/* InitializeArgs payload for LineHang (id 0xE). No RTTI string is emitted in LineHang because it
 * casts args with static_cast; layout inferred from LineHang::fn_802EB530 and fn_802EB4B8. */
class InitializeArgsLineHang : public InitializeArgs {
  public:
    /* Takes line by value: TouchLineCommand::fn_801D9CFC (USA (GUPE8P) 0x8009BF04) copies the
     * weak_ptr into a temporary before calling the constructor at 0x8009C038. */
    InitializeArgsLineHang(const boost::weak_ptr<CharInfo> &charInfo,
                           boost::weak_ptr<Sonicteam::System::Geometry::Line> line)
        : InitializeArgs(0xE), m_charInfo(charInfo), m_line(line) {}
    virtual ~InitializeArgsLineHang() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x10 */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
};
CHECK_SIZEOF(InitializeArgsLineHang, 0x18);

/* Player::Behavior::LineHang (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the LineHang behaviour with id 0xE (0x5C bytes). Parameter, helper and private member names are
 * inferred. */
class LineHang : public Behavior {
  public:
    /* Leaves m_mode, m_anchorPos, m_facing, m_gravity and m_blendTimer uninitialized; fn_802EB4B8()
     * must run before Update(). */
    LineHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~LineHang();
    /* Tests whether the player can grab the line in args (static_cast to InitializeArgsLineHang,
     * unchecked). Checks cooldown (field_0x9C <= 0), flag 0x1E, segment range (fn_8040FB88), and
     * side/approach direction. m_player must be non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters LineHang from args (static_cast to InitializeArgsLineHang, unchecked): stores
     * m_charInfo and m_line, sets player flags, selects hang mode and motion, sends RideCommand
     * when m_charInfo is live, resets m_blendTimer to 0.1f, plays sound 0x14, and triggers
     * vibration 10. m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits LineHang: clears hang flags, sends LeaveCommand when m_charInfo is live, and sets
     * m_player->field_0x9C = 0.5f. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles commands 0x1 (forwards AccelerateInputCommand to m_charInfo), 0x6 (updates
     * m_gravity), 0x104, 0x106, 0x107, 0x111 (updates m_line when TouchLineCommand matches
     * m_charInfo), and 0x122 (StreamCommand). command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Updates anchor/facing, runs the active hang mode update (0 or 1), and recomputes player
     * velocity from displacement when dt is non-zero. m_player and referenced sub-tasks must be
     * non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override of Behavior::fn_80076CA4. */
    virtual void fn_80076CA4();

    /* Allocates a LineHang for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of LineHang's behaviour record (lbl_804B0944). */
    static void fn_8008A60C(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_8008AF08(float dt);
    void fn_8008AD14(float dt);
    void fn_8008ACCC();
    void fn_8008AC84();
    int fn_8008ABC8(const boost::weak_ptr<Sonicteam::System::Geometry::Line> &line);
    void fn_8008A838();
    Fn8040Vector3 fn_8008A75C();
    void fn_8008A65C(float dt);

    /* 0x1C */ int m_mode;
    /* 0x20 */ Fn8040Vector3 m_anchorPos;
    /* 0x2C */ Fn8040Vector3 m_facing;
    /* 0x38 */ Fn8040Vector3 m_gravity;
    /* 0x44 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x4C */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
    /* 0x54 */ UnkBitFlags_80014E04 m_flags;
    /* 0x58 */ float m_blendTimer;
};
CHECK_SIZEOF(LineHang, 0x5C);

} // namespace Behavior
} // namespace Player

/* Behaviour table record for LineHang (USA (GUPE8P) 0x804B0944). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0944;

#endif
