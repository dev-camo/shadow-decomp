#ifndef GAME_PLAYERSHADOWSOUND_H
#define GAME_PLAYERSHADOWSOUND_H

#include "Game/SoundBase.h"
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Player::Shadow::Sound (class name and bases Player::SoundBase and Task from RTTI): Shadow's
 * sound task. It plays the entries of Shadow's sound table, with special cases for the indices
 * described below. Defined in Game/PlayerShadowSound.cpp. */
class Sound : public SoundBase {
  public:
    Sound(Task *parent, const boost::shared_ptr<PlayerBase> &player)
        : SoundBase(parent, player), field_0x38(0), field_0x3C(0) {}
    virtual ~Sound();
    /* Index 1: takes the weapon from the player's weapon component (its pointer at 0x238 must be
     * live: the virtual call is not checked) and, when that weapon is a Weapon::WeaponStickBase,
     * passes idOffset to the stick's virtual PlaySound, which adds its own base
     * (Weapon::WeaponStickBase::PlaySound 0x2005, Katana::PlaySound 0xE024). Then, for weapon
     * type 0x20, it requests an object of kind 11 from fn_8034DF48 with the player's field_0x54,
     * and for types 0x39 and 0x3A one of kind 0 (purpose unknown; the returned weak pointer is
     * dropped). An empty weapon or a failed stick cast skips all of this. Any other index plays
     * the entry of the table's first list with idOffset. */
    virtual void fn_80305CE4(int index, int idOffset);
    /* Index 15 increments field_0x38, the count of all index-15 calls, and tests its parity. When
     * bit 0x24 of the player's bit set at 0xA8 is set, it plays sound 0x8131 and, when the count is
     * even, also passes 0x1150 to AudioManager::PlaySerif. When the bit is clear, an even count
     * plays the table entry (sound 0x3023) and an odd count passes 0x1150 to
     * AudioManager::PlaySerif. Both branches share the count, so after one call with the bit clear
     * the next call with the bit set is even. Index 16 passes 1 to AudioManager::PlaySerif when its
     * count field_0x3C is even after the increment and 2 when it is odd. Index 17 passes 0x11 in
     * stage 710 and 3 elsewhere. Any other index plays the entry of the table's second list. */
    virtual void fn_80305CA8(int index);
    /* Requests the looped sound of entry index of the table's second list (fn_802DBC8C). */
    virtual UnkSoundHandle_801D3DC8 fn_80305C50(int index, void *owner);

    /* Creates the sound task and returns it, or null when the allocation fails (the constructor
     * is skipped then). The name and the pointer type are inferred, as for
     * Player::Npc::Sound::Create. */
    static SoundBase *Create(Task *parent, const boost::shared_ptr<PlayerBase> &player);

    /* The calls of index 15 and of index 16 (fn_80305CA8); each test uses the value after the
     * increment, and the increments assume the counts stay below INT_MAX. */
    /* 0x38 */ int field_0x38;
    /* 0x3C */ int field_0x3C;
};
CHECK_SIZEOF(Sound, 0x40);

} // namespace Shadow
} // namespace Player

#endif
