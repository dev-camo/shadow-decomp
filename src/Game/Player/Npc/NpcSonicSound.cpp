/* NpcSonicSound.cpp (file name inferred, see NpcBehaviorFirstMeet.cpp): Sonic's sound table and
 * Player::Npc::Sonic::CreateSound (names inferred, matching CreateMotion; called from NpcSonic.cpp
 * and BossSonic.cpp). Table layout: see SoundBase.h. */
#include "Game/Player/Npc/NpcSound.h"
#include "Game/Sound/SoundId.h"

static const Player::SoundEntry s_motionSounds[11] = {
    /*  0 */ {1, 1, 0, 0, SE_SN03_ATTACK, -1},
    /*  1 */ {0, 0, 0, 0, 0, 0},
    /*  2 */ {1, 1, 0, 2, SE_SN05_VOICE2, -1},
    /*  3 */ {0, 0, 0, 0, 0, 0},
    /*  4 */ {0, 0, 0, 0, 0, 0},
    /*  5 */ {0, 0, 0, 0, 0, 0},
    /*  6 */ {0, 0, 0, 0, 0, 0},
    /*  7 */ {0, 0, 0, 0, 0, 0},
    /*  8 */ {0, 0, 0, 0, 0, 0},
    /*  9 */ {0, 0, 0, 0, 0, 0},
    /* 10 */ {0, 0, 0, 0, 0, 0},
};
static const Player::SoundEntry s_actionSounds[32] = {
    /*  0 */ {0, 0, 0, 0, 0, 0},
    /*  1 */ {1, 1, 0, 0, SE_SN01_JUMP, -1},
    /*  2 */ {0, 0, 0, 0, 0, 0},
    /*  3 */ {0, 0, 0, 0, 0, 0},
    /*  4 */ {1, 1, 0, 0, SE_SN02_JUMPDASH, -1},
    /*  5 */ {1, 1, 0, 0, SE_SD05_JUMPDASH, -1},
    /*  6 */ {0, 0, 0, 0, 0, 0},
    /*  7 */ {1, 1, 0, 0, SE_SD02_BRAKE, -1},
    /*  8 */ {0, 0, 0, 0, 0, 0},
    /*  9 */ {0, 0, 0, 0, 0, 0},
    /* 10 */ {0, 0, 0, 0, 0, 0},
    /* 11 */ {0, 0, 0, 0, 0, 0},
    /* 12 */ {0, 0, 0, 0, 0, 0},
    /* 13 */ {0, 0, 0, 0, 0, 0},
    /* 14 */ {0, 0, 0, 0, 0, 0},
    /* 15 */ {1, 1, 0, 0, SE_SN04_VOICE1, -1},
    /* 16 */ {0, 0, 0, 0, 0, 0},
    /* 17 */ {0, 0, 0, 0, 0, 0},
    /* 18 */ {0, 0, 0, 0, 0, 0},
    /* 19 */ {0, 0, 0, 0, 0, 0},
    /* 20 */ {0, 0, 0, 0, 0, 0},
    /* 21 */ {0, 0, 0, 0, 0, 0},
    /* 22 */ {0, 0, 0, 0, 0, 0},
    /* 23 */ {0, 0, 0, 0, 0, 0},
    /* 24 */ {1, 1, 0, 0, SE_SN07_VOICE4, -1},
    /* 25 */ {0, 0, 0, 0, 0, 0},
    /* 26 */ {0, 0, 0, 0, 0, 0},
    /* 27 */ {0, 0, 0, 0, 0, 0},
    /* 28 */ {0, 0, 0, 0, 0, 0},
    /* 29 */ {0, 0, 0, 0, 0, 0},
    /* 30 */ {0, 0, 0, 0, 0, 0},
    /* 31 */ {0, 0, 0, 0, 0, 0},
};

static const Player::SoundTable s_soundTable = {s_motionSounds, s_actionSounds};

namespace Player {
namespace Npc {
namespace Sonic {

SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return Sound::Create(parent, player, &s_soundTable);
}

} // namespace Sonic
} // namespace Npc
} // namespace Player
