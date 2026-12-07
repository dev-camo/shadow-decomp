#ifndef GAME_PLAYERBEHAVIORDARKSPIN_H
#define GAME_PLAYERBEHAVIORDARKSPIN_H

#include "Game/PlayerBehavior.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsDarkSpin (class name from RTTI at 0x804B1BA8, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for DarkSpin (id 0x13),
 * 0x10 bytes. DarkSpin::fn_802EB4B8 reads field_0x8 as the UnkHandle_800ABCE8 to copy. */
class InitializeArgsDarkSpin : public InitializeArgs {
  public:
    InitializeArgsDarkSpin(const UnkHandle_800ABCE8 &handle)
        : InitializeArgs(0x13), field_0x8(handle) {}
    virtual ~InitializeArgsDarkSpin() {}

    /* 0x8 */ UnkHandle_800ABCE8 field_0x8;
};
CHECK_SIZEOF(InitializeArgsDarkSpin, 0x10);

/* Player::Behavior::DarkSpin (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player dark-spin path-following behaviour with id 0x13 (0x68 bytes). Parameter and private
 * member names are inferred. */
class DarkSpin : public Behavior {
  public:
    /* Leaves m_speed and m_state uninitialized; fn_802EB4B8() must run before Update(). */
    DarkSpin(const boost::shared_ptr<PlayerBase> &player);
    virtual ~DarkSpin();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters DarkSpin: args must be an InitializeArgsDarkSpin (static_cast); copies the path
     * handle, starts the loop sound, and initializes m_speed and m_state = 0 (required before
     * Update() reads m_state). m_player and its field_0x230 (PlayerMotion) and field_0x240
     * (SoundBase) must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits DarkSpin: restores player flags/pitch-roll, releases m_handle, stops m_sound and
     * m_effect. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Requires fn_802EB4B8() to have initialized m_state before the first call. Advances the
     * 3-state DarkSpin loop (0: start effect and move to 1; 1: advance along m_handle and move to
     * 2 when finished; 2: play sound 0x1F, stop m_sound and m_effect, and request Jump via
     * fn_800A7F14 -- if the executer declines, m_state remains 2 and a later Update() can repeat
     * this completion path) and mirrors m_player->fn_80073A20() onto m_effect's ELEMENT_FLAG_8 on
     * states other than 2. m_player, m_player->field_0x22C, m_player->field_0x23C, and
     * m_player->field_0x240 must be non-null when reached (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a DarkSpin for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty behaviour-record init callback (field_0x4 of lbl_804AFACC). */
    static void fn_8007D030(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Advances m_speed toward the target speed, steps m_handle by dt * m_speed, updates player
     * position/rotation via fn_8007D164, and writes player velocity when !fn_8000A950(dt). */
    bool fn_8007D1DC(float dt);
    /* Samples position/forward/up from m_handle and writes player position and rotation. */
    void fn_8007D164(float dt);
    /* Starts effect 0x5E on m_player->field_0x23C if m_effect is expired. */
    void fn_8007D0FC();
    /* Requests stop on m_effect and resets the weak pointer if not expired. */
    void fn_8007D080();

    /* 0x1C */ UnkSoundHandle_801D3DC8 m_sound;
    /* 0x38 */ Fn8040Vector3 m_up;
    /* 0x44 */ Fn8040Vector3 m_forward;
    /* 0x50 */ UnkHandle_800ABCE8 m_handle;
    /* 0x58 */ float m_speed;
    /* 0x5C */ int m_state;
    /* 0x60 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(DarkSpin, 0x68);

} // namespace Behavior
} // namespace Player

/* DarkSpin's behaviour record (placeholder name, USA GUPE8P address 0x804AFACC). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFACC;

#endif
