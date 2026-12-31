#ifndef GAME_PLAYER_SOUNDBASE_H
#define GAME_PLAYER_SOUNDBASE_H

#include "Game/System/Task.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Player {
class PlayerBase;

/* One entry of a character sound table (0x18 bytes, the stride with which the lists are indexed;
 * struct and member names inferred). Player::SoundBase reads isUsed, variantCount, soundId and
 * serifId (0x802DBBE0, 0x802DBC8C); neither SoundBase nor Player::Npc::Sound reads isOneShot or
 * field_0x8. */
struct SoundEntry {
    /* Whether the entry is used (0 or 1 in the tables). */
    /* 0x00 */ bool isUsed;
    /* 0 for a looping sound, 1 for the others (name inferred). The North American Xbox release
     * checks it: "id[%d] is not LoopSE" when PlayLoopFromTable gets another sound (0xA2860),
     * "Sound is LoopSE" when PlayEntry gets a looping one (0xA2A40). */
    /* 0x04 */ u32 isOneShot;
    /* 0x08 */ u32 field_0x8;
    /* When positive, a value taken from Player::SoundBase::m_variantCounter is added to soundId:
     * the counter modulo variantCount in PlayEntry (0x802DBBE0), and the counter ANDed with
     * variantCount in PlayLoopFromTable (0x802DBC8C). Only entry 2 of motionSounds uses a
     * non-zero value (2) in the character tables. */
    /* 0x0C */ int variantCount;
    /* The sound id; no sound is started when it is negative. */
    /* 0x10 */ s32 soundId;
    /* Passed to AudioManager::PlaySerif in PlayEntry (0x802DBBE0) when it is not negative. The
     * two ids are s32 and not int like variantCount: serifId is read again after its test (USA
     * (GUPE8P) 0x802DBC68), while the compiler reuses an int that it has just tested. */
    /* 0x14 */ s32 serifId;
};
CHECK_SIZEOF(SoundEntry, 0x18);

/* A character's sound table (struct and member names inferred): pairs an 11-entry motionSounds
 * list (played by PlayMotionSound with an id offset) with a 32-entry actionSounds list (played by
 * PlaySound or requested as a loop by PlayLoopSound). The tables are read-only data in .sdata2
 * (0x805F8F90-0x805F8FF8) and their lists are in .rodata. */
struct SoundTable {
    /* 0x0 */ const SoundEntry *motionSounds;
    /* 0x4 */ const SoundEntry *actionSounds;
};
CHECK_SIZEOF(SoundTable, 0x8);

/* Player::SoundBase (class name from RTTI; base Task): the base of a character's sound task.
 * Player::Npc::Sound and Player::Shadow::Sound (class names and bases from RTTI) implement the
 * three pure slots with their own sound tables. The constructor (0x802DBDF0) stores the class name
 * "Sound", copies the player, stores the new task in the player's m_sound and clears
 * m_variantCounter; the destructor (0x802DBD7C) clears that word of the player again. The method
 * names and m_variantCounter are inferred from the implementations and callers. The size is 0x38:
 * Task's 64-bit member gives the class 8-byte alignment, and both subclasses start their own
 * members at 0x38. */
class SoundBase : public Task {
  public:
    SoundBase(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~SoundBase();
    /* Pure; called from PlayerMotion on MOTION_EVENT_SOUND_FRAME. The subclasses differ:
     * Player::Shadow::Sound's implementation (USA (GUPE8P) 0x802DBA38) handles index 1 specially
     * for stick weapons. Npc: plays entry index of its table's motionSounds list when that entry is
     * used (the index and id offset types and the void return are inferred). */
    virtual void PlayMotionSound(int index, int idOffset) = 0;
    /* Pure; called from player behaviours, effects, GetItemCommand, Player::Control::UserInput and
     * ThrowHeldObject. Player::Shadow::Sound's implementation (0x802DB8B4) handles indices 15, 16
     * and 17 specially, e.g. index 16 plays serif 1 or 2 without its table entry. Npc: plays entry
     * index of its table's actionSounds list when that entry is used (the index type and the void
     * return are inferred). */
    virtual void PlaySound(int index) = 0;
    /* Pure. Npc: through PlayLoopFromTable, requests the looped sound of entry index of its
     * table's actionSounds list and returns its handle when that entry is used, otherwise returns
     * a default-constructed handle (the index and owner types are inferred; callers pass
     * themselves as owner). */
    virtual AudioLoopHandle PlayLoopSound(int index, void *owner) = 0;

  protected:
    /* When entry index of the table's actionSounds list is used and its soundId is not negative,
     * requests a looped-sound handle for that id through PlayLoop with owner and returns it;
     * otherwise returns a default-constructed handle. The id, with m_variantCounter ANDed with
     * variantCount added when that is positive, is truncated to 16 bits: a final id of 0xFFFF
     * also gives the default handle, and any other id adds the handle to the list that
     * AudioLoopManagerTask processes each frame (see PlayLoop). Behaviour inferred from its
     * body. */
    AudioLoopHandle PlayLoopFromTable(const SoundTable *table, int index, void *owner);
    /* Play entry index of the table's actionSounds list, with idOffset 0, and of its motionSounds
     * list, with idOffset (behaviour inferred from their bodies, through PlayEntry; the void
     * returns are inferred: no caller reads r3). */
    void PlayActionFromTable(const SoundTable *table, int index);
    void PlayMotionFromTable(const SoundTable *table, int index, int idOffset);
    /* Plays entry when it is not null and used: its sound (AudioManager::Play) when soundId is
     * not negative, the id being entry->soundId plus idOffset, plus m_variantCounter modulo
     * variantCount when that is positive, all truncated to 16 bits; then, when serifId is not
     * negative, passes it to AudioManager::PlaySerif (behaviour inferred from its body). */
    void PlayEntry(const SoundEntry *entry, int idOffset);

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* Cleared by the constructor. PlayEntry and PlayLoopFromTable increment it for a used entry
     * with a non-negative soundId and a positive variantCount, before they call the sound manager
     * (the increment does not depend on what the call returns), and add its value before the
     * increment to the id: PlayEntry its signed remainder by variantCount, PlayLoopFromTable its
     * bitwise AND with variantCount (behaviour inferred from their bodies). */
    /* 0x30 */ int m_variantCounter;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is unrecovered:
     * the constructor stores the task in the player's m_sound and the destructor clears that, so a
     * memberwise copy would leave the player pointing at the original and either destructor would
     * clear the other's registration. Declared and not defined. */
    SoundBase(const SoundBase &);
    SoundBase &operator=(const SoundBase &);
};
CHECK_SIZEOF(SoundBase, 0x38);

} // namespace Player

#endif
