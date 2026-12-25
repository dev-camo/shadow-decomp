/* Game/PlayerShadowSound.cpp (file name inferred from its class): Player::Shadow::Sound (class
 * name from RTTI) and Shadow's sound table (table and list names inferred). The functions below
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerShadowSound.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/GameState.h"
#include "Game/fn_80169BB0.h"
#include "Game/AudioManager.h"
#include "Game/WeaponStickBase.h"

/* The table pairs a first list of 11 entries, which fn_80305CE4 plays with an id offset, with a
 * second list of 32 entries, which fn_80305CA8 plays and fn_80305C50 requests as looped sounds.
 * The fields are those of UnkSoundEntry_805020F8: used, isOneShot, field_0x8, the variant count
 * field_0xC, the sound id and field_0x14. */
static const UnkSoundEntry_805020F8 s_list0[11] = {
    /*  0 */ {1, 1, 0, 0, 0x300A, -1},
    /*  1 */ {1, 1, 0, 0, 0x2005, -1},
    /*  2 */ {1, 1, 0, 2, 0x301F, -1},
    /*  3 */ {1, 1, 0, 0, 0x3021, -1},
    /*  4 */ {1, 1, 0, 0, 0x3020, -1},
    /*  5 */ {1, 1, 0, 0, 0x3022, -1},
    /*  6 */ {1, 1, 0, 0, 0x301F, -1},
    /*  7 */ {1, 1, 0, 0, 0x3014, -1},
    /*  8 */ {1, 1, 0, 0, 0x3021, -1},
    /*  9 */ {1, 1, 0, 0, 0x3022, -1},
    /* 10 */ {1, 1, 0, 0, 0x3026, -1},
};
static const UnkSoundEntry_805020F8 s_list1[32] = {
    /*  0 */ {1, 1, 1, 0, 0xE005, -1},
    /*  1 */ {1, 1, 0, 0, 0x3003, -1},
    /*  2 */ {1, 1, 0, 0, 0x3004, -1},
    /*  3 */ {1, 1, 0, 0, 0x3003, -1},
    /*  4 */ {1, 1, 0, 0, 0x3005, -1},
    /*  5 */ {1, 1, 0, 0, 0x3005, -1},
    /*  6 */ {1, 0, 0, 0, 0x3012, -1},
    /*  7 */ {1, 1, 0, 0, 0x3002, -1},
    /*  8 */ {1, 1, 0, 0, 0x3001, -1},
    /*  9 */ {1, 1, 0, 0, 0x300D, -1},
    /* 10 */ {1, 1, 0, 0, 0x7000, -1},
    /* 11 */ {1, 0, 0, 0, 0x7001, -1},
    /* 12 */ {1, 0, 0, 0, 0x300E, -1},
    /* 13 */ {1, 1, 0, 0, 0x3005, 13},
    /* 14 */ {1, 0, 0, 0, 0x3010, 13},
    /* 15 */ {1, 1, 0, 0, 0x3023, -1},
    /* 16 */ {1, 1, 0, 0, -1, -1},
    /* 17 */ {1, 1, 0, 0, -1, -1},
    /* 18 */ {1, 1, 0, 0, 0x3006, -1},
    /* 19 */ {1, 1, 0, 0, 0x3009, -1},
    /* 20 */ {1, 1, 0, 0, 0x3006, -1},
    /* 21 */ {1, 1, 0, 0, 0x301E, -1},
    /* 22 */ {1, 1, 0, 0, -1, -1},
    /* 23 */ {1, 1, 0, 0, 0x3015, -1},
    /* 24 */ {1, 1, 0, 0, -1, 11},
    /* 25 */ {1, 1, 1, 0, 0x3016, 9},
    /* 26 */ {1, 1, 1, 0, 0x3016, 10},
    /* 27 */ {1, 1, 1, 0, 0xE005, -1},
    /* 28 */ {1, 1, 0, 0, 0x3019, -1},
    /* 29 */ {1, 1, 0, 0, 0x1010, -1},
    /* 30 */ {1, 0, 0, 0, 0x1011, -1},
    /* 31 */ {1, 1, 0, 0, 0x1012, -1},
};

static const UnkSoundTable_805F8F90 s_soundTable = {s_list0, s_list1};

namespace Player {
namespace Shadow {

Sound::~Sound() {}

void Sound::fn_80305CE4(int index, int idOffset) {
    if (index == 1) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_player->field_0x238->fn_800813B8();
        boost::shared_ptr<Weapon::WeaponStickBase> stick =
            boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(weapon);
        if (stick) {
            stick->PlaySound(idOffset);
            switch (stick->GetKind()) {
            case 0x20:
                fn_8034DF48(11, m_player->field_0x54);
                break;
            case 0x39:
            case 0x3A:
                fn_8034DF48(0, m_player->field_0x54);
                break;
            }
        }
    } else {
        fn_802DBD4C(&s_soundTable, index, idOffset);
    }
}

void Sound::fn_80305CA8(int index) {
    switch (index) {
    case 15:
        if (m_player->field_0xA8.Test(0x24)) {
            AudioManager::Instance()->Play(0x8131, 0, 0);
            if ((++field_0x38 & 1) == 0) {
                AudioManager::Instance()->PlaySerif(0x1150, -1, -1);
            }
        } else if ((++field_0x38 & 1) == 0) {
            fn_802DBD1C(&s_soundTable, index);
        } else {
            AudioManager::Instance()->PlaySerif(0x1150, -1, -1);
        }
        break;
    case 16:
        if ((++field_0x3C & 1) == 0) {
            AudioManager::Instance()->PlaySerif(1, -1, -1);
        } else {
            AudioManager::Instance()->PlaySerif(2, -1, -1);
        }
        break;
    case 17:
        if (g_gameState.currentStage.stageId == 710) {
            AudioManager::Instance()->PlaySerif(0x11, -1, -1);
        } else {
            AudioManager::Instance()->PlaySerif(3, -1, -1);
        }
        break;
    default:
        fn_802DBD1C(&s_soundTable, index);
        break;
    }
}

AudioLoopHandle Sound::fn_80305C50(int index, void *owner) {
    return fn_802DBC8C(&s_soundTable, index, owner);
}

SoundBase *Sound::Create(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new Sound(parent, player);
}

} // namespace Shadow
} // namespace Player
