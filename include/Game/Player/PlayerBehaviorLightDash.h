#ifndef GAME_PLAYER_PLAYERBEHAVIORLIGHTDASH_H
#define GAME_PLAYER_PLAYERBEHAVIORLIGHTDASH_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
namespace Behavior {

/* Player::Behavior::LightDash (class name from RTTI): the player dashes along a row of rings, 0x5C
 * bytes in USA (GUPE8P), 0x60 bytes in Japan (GUPJ8P) and PAL (GUPP8P). m_lastDistance has its name
 * from the debug display of the E3 2005 prototype (G9SJ8P, 0x800A442C), which labels it "Last
 * Distance"; the other names are inferred. */
class LightDash : public Behavior {
  public:
    LightDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~LightDash();
    /* True when the player has the ability LightDash and its nearest target
     * (PlayerTargetBase::GetNearestTarget) has the flag 0x8, which rings have. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Starts the dash to the nearest target: plays STATE_JUMP_DASH and the loop sound 0xE and
     * starts a belt (Effect::StartBelt, width 5.0f) and the attack KIND_DASH. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also slows the player down. It keeps half of its speed, or more when the last two targets
     * were further apart (m_lastDistance). */
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Accelerates the player towards the target. Once it is there, the target's character gets a
     * UseCommand and the dash goes on to the next target (FindNextTarget). Requests Fall when there
     * is none and when something is in the way (IsPathClear). Outside the USA it also does so when
     * the player has hardly moved for more than a second. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Returns the nearest target with Status::LightDash within 45 degrees of direction, if it is
     * active and less than s_searchRange away, otherwise an empty pointer. The search starts a
     * little ahead of position. */
    boost::weak_ptr<Target> FindNextTarget(const Vector3 &position, const Vector3 &direction);
    /* Returns whether nothing solid is between the player and m_targetPos, apart from the bodies of
     * enemies and bosses (see IsPassableColli in the source file). */
    bool IsPathClear();

    /* 0x1C */ boost::weak_ptr<Target> m_target;
    /* 0x24 */ Vector3 m_dir; /* from the target before, or from the start, to m_target */
    /* 0x30 */ Vector3 m_targetPos;
    /* 0x3C */ float m_lastDistance; /* the length of that way; 0 for the first target */
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    /* 0x40 */ float m_stuckTimer; /* seconds for which the player has hardly moved */
    /* 0x44 */ AudioLoopHandle m_sound;
#else
    /* 0x40 */ AudioLoopHandle m_sound;
#endif
};
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
CHECK_SIZEOF_GC(LightDash, 0x60);
#else
CHECK_SIZEOF_GC(LightDash, 0x5C);
#endif
CHECK_SIZEOF_PS2(LightDash, 0x90);

extern const BehaviorDesc g_lightDashBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
