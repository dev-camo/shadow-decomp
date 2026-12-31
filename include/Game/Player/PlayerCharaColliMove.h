#ifndef GAME_PLAYER_PLAYERCHARACOLLIMOVE_H
#define GAME_PLAYER_PLAYERCHARACOLLIMOVE_H

#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharaColliMoveRecord;

namespace Player {

class PlayerBase;

/* Player::CharaColliMove (class name from RTTI at USA (GUPE8P) 0x804B149C, with Task as its only
 * base): tracks the moving collision surface the player is riding and applies its frame-to-frame
 * transform to the player via a configurable callback. */
class CharaColliMove : public Task {
  public:
    class Impl;

    /* Creates the task for player under parent (name inferred). */
    static void Create(Task *parent, const boost::shared_ptr<PlayerBase> &player);

    CharaColliMove(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* The names of these functions are inferred. */

    /* Returns the velocity with which the callback moved the player in the last update. */
    Vector3 GetVelocity() const;
    /* Returns the record of what the player stands on. */
    CharaColliMoveRecord *GetRecord();
    /* Sets an empty record: the player stands on nothing that moves. */
    void ClearRecord();
    /* Sets the record. When it refers to another character info than before, sends a LeaveCommand
     * to the old one and a RideCommand to the new one. */
    void SetRecord(const CharaColliMoveRecord &record);
    /* Sets the callback that moves the player along; ResetCallback sets the default one. */
    void ResetCallback();
    void SetCallback(const CharaColliMoveCallback &callback);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(CharaColliMove, 0x30);

} // namespace Player

#endif
