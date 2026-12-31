#ifndef GAME_PLAYER_PLAYERPATH_H
#define GAME_PLAYER_PLAYERPATH_H

#include "Game/Path/PathDirection.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
struct Vector3;

namespace SonicteamUSA {
namespace System {
class PathCtrl;
} // namespace System
} // namespace SonicteamUSA

namespace Player {

class PathImpl;
class PlayerBase;

/* A path that a player follows, and the player's place on it. The class name is inferred from the
 * one of its implementation, Player::PathImpl (RTTI): the game's other classes with an
 * implementation are named like that (GiMissionTarget and GiMissionTargetImpl, for example). The
 * names of the members and functions are inferred.
 *
 * A path is empty until it is searched for or made from a PathCtrl. Copies share the
 * implementation, and with it the place on the path. */
class Path {
  public:
    /* What kind of path a search found. It is an enumeration in the original: the PS2 release
     * (SLUS-21261) keeps it in one byte (0x3AD12C). The enumerators are inferred from what the
     * player does with the paths. */
    enum Kind {
        KIND_NONE,
        KIND_LOOP,         /* the controller sends a SetLoopPathCommand */
        KIND_GRIND,        /* the controller sends a GrindCommand */
        KIND_GRIND_DAMAGE, /* the same, but the rail hurts the player */
        KIND_DARK_SPIN,    /* the action button sends a DarkSpinCommand */
        KIND_CHAOS_CONTROL /* only SearchChaosControlPath finds it */
    };

    Path();
    /* The path of pathCtrl, for the player that character is; empty when it is another character.
     * direction is the one that PathManager::FindNearestPath stored for pathCtrl. */
    Path(const boost::weak_ptr<CharInfo> &character, SonicteamUSA::System::PathCtrl *pathCtrl,
         PathDirection direction);
    /* Defined in the file, not here: it stands among the class's other functions (0x800ABC9C in USA
     * (GUPE8P)), although its first caller is earlier in the link. */
    ~Path();

    /* True unless the path is empty. */
    bool IsValid() const {
        return m_impl.get() != 0;
    }
    /* Makes the path empty. */
    void Reset() {
        m_impl.reset();
    }

    /* The three searches make the implementation for the player if there is none. They go to the
     * place on the path that is nearest to where they search.
     *
     * SearchChaosControlPath looks for the path that Chaos Control takes through the stage and
     * returns whether there is one. The others look for a path of any other kind and return its
     * kind: SearchAt at a position, within a radius; SearchAtPlayer at the player. Unless acceptAny
     * is set, they only take a path that does not begin or end at that place, and a rail or a Dark
     * Spin path only when it is at most one meter away. */
    bool SearchChaosControlPath(const boost::shared_ptr<PlayerBase> &player);
    Kind SearchAt(const boost::shared_ptr<PlayerBase> &player, const Vector3 &position,
                  const Vector3 &direction, float radius, bool acceptAny);
    Kind SearchAtPlayer(const boost::shared_ptr<PlayerBase> &player);

    /* Goes to the place that is nearest to the player and keeps the direction of travel. Returns
     * false when the path is out of the player's reach. */
    bool MoveToPlayer(const boost::shared_ptr<PlayerBase> &player);
    /* The same, but takes the direction of travel that fits the player's facing. The path must not
     * be empty (unchecked). */
    void AlignToPlayer();
    /* The kind that the last search found, KIND_NONE for an empty path. */
    Kind GetKind();
    /* Moves along the path. Returns false at its end and for an empty path. */
    bool Move(float distance);
    /* Stores the place on the path and its forward and up directions; any of the pointers may be
     * null. Stores nothing for an empty path. */
    void GetTransform(Vector3 *position, Vector3 *forward, Vector3 *up) const;
    /* Whether the directions are blended between two points of the path or are those of the point
     * before. */
    void SetRotationBlend(bool blend);

  private:
    void CreateImpl(const boost::shared_ptr<PlayerBase> &player);

    /* 0x0 */ boost::shared_ptr<PathImpl> m_impl;
};
CHECK_SIZEOF(Path, 0x8);

} // namespace Player

#endif
