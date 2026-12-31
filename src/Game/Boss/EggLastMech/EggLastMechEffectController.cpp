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

/* Model frame ids used by s_frames below (names inferred from the hex ids). An enum type: two
 * signed bytes per entry in the PS2 release (SLUS-21261 0x85F8A0, loaded with lh at 0x64150C),
 * four bytes on GameCube (USA (GUPE8P) 0x8050FD98); FRAME_NONE is an inferred negative sentinel
 * giving the enum a signed underlying type. */
enum FrameId {
    FRAME_NONE = -1,
    FRAME_1388 = 0x1388,
    FRAME_1389 = 0x1389,
    FRAME_1394 = 0x1394,
    FRAME_139E = 0x139E,
    FRAME_13A8 = 0x13A8,
    FRAME_13B2 = 0x13B2,
    FRAME_13CE = 0x13CE,
    FRAME_13CF = 0x13CF
};

/* The model frame each slot's effect follows (USA (GUPE8P) 0x8050FD98); slots 5 and 7 share frame
 * 0x13CE and slots 6 and 8 frame 0x13CF. */
const FrameId s_frames[10] = {
    FRAME_1394, FRAME_139E, FRAME_13A8, FRAME_13B2, FRAME_1388,
    FRAME_13CE, FRAME_13CF, FRAME_13CE, FRAME_13CF, FRAME_1389,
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
        m_effects[slot] =
            LaunchEffectFollowingMatrix(setting.launcher, m_mech->GetNodeMatrix(s_frames[slot]),
                                        setting.id, &m_mech->GetFrameTime()->scale);
    }
}

void EffectController::StopSlot(int slot) {
    if (!m_effects[slot].expired()) {
        boost::shared_ptr<Effect::System::EffectElement> element = m_effects[slot].lock();
        element->SetMatrixSource(NULL);
        element->RequestStop();
        m_effects[slot].reset();
    }
}

void EffectController::PlaySoundAtMech(SoundId id) {
    AudioManager::Instance()->Play(id, &m_mech->m_position, NULL, SE_OPTION_POSITION);
}

void EffectController::PlaySound2D(SoundId id) {
    AudioManager::Instance()->Play(id, 0, NULL);
}

AudioLoopHandle EffectController::PlayLoopSound(u16 id) {
    return PlayLoopFollowingByTable(id, &m_mech->m_position, this);
}

} // namespace EggLastMech
