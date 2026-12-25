/* Game/SonicSound.cpp (file name inferred): Sonic's sound table and Player::Npc::Sonic::CreateSound
 * (names inferred, matching CreateMotion; called from NpcSonic.cpp and BossSonic.cpp). The table
 * pairs a first list of 11 entries, which fn_80305CE4 plays with an id offset, with a second list
 * of 32 entries, which fn_80305CA8 plays and fn_80305C50 requests as looped sounds. The fields are
 * those of UnkSoundEntry_805020F8: used, isOneShot, field_0x8, the variant count field_0xC, the
 * sound id and field_0x14. */
#include "Game/NpcSound.h"

static const UnkSoundEntry_805020F8 s_list0[11] = {
    /*  0 */ {1, 1, 0, 0, 0x4002, -1},
    /*  1 */ {0, 0, 0, 0, 0, 0},
    /*  2 */ {1, 1, 0, 2, 0x4004, -1},
    /*  3 */ {0, 0, 0, 0, 0, 0},
    /*  4 */ {0, 0, 0, 0, 0, 0},
    /*  5 */ {0, 0, 0, 0, 0, 0},
    /*  6 */ {0, 0, 0, 0, 0, 0},
    /*  7 */ {0, 0, 0, 0, 0, 0},
    /*  8 */ {0, 0, 0, 0, 0, 0},
    /*  9 */ {0, 0, 0, 0, 0, 0},
    /* 10 */ {0, 0, 0, 0, 0, 0},
};
static const UnkSoundEntry_805020F8 s_list1[32] = {
    /*  0 */ {0, 0, 0, 0, 0, 0},
    /*  1 */ {1, 1, 0, 0, 0x4000, -1},
    /*  2 */ {0, 0, 0, 0, 0, 0},
    /*  3 */ {0, 0, 0, 0, 0, 0},
    /*  4 */ {1, 1, 0, 0, 0x4001, -1},
    /*  5 */ {1, 1, 0, 0, 0x3005, -1},
    /*  6 */ {0, 0, 0, 0, 0, 0},
    /*  7 */ {1, 1, 0, 0, 0x3002, -1},
    /*  8 */ {0, 0, 0, 0, 0, 0},
    /*  9 */ {0, 0, 0, 0, 0, 0},
    /* 10 */ {0, 0, 0, 0, 0, 0},
    /* 11 */ {0, 0, 0, 0, 0, 0},
    /* 12 */ {0, 0, 0, 0, 0, 0},
    /* 13 */ {0, 0, 0, 0, 0, 0},
    /* 14 */ {0, 0, 0, 0, 0, 0},
    /* 15 */ {1, 1, 0, 0, 0x4003, -1},
    /* 16 */ {0, 0, 0, 0, 0, 0},
    /* 17 */ {0, 0, 0, 0, 0, 0},
    /* 18 */ {0, 0, 0, 0, 0, 0},
    /* 19 */ {0, 0, 0, 0, 0, 0},
    /* 20 */ {0, 0, 0, 0, 0, 0},
    /* 21 */ {0, 0, 0, 0, 0, 0},
    /* 22 */ {0, 0, 0, 0, 0, 0},
    /* 23 */ {0, 0, 0, 0, 0, 0},
    /* 24 */ {1, 1, 0, 0, 0x4006, -1},
    /* 25 */ {0, 0, 0, 0, 0, 0},
    /* 26 */ {0, 0, 0, 0, 0, 0},
    /* 27 */ {0, 0, 0, 0, 0, 0},
    /* 28 */ {0, 0, 0, 0, 0, 0},
    /* 29 */ {0, 0, 0, 0, 0, 0},
    /* 30 */ {0, 0, 0, 0, 0, 0},
    /* 31 */ {0, 0, 0, 0, 0, 0},
};

static const UnkSoundTable_805F8F90 s_soundTable = {s_list0, s_list1};

namespace Player {
namespace Npc {
namespace Sonic {

SoundBase *CreateSound(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return Sound::Create(parent, player, &s_soundTable);
}

} // namespace Sonic
} // namespace Npc
} // namespace Player
