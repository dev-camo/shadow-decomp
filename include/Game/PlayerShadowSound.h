#ifndef GAME_PLAYERSHADOWSOUND_H
#define GAME_PLAYERSHADOWSOUND_H

#include "Game/SoundBase.h"
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Player::Shadow::Sound (class name and bases Player::SoundBase and Task from RTTI): Shadow's
 * sound task. It plays the entries of Shadow's sound table, with special cases for the indices
 * described below. Member names are inferred. Defined in Game/PlayerShadowSound.cpp. */
class Sound : public SoundBase {
  public:
    Sound(Task *parent, const boost::shared_ptr<PlayerBase> &player)
        : SoundBase(parent, player), m_damageSoundCount(0), m_deadSoundCount(0) {}
    virtual ~Sound();
    /* Index 1: takes the weapon from the player's weapon component (its m_weapon must be live: the
     * virtual call is not checked) and, when that weapon is a Weapon::WeaponStickBase, passes
     * idOffset to the stick's virtual PlaySound, which adds its own base
     * (Weapon::WeaponStickBase::PlaySound SE_WV05_SWISH1, Katana::PlaySound SE_SY36_KATANA1).
     * Then, for the dark hammer, it requests an object of kind 11 from fn_8034DF48 with the
     * player's m_userID, and for the two katanas one of kind 0 (purpose unknown; the returned weak
     * pointer is dropped). An empty weapon or a failed stick cast skips all of this. Any other
     * index plays the entry of the table's motionSounds list with idOffset. */
    virtual void PlayMotionSound(int index, int idOffset);
    /* Index 15 (PlayerBehaviorDamage) increments m_damageSoundCount and tests its parity. When the
     * status bit Super is set, it plays SE_ZH049_SSD_DAMAGE and, when the count is even, also
     * passes 0x1150 to AudioManager::PlaySerif. When the bit is clear, an even count plays the
     * table entry (SE_SD35_VOICE6) and an odd count passes 0x1150 to AudioManager::PlaySerif. Both
     * branches share the count, so after one call with the bit clear the next call with the bit
     * set is even. Index 16 (PlayerBehaviorDead) passes 1 to AudioManager::PlaySerif when
     * m_deadSoundCount is even after the increment and 2 when it is odd. Index 17
     * (PlayerBehaviorDead) passes 0x11 in stage 710 and 3 elsewhere. Any other index plays the
     * entry of the table's actionSounds list. */
    virtual void PlaySound(int index);
    /* Requests the looped sound of entry index of the table's actionSounds list
     * (PlayLoopFromTable). */
    virtual AudioLoopHandle PlayLoopSound(int index, void *owner);

    /* Creates the sound task and returns it, or null when the allocation fails (the constructor
     * is skipped then). The name and the pointer type are inferred, as for
     * Player::Npc::Sound::Create. */
    static SoundBase *Create(Task *parent, const boost::shared_ptr<PlayerBase> &player);

    /* Call counts for index 15 (damage) and index 16 (death) in PlaySound; each test uses the
     * value after the increment, and the increments assume the counts stay below INT_MAX. */
    /* 0x38 */ int m_damageSoundCount;
    /* 0x3C */ int m_deadSoundCount;
};
CHECK_SIZEOF(Sound, 0x40);

} // namespace Shadow
} // namespace Player

#endif
