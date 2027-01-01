#ifndef GAME_PLAYER_PLAYERBEHAVIORDARKSPIN_H
#define GAME_PLAYER_PLAYERBEHAVIORDARKSPIN_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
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

/* Player::Behavior::InitializeArgsDarkSpin (class name from RTTI): the arguments for DarkSpin, 0x10
 * bytes. DarkSpinCommand builds them. */
class InitializeArgsDarkSpin : public InitializeArgs {
  public:
    InitializeArgsDarkSpin(const Path &path) : InitializeArgs(Type::DarkSpin), m_path(path) {}
    virtual ~InitializeArgsDarkSpin() {}

    /* 0x8 */ Path m_path;
};
CHECK_SIZEOF(InitializeArgsDarkSpin, 0x10);

/* Player::Behavior::DarkSpin (class name from RTTI): the player spins along a path
 * (Path::KIND_DARK_SPIN), 0x68 bytes. m_speed and m_pathUp have their names from the debug display
 * of the E3 2005 prototype (G9SJ8P, 0x80097D64), which labels them "Speed" and "PathUp"; the other
 * names are inferred. */
class DarkSpin : public Behavior {
  public:
    enum Mode { MODE_START = 0, MODE_MOVE, MODE_END };

    DarkSpin(const boost::shared_ptr<PlayerBase> &player);
    virtual ~DarkSpin();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsDarkSpin. The player keeps its speed and plays STATE_SPIN and the loop
     * sound 0x1E. Its input is ignored until Finalize. In Japan (GUPJ8P) and PAL (GUPP8P) this also
     * resets the status bit IgnoreSearchPathUntilLeft. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also sets the status bit IgnoreSearchPathUntilLeft and turns the player upright. */
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode: MODE_START starts the effect, MODE_MOVE lasts until the end of the path, and
     * MODE_END ends the effect and the loop sound, plays the sound 0x1F and requests Jump along the
     * path's up vector. The effect is hidden as long as the player is. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Brings m_speed closer to s_maxSpeed and moves the player along the path. Its velocity follows
     * from the distance moved. Returns false at the end of the path. */
    bool MoveAlongPath(float dt);
    /* Takes the player's position and rotation from its place on the path. */
    void UpdateTransform(float dt);
    /* Starts COMMON_EFFECT_DARK_SPIN_PATH at NODE_EFFECT, unless it exists already. */
    void StartEffect();
    void StopEffect();

    /* 0x1C */ AudioLoopHandle m_sound;
    /* 0x38 */ Vector3 m_pathUp;
    /* 0x44 */ Vector3 m_forward;
    /* 0x50 */ Path m_path;
    /* 0x58 */ float m_speed; /* units a second */
    /* 0x5C */ Mode m_mode;
    /* 0x60 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF_GC(DarkSpin, 0x68);
CHECK_SIZEOF_PS2(DarkSpin, 0x90);

extern const BehaviorDesc g_darkSpinBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
