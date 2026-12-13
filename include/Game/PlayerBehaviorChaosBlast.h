#ifndef GAME_PLAYERBEHAVIORCHAOSBLAST_H
#define GAME_PLAYERBEHAVIORCHAOSBLAST_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

/* Sets command->m_flags |= 2 for command types 0x2-0x6, 0x101, 0x10B, 0x10D, 0x111-0x112,
 * 0x121-0x122, 0x129-0x12C, 0x12E, 0x131, and 0x134 (defined at USA (GUPE8P) 0x8007C810).
 * command must be non-null (unchecked). */
extern "C" void fn_8007C810(CharCommand *command);

namespace Player {
namespace Behavior {

/* Player::Behavior::ChaosBlast (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the Chaos Blast behaviour with id 0x1C (0x2C bytes). Parameter, helper and private member
 * names are inferred. */
class ChaosBlast : public Behavior {
  public:
    /* Leaves m_state, m_radius and m_timer uninitialized; fn_802EB4B8() must run before
     * Update(). */
    ChaosBlast(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosBlast();
    /* Returns true when player flag 0x34 is clear; otherwise plays sound 0x1B on
     * m_player->field_0x240 and returns false. m_player and field_0x240 must be non-null
     * (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters ChaosBlast: resets player flag 2, sets player flag 0x16, calls
     * fn_8007939C(m_player.get(), true), plays motion 0x24 (blend 0.0f), installs fn_8007ACA8
     * bound to a raw this pointer as m_player->field_0x74 (fn_802EB454() must clear it before
     * ChaosBlast is destroyed), calls fn_800A2D7C(m_player->field_0x23C, 0), zeros
     * m_player->field_0x18 via fn_8040CE60, sets m_state = 0, clears m_flags, calls
     * fn_801D3888(0), calls fn_8034DE74(7, m_player->field_0x54, 3.0f), and calls
     * fn_80078F2C(m_player.get(), m_player->field_0x54, true). m_player and referenced sub-tasks
     * must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits ChaosBlast: resets player flags 0x16 and 0x35, calls fn_8007939C(m_player.get(),
     * false), stops the attack via fn_8007792C, clears m_player->field_0x74, calls
     * fn_8000D534(fn_80009548(), 0), calls fn_801D3838(0), and calls fn_80078F2C(m_player.get(),
     * m_player->field_0x54, false). m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Forwards command to fn_8007C810. command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances ChaosBlast through states 0-3:
     *   0: spawns effect 0x25 via fn_800A27D4 and sets m_state = 1.
     *   1: while m_flags bit 0 is clear, adds fn_80079698(m_player) * 12.5f to field_0x24; once
     *      set, zeros field_0x18, spawns effect 0x45, sets player flag 0x35, starts attack 0xA,
     *      sets m_radius = 10.0f and m_timer = 0.0f, calls fn_8000D664(fn_80009548(), 0, -1.0f,
     *      2.0f, 15.0f), calls fn_8016F0CC(&fn_80079808()->field_0x70C, 1, -10000), and sets
     *      m_state = 2.
     *   2: advances m_timer (clamped to 1.5f), interpolates m_radius from 10.0f to 200.0f by
     *      pow(m_timer / 1.5f, 0.75f), and passes m_radius to fn_80077908(m_player->field_0x234).
     *   3: requests behaviour 2 via m_player->field_0x22C->fn_800A7F14 and returns without
     *      stepping movement/collision.
     * For states other than 3, runs fn_80079720, fn_8009728C(m_player, 0), and sets m_state = 3
     * when fn_800A9E1C(m_player) succeeds. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);

    /* Allocates a ChaosBlast for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of ChaosBlast's behaviour record (lbl_804AF894). */
    static void fn_8007AC5C(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->field_0x74: sets m_flags bit 0 when event.field_0x0
     * == 0x5000. */
    void fn_8007ACA8(MotionEventArgs &event);

    /* 0x1C */ int m_state;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ float m_radius;
    /* 0x28 */ float m_timer;
};
CHECK_SIZEOF(ChaosBlast, 0x2C);

} // namespace Behavior
} // namespace Player

/* ChaosBlast's behaviour record (placeholder name, USA (GUPE8P) address 0x804AF894). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF894;

#endif
