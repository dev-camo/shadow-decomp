/* The members of EggLastMech::Unk80336F48, the boss's effect and sound helper. The file's name is
 * a placeholder (its first function's address): its code and read-only data follow
 * Game/MaterialBlink.cpp's (USA (GUPE8P) 0x80336AE4 and 0x8050FD68). */
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/EggLastMech.h"
#include "Game/UnkEffectFileData.h"
#include "Game/UnkSoundManager_80053164.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace EggLastMech {

namespace {

/* An effect the boss starts in a slot: its id and the first argument of fn_801D2C28 (names
 * inferred from fn_80336C48). */
struct EffectSetting {
    int id;
    int arg0;
};

/* The effect for each mode (USA (GUPE8P) 0x8050FD68). */
const EffectSetting s_effects[6] = {
    {0x0D, 3}, {0x10, 3}, {0x98, 3}, {0x14, 3}, {0x17, 3}, {0x228, 0},
};

/* The model frame each slot's effect follows (USA 0x8050FD98); slots 5 and 7 share frame 0x13CE
 * and slots 6 and 8 frame 0x13CF. */
const unsigned int s_frames[10] = {
    0x1394, 0x139E, 0x13A8, 0x13B2, 0x1388, 0x13CE, 0x13CF, 0x13CE, 0x13CF, 0x1389,
};

} // namespace

Unk80336F48::Unk80336F48(EggLastMech *mech) : m_mech(mech) {}

Unk80336F48::~Unk80336F48() {
    for (int i = 0; i < 10; i++) {
        fn_80336B9C(i);
    }
}

/* The cases are written in the order of the original's code blocks (0 and 4, 2, 3, 1, 5); the
 * same order in fn_80336D38. */
void Unk80336F48::fn_80336DF4(int mode) {
    switch (mode) {
    case 0:
    case 4:
        for (int i = 0; i <= 3; i++) {
            fn_80336C48(i, mode);
        }
        break;
    case 2:
        fn_80336C48(5, mode);
        fn_80336C48(6, mode);
        break;
    case 3:
        fn_80336C48(7, mode);
        fn_80336C48(8, mode);
        break;
    case 1:
        fn_80336C48(4, mode);
        break;
    case 5:
        fn_80336C48(9, mode);
        break;
    }
}

void Unk80336F48::fn_80336D38(int mode) {
    switch (mode) {
    case 0:
    case 4:
        for (int i = 0; i <= 3; i++) {
            fn_80336B9C(i);
        }
        break;
    case 2:
        fn_80336B9C(5);
        fn_80336B9C(6);
        break;
    case 3:
        fn_80336B9C(7);
        fn_80336B9C(8);
        break;
    case 1:
        fn_80336B9C(4);
        break;
    case 5:
        fn_80336B9C(9);
        break;
    }
}

void Unk80336F48::fn_80336C48(int slot, int mode) {
    /* Matching workaround: effect is declared before setting and assigned after it. Declaring
     * it at its initializer swaps two registers (8 words differ in USA (GUPE8P)); revisit if
     * a later compiler finding explains the numbering. */
    boost::weak_ptr<Effect::System::EffectElement> *effect;
    const EffectSetting &setting = s_effects[mode];
    effect = &m_effects[slot];
    boost::shared_ptr<Effect::System::EffectElement> element = effect->lock();
    if (!element || element->m_definition->id != setting.id) {
        fn_80336B9C(slot);
        const float *timeScales = m_mech->GetField0x60();
        Matrix34 *matrix = m_mech->fn_802FB5C0(s_frames[slot]);
        *effect = fn_801D2C28(setting.arg0, matrix, setting.id, timeScales + 1);
    }
}

void Unk80336F48::fn_80336B9C(int slot) {
    boost::weak_ptr<Effect::System::EffectElement> &effect = m_effects[slot];
    if (!effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> element = effect.lock();
        element->SetMatrixSource(NULL);
        element->RequestStop();
        effect.reset();
    }
}

void Unk80336F48::fn_80336B58(int id) {
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), id, &m_mech->m_position, NULL, 1);
}

void Unk80336F48::fn_80336B1C(int id) {
    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), id, 0, NULL);
}

UnkSoundHandle_801D3DC8 Unk80336F48::fn_80336AE4(u16 id) {
    return fn_801D3C38(id, &m_mech->m_position, this);
}

} // namespace EggLastMech
