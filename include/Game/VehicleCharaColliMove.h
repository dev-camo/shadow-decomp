#ifndef GAME_VEHICLECHARACOLLIMOVE_H
#define GAME_VEHICLECHARACOLLIMOVE_H

#include "Game/CharaColliMoveArgs.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Range {
class RangeBase;
} // namespace Range
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {

class TVehicleBase;

/* The record at 0x74 of the object at 0x28 (placeholder name): a flag byte at 0x0, a weak pointer
 * to a character info at 0x4 and one to a CharaColliBase at 0xC (constructor USA (GUPE8P)
 * 0x803334A4, destructor 0x80333448), and the hit's range at 0x14, which the constructor clears.
 * The complete size is not known. */
class UnkCharaColliMoveRecord_803334A4 {
  public:
    /* Clears field_0x0, default-constructs both weak pointers, and clears field_0x14 (USA (GUPE8P)
     * 0x803334A4; behaviour from its body). */
    UnkCharaColliMoveRecord_803334A4();
    /* Destroys field_0xC and field_0x4 (USA (GUPE8P) 0x80333448; behaviour from its body). */
    ~UnkCharaColliMoveRecord_803334A4();
    /* Copies info into field_0x4, resets field_0xC, and clears field_0x14 and field_0x0 (USA
     * (GUPE8P) 0x803333A4; behaviour from its body). */
    void fn_803333A4(const boost::weak_ptr<CharInfo> &info);
    /* False when the flag byte is set and the weak pointer at 0xC has expired; otherwise whether
     * the weak pointer at 0x4 has not expired (USA (GUPE8P) 0x803333E8; behaviour from its
     * body). */
    bool fn_803333E8() const;

    /* 0x00 */ u8 field_0x0;
    /* 0x04 */ boost::weak_ptr<CharInfo> field_0x4;
    /* 0x0C */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> field_0xC;
    /* 0x14 */ SonicteamUSA::System::Range::RangeBase *field_0x14;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCharaColliMoveRecord_803334A4, 0x18);

/* Vehicle::CharaColliMove (class name from RTTI, with Task as its only base): a task that the
 * vehicle type table's creation function (fn_801B48D4) creates for each new vehicle. It tracks the
 * moving collision surface the vehicle rides and applies its frame-to-frame transform to the
 * vehicle through a replaceable callback, like Player::CharaColliMove does for the player. */
class CharaColliMove : public Task {
  public:
    class Impl;

    CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* Returns a copy of the cached riding velocity (0x80334DA8). */
    Fn8040Vector3 fn_80334DA8() const;
    /* Returns the active collision-move record (0x80334DD0). */
    UnkCharaColliMoveRecord_803334A4 *fn_80334DD0();
    /* Passes a default-constructed record to fn_80334E24 (0x80334DDC). */
    void fn_80334DDC();
    /* Makes record the active collision-move record, sending LeaveCommand / RideCommand when the
     * ridden CharInfo changes (0x80334E24). */
    void fn_80334E24(const UnkCharaColliMoveRecord_803334A4 &record);
    /* Restores the default move callback (0x803350C4). */
    void fn_803350C4();
    /* Replaces the move callback (0x80335264). */
    void fn_80335264(const CharaColliMoveCallback &callback);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(Vehicle::CharaColliMove, 0x30);

} // namespace Vehicle

extern "C" {
/* Clears a collision-move record (USA (GUPE8P) 0x80333314). */
void fn_80333314(Vehicle::UnkCharaColliMoveRecord_803334A4 *record);
/* Stores a hit CharInfo, CharaColliBase, and range into a collision-move record (USA (GUPE8P)
 * 0x80333354). */
void fn_80333354(Vehicle::UnkCharaColliMoveRecord_803334A4 *record,
                 const boost::weak_ptr<CharInfo> &info,
                 const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &colli,
                 SonicteamUSA::System::Range::RangeBase *range);
}

#endif
