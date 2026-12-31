/* PlayerShadowSound.cpp (file name inferred from its class): Player::Shadow::Sound (class
 * name from RTTI) and Shadow's sound table (table and list names inferred). The functions below
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerShadowSound.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/GameState/GameState.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Sound/SoundId.h"

/* Shadow's motion (11 entries) and action (32 entries) sound tables; see SoundBase.h. */
static const Player::SoundEntry s_motionSounds[11] = {
    /*  0 */ {1, 1, 0, 0, SE_SD10_FIGHT1, -1},
    /*  1 */ {1, 1, 0, 0, SE_WV05_SWISH1, -1},
    /*  2 */ {1, 1, 0, 2, SE_SD31_VOICE2, -1},
    /*  3 */ {1, 1, 0, 0, SE_SD33_VOICE4, -1},
    /*  4 */ {1, 1, 0, 0, SE_SD32_VOICE3, -1},
    /*  5 */ {1, 1, 0, 0, SE_SD34_VOICE5, -1},
    /*  6 */ {1, 1, 0, 0, SE_SD31_VOICE2, -1},
    /*  7 */ {1, 1, 0, 0, SE_SD20_RECEIVE, -1},
    /*  8 */ {1, 1, 0, 0, SE_SD33_VOICE4, -1},
    /*  9 */ {1, 1, 0, 0, SE_SD34_VOICE5, -1},
    /* 10 */ {1, 1, 0, 0, SE_SD38_VOICE9, -1},
};
static const Player::SoundEntry s_actionSounds[32] = {
    /*  0 */ {1, 1, 1, 0, SE_SY05_CANT, -1},
    /*  1 */ {1, 1, 0, 0, SE_SD03_JUMP, -1},
    /*  2 */ {1, 1, 0, 0, SE_SD04_SOKUTEN, -1},
    /*  3 */ {1, 1, 0, 0, SE_SD03_JUMP, -1},
    /*  4 */ {1, 1, 0, 0, SE_SD05_JUMPDASH, -1},
    /*  5 */ {1, 1, 0, 0, SE_SD05_JUMPDASH, -1},
    /*  6 */ {1, 0, 0, 0, SE_SD18_HOVERING, -1},
    /*  7 */ {1, 1, 0, 0, SE_SD02_BRAKE, -1},
    /*  8 */ {1, 1, 0, 0, SE_SD01_SKATING, -1},
    /*  9 */ {1, 1, 0, 0, SE_SD13_SLIDING, -1},
    /* 10 */ {1, 1, 0, 0, SE_Z0000_GRINDLANDING, -1},
    /* 11 */ {1, 0, 0, 0, SE_Z0001_GRINDING, -1},
    /* 12 */ {1, 0, 0, 0, SE_SD14_SPINDASH1, -1},
    /* 13 */ {1, 1, 0, 0, SE_SD05_JUMPDASH, 13},
    /* 14 */ {1, 0, 0, 0, SE_SD16_LIGHTDASH, 13},
    /* 15 */ {1, 1, 0, 0, SE_SD35_VOICE6, -1},
    /* 16 */ {1, 1, 0, 0, -1, -1},
    /* 17 */ {1, 1, 0, 0, -1, -1},
    /* 18 */ {1, 1, 0, 0, SE_SD06_EDGE, -1},
    /* 19 */ {1, 1, 0, 0, SE_SD09_BUMPWALL, -1},
    /* 20 */ {1, 1, 0, 0, SE_SD06_EDGE, -1},
    /* 21 */ {1, 1, 0, 0, SE_SD30_VOICE1, -1},
    /* 22 */ {1, 1, 0, 0, -1, -1},
    /* 23 */ {1, 1, 0, 0, SE_SD21_THROW, -1},
    /* 24 */ {1, 1, 0, 0, -1, 11},
    /* 25 */ {1, 1, 1, 0, SE_SD22_AWAKE, 9},
    /* 26 */ {1, 1, 1, 0, SE_SD22_AWAKE, 10},
    /* 27 */ {1, 1, 1, 0, SE_SY05_CANT, -1},
    /* 28 */ {1, 1, 0, 0, SE_SD25_CCTRLEND, -1},
    /* 29 */ {1, 1, 0, 0, SE_CN16_DSPATHIN, -1},
    /* 30 */ {1, 0, 0, 0, SE_CN17_DSPMOVING, -1},
    /* 31 */ {1, 1, 0, 0, SE_CN18_DSPOUT, -1},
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
                Vibration::Start(11, m_player->GetUserID());
                break;
            case Weapon::Kind::Katana01:
            case Weapon::Kind::Katana02:
                Vibration::Start(0, m_player->GetUserID());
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
            AudioManager::Instance()->Play(SE_ZH049_SSD_DAMAGE, 0, 0);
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
