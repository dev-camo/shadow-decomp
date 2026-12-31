/* The members of EggLastMech::EffectController, the boss's effect and sound helper (class,
 * method and file names inferred; no RTTI). Its code and read-only data follow
 * MaterialBlink.cpp's (USA (GUPE8P) 0x80336AE4 and 0x8050FD68). */
#include "Game/Effect/EffectElement.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Effect/EffectFileData.h"
#include "Game/Sound/AudioManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace EggLastMech {

namespace {

/* An effect the boss starts in a slot: its id and its launcher (names inferred from StartSlot). */
struct EffectSetting {
    int id;
    EffectLauncherIndex launcher;
};

/* Indexed by EffectMode (USA (GUPE8P) 0x8050FD68). */
const EffectSetting s_effects[6] = {
    {EGG_LAST_MECH_EFFECT_EGGRUNEFFECT, EFFECT_LAUNCHER_BOSS},
    {EGG_LAST_MECH_EFFECT_EGGFALL, EFFECT_LAUNCHER_BOSS},
    {EGG_LAST_MECH_EFFECT_EGGBOOST, EFFECT_LAUNCHER_BOSS},
    {EGG_LAST_MECH_EFFECT_EGGJET, EFFECT_LAUNCHER_BOSS},
    {EGG_LAST_MECH_EFFECT_EGGBRAKEEFFECT, EFFECT_LAUNCHER_BOSS},
    {COMMON_EFFECT_BOSS_END, EFFECT_LAUNCHER_COMMON},
};

/* The model frame each slot's effect follows (USA (GUPE8P) 0x8050FD98); slots 5 and 7 share frame
 * 0x13CE and slots 6 and 8 frame 0x13CF. */
const unsigned int s_frames[10] = {
    0x1394, 0x139E, 0x13A8, 0x13B2, 0x1388, 0x13CE, 0x13CF, 0x13CE, 0x13CF, 0x1389,
};

} // namespace

EffectController::EffectController(EggLastMech *mech) : m_mech(mech) {}

EffectController::~EffectController() {
    for (int i = 0; i < 10; i++) {
        StopSlot(i);
    }
}

/* StartEffect and StopEffect follow the same order of case blocks in the original. */
void EffectController::StartEffect(EffectMode mode) {
    switch (mode) {
    case EFFECT_MODE_RUN:
    case EFFECT_MODE_BRAKE:
        for (int i = 0; i <= 3; i++) {
            StartSlot(i, mode);
        }
        break;
    case EFFECT_MODE_BOOST:
        StartSlot(5, mode);
        StartSlot(6, mode);
        break;
    case EFFECT_MODE_JET:
        StartSlot(7, mode);
        StartSlot(8, mode);
        break;
    case EFFECT_MODE_FALL:
        StartSlot(4, mode);
        break;
    case EFFECT_MODE_BOSS_END:
        StartSlot(9, mode);
        break;
    }
}

void EffectController::StopEffect(EffectMode mode) {
    switch (mode) {
    case EFFECT_MODE_RUN:
    case EFFECT_MODE_BRAKE:
        for (int i = 0; i <= 3; i++) {
            StopSlot(i);
        }
        break;
    case EFFECT_MODE_BOOST:
        StopSlot(5);
        StopSlot(6);
        break;
    case EFFECT_MODE_JET:
        StopSlot(7);
        StopSlot(8);
        break;
    case EFFECT_MODE_FALL:
        StopSlot(4);
        break;
    case EFFECT_MODE_BOSS_END:
        StopSlot(9);
        break;
    }
}

void EffectController::StartSlot(int slot, EffectMode mode) {
    const EffectSetting &setting = s_effects[mode];
    boost::shared_ptr<Effect::System::EffectElement> element = m_effects[slot].lock();
    if (!element || element->m_definition->id != setting.id) {
        StopSlot(slot);
        const ScaledTime *frameTime = m_mech->GetFrameTime();
        Matrix34 *matrix = m_mech->GetNodeMatrix(s_frames[slot]);
        m_effects[slot] =
            LaunchEffectFollowingMatrix(setting.launcher, matrix, setting.id, &frameTime->scale);
    }
}

void EffectController::StopSlot(int slot) {
    boost::weak_ptr<Effect::System::EffectElement> &effect = m_effects[slot];
    if (!effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> element = effect.lock();
        element->SetMatrixSource(NULL);
        element->RequestStop();
        effect.reset();
    }
}

void EffectController::PlaySoundAtMech(int id) {
    AudioManager::Instance()->Play(id, &m_mech->m_position, NULL, SE_OPTION_POSITION);
}

void EffectController::PlaySound2D(int id) {
    AudioManager::Instance()->Play(id, 0, NULL);
}

AudioLoopHandle EffectController::PlayLoopSound(u16 id) {
    return PlayLoopFollowingByTable(id, &m_mech->m_position, this);
}

} // namespace EggLastMech
