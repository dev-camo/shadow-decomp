/* Game/BeeSound.cpp (file name inferred): Bee's sound table and Player::Npc::Bee::CreateSound
 * (names inferred, matching CreateMotion; called from NpcBee.cpp).
 * Table layout: see SoundBase.h. */
#include "Game/NpcSound.h"

static const Player::SoundEntry s_motionSounds[11] = {
    /*  0 */ {1, 1, 0, 0, 0x4033, -1},
    /*  1 */ {0, 0, 0, 0, 0, 0},
    /*  2 */ {1, 1, 0, 2, 0x4035, -1},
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
    /*  1 */ {1, 1, 0, 0, 0x4031, -1},
    /*  2 */ {0, 0, 0, 0, 0, 0},
    /*  3 */ {0, 0, 0, 0, 0, 0},
    /*  4 */ {1, 1, 0, 0, 0x4032, -1},
    /*  5 */ {0, 0, 0, 0, 0, 0},
    /*  6 */ {0, 0, 0, 0, 0, 0},
    /*  7 */ {0, 0, 0, 0, 0, 0},
    /*  8 */ {0, 0, 0, 0, 0, 0},
    /*  9 */ {0, 0, 0, 0, 0, 0},
    /* 10 */ {0, 0, 0, 0, 0, 0},
    /* 11 */ {0, 0, 0, 0, 0, 0},
    /* 12 */ {0, 0, 0, 0, 0, 0},
    /* 13 */ {0, 0, 0, 0, 0, 0},
    /* 14 */ {0, 0, 0, 0, 0, 0},
    /* 15 */ {1, 1, 0, 0, 0x4034, -1},
    /* 16 */ {0, 0, 0, 0, 0, 0},
    /* 17 */ {0, 0, 0, 0, 0, 0},
    /* 18 */ {0, 0, 0, 0, 0, 0},
    /* 19 */ {0, 0, 0, 0, 0, 0},
    /* 20 */ {0, 0, 0, 0, 0, 0},
    /* 21 */ {0, 0, 0, 0, 0, 0},
    /* 22 */ {0, 0, 0, 0, 0, 0},
    /* 23 */ {0, 0, 0, 0, 0, 0},
    /* 24 */ {1, 1, 0, 0, 0x4037, -1},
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
namespace Bee {

SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return Sound::Create(parent, player, &s_soundTable);
}

} // namespace Bee
} // namespace Npc
} // namespace Player
