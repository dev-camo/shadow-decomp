#ifndef GAME_PLAYERBEHAVIORDARKSPIN_H
#define GAME_PLAYERBEHAVIORDARKSPIN_H

#include "Game/PlayerBehavior.h"
#include "Game/PlayerPath.h"
#include "Game/AudioLoopHandle.h"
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
 * Player::Behavior::InitializeArgs as its only base): the arguments for DarkSpin, 0x10 bytes: the
 * path. */
class InitializeArgsDarkSpin : public InitializeArgs {
  public:
    InitializeArgsDarkSpin(const Path &path) : InitializeArgs(Type::DarkSpin), m_path(path) {}
    virtual ~InitializeArgsDarkSpin() {}

    /* 0x8 */ Path m_path;
};
CHECK_SIZEOF(InitializeArgsDarkSpin, 0x10);

/* Player::Behavior::DarkSpin (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player dark-spin path-following behaviour (0x68 bytes). m_speed and m_pathUp have their names
 * from the debug display of the E3 2005 prototype (G9SJ8P, 0x80097D64), which labels them "Speed"
 * and "PathUp"; the other names are inferred. */
class DarkSpin : public Behavior {
  public:
    /* Leaves m_speed and m_mode uninitialized; Initialize() must run before Update(). */
    DarkSpin(const boost::shared_ptr<PlayerBase> &player);
    virtual ~DarkSpin();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters DarkSpin: args must be an InitializeArgsDarkSpin (static_cast); copies the path,
     * starts the loop sound, and initializes m_speed and m_mode = 0 (required before Update()
     * reads m_mode). m_player and its m_motion (PlayerMotion) and m_sound (SoundBase) must be
     * non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits DarkSpin: restores player flags/pitch-roll, releases m_path, stops m_sound and
     * m_effect. m_player must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Empty override. */
    virtual void OnCommand(CharCommand *command);
    /* Requires Initialize() to have initialized m_mode before the first call. Advances the 3-state
     * DarkSpin loop (0: start effect and move to 1; 1: advance along m_path and move to 2 when
     * finished; 2: play sound 0x1F, stop m_sound and m_effect, and request Jump via
     * Executer::ChangeBehavior -- if the executer declines, m_mode remains 2 and a later Update()
     * can repeat this completion path) and mirrors m_player->IsHidden() onto m_effect's
     * ELEMENT_FLAG_8 on states other than 2. m_player, m_player->m_executer, m_player->m_effect,
     * and m_player->m_sound must be non-null when reached (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates a DarkSpin for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Advances m_speed toward the target speed, steps m_path by dt * m_speed, updates player
     * position/rotation via fn_8007D164, and writes player velocity when !fn_8000A950(dt). */
    bool fn_8007D1DC(float dt);
    /* Samples position/forward/up from m_path and writes player position and rotation. */
    void fn_8007D164(float dt);
    /* Starts effect 0x5E on m_player->m_effect if m_effect is expired. */
    void fn_8007D0FC();
    /* Requests stop on m_effect and resets the weak pointer if not expired. */
    void fn_8007D080();

    /* 0x1C */ AudioLoopHandle m_sound;
    /* 0x38 */ Vector3 m_pathUp;
    /* 0x44 */ Vector3 m_forward;
    /* 0x50 */ Path m_path;
    /* 0x58 */ float m_speed;
    /* 0x5C */ int m_mode;
    /* 0x60 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(DarkSpin, 0x68);

extern const BehaviorDesc g_darkSpinBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
