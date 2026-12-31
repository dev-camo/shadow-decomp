/* Player::Npc::Sound (class name from RTTI): a character's sound task driven by a sound table
 * ("Npc" read as non-player character, inferred). Each slot passes its table on to the
 * Player::SoundBase function that plays or starts the requested entry only when that entry is
 * used; otherwise the slot that returns a handle returns a default-constructed one. File name
 * inferred from the class. The methods below are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/Npc/NpcSound.h"

namespace Player {
namespace Npc {

Sound::~Sound() {}

void Sound::PlayMotionSound(int index, int idOffset) {
    if (m_table->motionSounds[index].isUsed) {
        PlayMotionFromTable(m_table, index, idOffset);
    }
}

void Sound::PlaySound(int index) {
    if (m_table->actionSounds[index].isUsed) {
        PlayActionFromTable(m_table, index);
    }
}

AudioLoopHandle Sound::PlayLoopSound(int index, void *owner) {
    if (m_table->actionSounds[index].isUsed) {
        return PlayLoopFromTable(m_table, index, owner);
    }
    return AudioLoopHandle();
}

SoundBase *Sound::Create(Task *parent, const boost::shared_ptr<PlayerBase> &player,
                         const SoundTable *table) {
    return new Sound(parent, player, table);
}

} // namespace Npc
} // namespace Player
