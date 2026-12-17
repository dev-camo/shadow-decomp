/* AdvReal::AdvCsdEffect: see Game/AdvCsdEffect.h. File name inferred from the class. Definitions
 * are in reverse address order (the compiler emits functions last-defined first). */
#include "Game/AdvCsdEffect.h"
#include "Game/TCsdSystem.h"

namespace AdvReal {

/* The motion that both scenes play, and the scenes' names (variable names are placeholders). */
static const char *s_motionName = "Loop";
static const char *s_sceneNames[2] = {"Loop", "Loop/Loop"};

AdvCsdEffect::AdvCsdEffect(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList) {
    fn_80355DAC(sceneList);
}

AdvCsdEffect::~AdvCsdEffect() {
    fn_80355D0C();
}

void AdvCsdEffect::fn_80355F54() {
    for (int i = 0; i < 2; i++) {
        if (m_scenes[i] != lbl_805EE118) {
            m_scenes[i]->fn_80366F9C();
        }
    }
}

void AdvCsdEffect::fn_80355EB0(const Chao::CSD::RCPtr<Chao::CSD::CTexList> &texList) {
    for (int i = 0; i < 2; i++) {
        if (m_scenes[i] != lbl_805EE118) {
            m_scenes[i]->fn_803667A4(texList);
        }
    }
}

bool AdvCsdEffect::fn_80355DAC(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList) {
    bool found = false;
    for (int i = 0; i < 2; i++) {
        m_scenes[i] = sceneList->fn_8036F470(s_sceneNames[i]);
        if (m_scenes[i] != lbl_805EE118) {
            m_scenes[i]->SetMotion(s_motionName);
            m_scenes[i]->Resume();
            found = true;
        }
    }
    return found;
}

void AdvCsdEffect::fn_80355D0C() {
    for (int i = 0; i < 2; i++) {
        if (m_scenes[i] != lbl_805EE118) {
            m_scenes[i]->Pause();
            m_scenes[i] = lbl_805EE118;
        }
    }
}

} // namespace AdvReal
