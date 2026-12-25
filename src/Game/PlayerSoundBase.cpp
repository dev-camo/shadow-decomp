/* Player::SoundBase (class name from RTTI): the base of a character's sound task, which plays the
 * entries of a sound table. File name inferred from the class. The methods below are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SoundBase.h"
#include "Game/PlayerBase.h"
#include "Game/AudioManager.h"

namespace Player {

/* player must hold a live player: the constructor registers the task in its word at 0x240 and the
 * destructor clears that word, so the player must outlive the task. */
SoundBase::SoundBase(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_name = "Sound";
    m_player->field_0x240 = this;
    m_variantCounter = 0;
}

SoundBase::~SoundBase() {
    m_player->field_0x240 = 0;
}

/* index is not checked in either list: it must be within the list of the table that the caller
 * passes. */
void SoundBase::PlayMotionFromTable(const SoundTable *table, int index, int idOffset) {
    PlayEntry(&table->motionSounds[index], idOffset);
}

void SoundBase::PlayActionFromTable(const SoundTable *table, int index) {
    PlayEntry(&table->actionSounds[index], 0);
}

AudioLoopHandle SoundBase::PlayLoopFromTable(const SoundTable *table, int index, void *owner) {
    const SoundEntry *entry = &table->actionSounds[index];
    if (entry->isUsed && entry->soundId >= 0) {
        u16 id = entry->soundId;
        if (entry->variantCount > 0) {
            id = id + (m_variantCounter++ & entry->variantCount);
        }
        return PlayLoop(id, owner);
    }
    return AudioLoopHandle();
}

/* The sound id is truncated to 16 bits. For an entry with a positive variantCount,
 * m_variantCounter is incremented before the sound manager is called, so it counts attempts even
 * when the manager rejects the id; the signed remainder of its value before the increment (divw at
 * USA (GUPE8P) 0x802DBC28) is added to the id. The variant is in [0, variantCount) only while the
 * counter is not negative, and the increment assumes the counter stays below INT_MAX. */
void SoundBase::PlayEntry(const SoundEntry *entry, int idOffset) {
    if (entry != 0 && entry->isUsed) {
        if (entry->soundId >= 0) {
            u16 id = entry->soundId + idOffset;
            if (entry->variantCount > 0) {
                id = id + m_variantCounter++ % entry->variantCount;
            }
            /* Matching workaround: the conversion of id, already a u16, stands in for an
             * unrecovered int-typed step (an inline parameter or another expression). The
             * original truncates id again after the manager call (clrlwi at USA (GUPE8P)
             * 0x802DBC48); passing id plainly gives mr there (measured), while PlayLoopFromTable
             * passes its u16 id plainly (mr at 0x802DBCF0). A copy of id in an int variable gives
             * the same code. Revisit when another caller of this shape shows the original form. */
            AudioManager::Instance()->Play(static_cast<u16>(id), 0, 0);
        }
        if (entry->serifId >= 0) {
            AudioManager::Instance()->PlaySerif(entry->serifId, -1, -1);
        }
    }
}

} // namespace Player
