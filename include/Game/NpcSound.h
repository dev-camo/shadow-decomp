#ifndef GAME_NPCSOUND_H
#define GAME_NPCSOUND_H

#include "Game/SoundBase.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Player::Npc::Sound (class name from RTTI; bases Player::SoundBase and Task): a character's sound
 * task that plays the entries of the sound table it is created with ("Npc" read as non-player
 * character, inferred). */
class Sound : public SoundBase {
  public:
    Sound(Task *parent, const boost::shared_ptr<PlayerBase> &player,
          const UnkSoundTable_805F8F90 *table)
        : SoundBase(parent, player), m_table(table) {}
    virtual ~Sound();
    virtual void fn_80305CE4(int index, int idOffset);
    virtual void fn_80305CA8(int index);
    virtual UnkSoundHandle_801D3DC8 fn_80305C50(int index, void *owner);

    /* Creates the sound task and returns it, or null when the allocation fails (the constructor
     * is skipped then). The name and the pointer type are inferred. */
    static SoundBase *Create(Task *parent, const boost::shared_ptr<PlayerBase> &player,
                             const UnkSoundTable_805F8F90 *table);

    /* 0x38 */ const UnkSoundTable_805F8F90 *m_table;
};
CHECK_SIZEOF(Sound, 0x40);

} // namespace Npc
} // namespace Player

/* The creators below are defined in Game/PlayerShadowSound.cpp, together with the sound tables
 * they pass (s_knucklesSoundTable and the others). */
extern "C" {
/* Creates Knuckles's sound task: Sound::Create with the sound table at USA (GUPE8P) 0x805F8FC0
 * (placeholder name; behaviour from its body). */
Player::SoundBase *fn_802DB73C(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Sonic, with the sound table at USA (GUPE8P) 0x805F8FE0 (placeholder name). */
Player::SoundBase *fn_802DB7CC(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for EggMonitor, with the sound table at USA (GUPE8P) 0x805F8FB0 (placeholder name). */
Player::SoundBase *fn_802DB6F4(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for DoomsEye, with the sound table at USA (GUPE8P) 0x805F8FA8 (placeholder name). */
Player::SoundBase *fn_802DB6D0(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Maria, with the sound table at USA (GUPE8P) 0x805F8FC8 (placeholder name). */
Player::SoundBase *fn_802DB760(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Tails, with the sound table at USA (GUPE8P) 0x805F8FE8 (placeholder name). */
Player::SoundBase *fn_802DB7F0(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Omega, with the sound table at USA (GUPE8P) 0x805F8FD0 (placeholder name). */
Player::SoundBase *fn_802DB784(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Espio, with the sound table at USA (GUPE8P) 0x805F8FB8 (placeholder name). */
Player::SoundBase *fn_802DB718(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Vector, with the sound table at USA (GUPE8P) 0x805F8F90 (placeholder name). */
Player::SoundBase *fn_802DB664(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Rouge, with the sound table at USA (GUPE8P) 0x805F8FD8 (placeholder name). */
Player::SoundBase *fn_802DB7A8(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Amy, with the sound table at USA (GUPE8P) 0x805F8F98 (placeholder name). */
Player::SoundBase *fn_802DB688(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
/* The same for Bee, with the sound table at USA (GUPE8P) 0x805F8FA0 (placeholder name). */
Player::SoundBase *fn_802DB6AC(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
}

#endif
