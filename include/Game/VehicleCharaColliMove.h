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
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {

class TVehicleBase;

/* The 0xA4-byte object that Vehicle::CharaColliMove's constructor allocates and constructs with
 * the vehicle (0x80335588) and keeps at 0x28 (placeholder name). Its layout is not mapped. */
class UnkCharaColliMoveObject_80335588;

/* The record at 0x74 of the object at 0x28 (placeholder name): a flag byte at 0x0, a weak pointer
 * to a character info at 0x4 and one to a CharaColliBase at 0xC (constructor USA (GUPE8P)
 * 0x803334A4, destructor 0x80333448), and a word at 0x14 that the constructor clears. The complete
 * size is not known. */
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
    /* 0x14 */ u32 field_0x14;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCharaColliMoveRecord_803334A4, 0x18);

/* Vehicle::CharaColliMove (class name from RTTI, with Task as its only base): a task that the
 * vehicle type table's creation function (fn_801B48D4) creates for each new vehicle. The layout
 * comes from its constructor (0x80335398) and destructor (0x803352B0). Its update (0x8033528C)
 * calls fn_80335418 with the object at 0x28, without dt. */
class CharaColliMove : public Task {
  public:
    CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* Returns a copy of the vector at 0x98 of the object at 0x28 (0x80334DA8). */
    Fn8040Vector3 fn_80334DA8();
    /* Returns the record at 0x74 of the object at 0x28 (0x80334DD0). */
    UnkCharaColliMoveRecord_803334A4 *fn_80334DD0();
    /* Passes a default-constructed record to fn_80334E24 (0x80334DDC). */
    void fn_80334DDC();
    /* Compares the character info that the record refers to with the one that the weak pointer
     * at 0x78 of the object at 0x28 refers to and, when they are the same, passes the record to
     * fn_803331B0 of the record at 0x74 (0x80334E24; behaviour from the start of its body only). */
    void fn_80334E24(const UnkCharaColliMoveRecord_803334A4 &record);
    /* Assigns callback to the callback at 0x8 of the object at 0x28 (0x80335264). */
    void fn_80335264(const CharaColliMoveCallback &callback);

    /* 0x28 */ boost::scoped_ptr<UnkCharaColliMoveObject_80335588> field_0x28;
};
CHECK_SIZEOF(Vehicle::CharaColliMove, 0x30);

} // namespace Vehicle

namespace SonicteamUSA {
namespace System {
namespace Range {
class RangeBase;
} // namespace Range
} // namespace System
} // namespace SonicteamUSA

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
