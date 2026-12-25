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
    virtual AudioLoopHandle fn_80305C50(int index, void *owner);

    /* Creates the sound task and returns it, or null when the allocation fails (the constructor
     * is skipped then). The name and the pointer type are inferred. */
    static SoundBase *Create(Task *parent, const boost::shared_ptr<PlayerBase> &player,
                             const UnkSoundTable_805F8F90 *table);

    /* 0x38 */ const UnkSoundTable_805F8F90 *m_table;
};
CHECK_SIZEOF(Sound, 0x40);

/* The creators below are defined in Game/PlayerShadowSound.cpp, together with the sound tables
 * they pass (s_knucklesSoundTable and the others; names inferred, matching CreateMotion). */
namespace Knuckles {
/* Creates Knuckles's sound task: Sound::Create with s_knucklesSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Knuckles
namespace Sonic {
/* The same for Sonic, with s_sonicSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Sonic
namespace EggMonitor {
/* The same for EggMonitor, with s_eggMonitorSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace EggMonitor
namespace DoomsEye {
/* The same for DoomsEye, with s_doomsEyeSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace DoomsEye
namespace Maria {
/* The same for Maria, with s_mariaSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Maria
namespace Tails {
/* The same for Tails, with s_tailsSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Tails
namespace Omega {
/* The same for Omega, with s_omegaSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Omega
namespace Espio {
/* The same for Espio, with s_espioSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Espio
namespace Vector {
/* The same for Vector, with s_vectorSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Vector
namespace Rouge {
/* The same for Rouge, with s_rougeSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Rouge
namespace Amy {
/* The same for Amy, with s_amySoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Amy
namespace Bee {
/* The same for Bee, with s_beeSoundTable. */
SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Bee

} // namespace Npc
} // namespace Player

#endif
