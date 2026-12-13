#ifndef GAME_PLAYERCHARACOLLIMOVE_H
#define GAME_PLAYERCHARACOLLIMOVE_H

#include "Game/CharaColliMoveArgs.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {
class UnkCharaColliMoveRecord_803334A4;
} // namespace Vehicle

namespace Player {

class PlayerBase;

/* Player::CharaColliMove (class name from RTTI at USA (GUPE8P) 0x804B149C, with Task as its only
 * base): tracks the moving collision surface the player is riding and applies its frame-to-frame
 * transform to the player via a configurable callback. */
class CharaColliMove : public Task {
  public:
    class Impl;

    CharaColliMove(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* Returns a copy of the cached riding velocity (USA (GUPE8P) 0x800940D0). */
    Fn8040Vector3 fn_800940D0() const;
    /* Returns the active collision-move record (USA (GUPE8P) 0x800940F8). */
    Vehicle::UnkCharaColliMoveRecord_803334A4 *fn_800940F8();
    /* Clears the active record by passing a default-constructed record to fn_8009414C (0x80094104).
     */
    void fn_80094104();
    /* Updates the active collision-move record, sending LeaveCommand / RideCommand when the ridden
     * CharInfo changes (USA (GUPE8P) 0x8009414C). */
    void fn_8009414C(const Vehicle::UnkCharaColliMoveRecord_803334A4 &record);
    /* Restores the default move callback (USA (GUPE8P) 0x800946BC). */
    void fn_800946BC();
    /* Replaces the move callback (USA (GUPE8P) 0x800949E4). */
    void fn_800949E4(const CharaColliMoveCallback &callback);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(CharaColliMove, 0x30);

} // namespace Player

extern "C" {
/* Creates a Player::CharaColliMove task for player under parent (USA (GUPE8P) 0x80094088). */
void fn_80094088(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
}

#endif
