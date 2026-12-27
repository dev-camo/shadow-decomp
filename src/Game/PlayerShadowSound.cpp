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

/* Shadow's motion (11 entries) and action (32 entries) sound tables; see SoundBase.h. */
static const Player::SoundEntry s_motionSounds[11] = {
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
static const Player::SoundEntry s_actionSounds[32] = {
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

static const Player::SoundTable s_soundTable = {s_motionSounds, s_actionSounds};

namespace Player {
namespace Shadow {

Sound::~Sound() {}

void Sound::PlayMotionSound(int index, int idOffset) {
    if (index == 1) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_player->m_weapon->GetWeapon();
        boost::shared_ptr<Weapon::WeaponStickBase> stick =
            boost::dynamic_pointer_cast<Weapon::WeaponStickBase>(weapon);
        if (stick) {
            stick->PlaySound(idOffset);
            switch (stick->GetKind()) {
            case Weapon::Kind::DarkHammer:
                fn_8034DF48(11, m_player->GetUserID());
                break;
            case Weapon::Kind::Katana01:
            case Weapon::Kind::Katana02:
                fn_8034DF48(0, m_player->GetUserID());
                break;
            }
        }
    } else {
        PlayMotionFromTable(&s_soundTable, index, idOffset);
    }
}

void Sound::PlaySound(int index) {
    switch (index) {
    case 15:
        if (m_player->m_status.Test(PlayerStatus::Super)) {
            AudioManager::Instance()->Play(0x8131, 0, 0);
            if ((++m_damageSoundCount & 1) == 0) {
                AudioManager::Instance()->PlaySerif(0x1150, -1, -1);
            }
        } else if ((++m_damageSoundCount & 1) == 0) {
            PlayActionFromTable(&s_soundTable, index);
        } else {
            AudioManager::Instance()->PlaySerif(0x1150, -1, -1);
        }
        break;
    case 16:
        if ((++m_deadSoundCount & 1) == 0) {
            AudioManager::Instance()->PlaySerif(1, -1, -1);
        } else {
            AudioManager::Instance()->PlaySerif(2, -1, -1);
        }
        break;
    case 17:
        if (g_gameState.currentStage.stageNumber == 710) {
            AudioManager::Instance()->PlaySerif(0x11, -1, -1);
        } else {
            AudioManager::Instance()->PlaySerif(3, -1, -1);
        }
        break;
    default:
        PlayActionFromTable(&s_soundTable, index);
        break;
    }
}

AudioLoopHandle Sound::PlayLoopSound(int index, void *owner) {
    return PlayLoopFromTable(&s_soundTable, index, owner);
}

SoundBase *Sound::Create(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new Sound(parent, player);
}

} // namespace Shadow
} // namespace Player
