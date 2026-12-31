/* AdvReal::AdvCsdEffect: see AdvCsdEffect.h. File name inferred from the class. Definitions
 * are in reverse address order (the compiler emits functions last-defined first). */
#include "Game/Advertise/AdvCsdEffect.h"
#include "Game/System/TCsdSystem.h"

namespace AdvReal {

/* The motion that both scenes play, and the scenes' names (names inferred). */
static const char *s_motionName = "Loop";
static const char *s_sceneNames[2] = {"Loop", "Loop/Loop"};

AdvCsdEffect::AdvCsdEffect(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList) {
    Load(sceneList);
}

AdvCsdEffect::~AdvCsdEffect() {
    Clear();
}

void AdvCsdEffect::Update() {
    for (int i = 0; i < 2; i++) {
        if (m_scenes[i] != g_nullScene) {
            m_scenes[i]->Update();
        }
    }
}

void AdvCsdEffect::Draw(const Chao::CSD::RCPtr<Chao::CSD::CTexList> &texList) {
    for (int i = 0; i < 2; i++) {
        if (m_scenes[i] != g_nullScene) {
            m_scenes[i]->Draw(texList);
        }
    }
}

bool AdvCsdEffect::Load(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList) {
    bool found = false;
    for (int i = 0; i < 2; i++) {
        m_scenes[i] = sceneList->GetScene(s_sceneNames[i]);
        if (m_scenes[i] != g_nullScene) {
            m_scenes[i]->SetMotion(s_motionName);
            m_scenes[i]->Resume();
            found = true;
        }
    }
    return found;
}

void AdvCsdEffect::Clear() {
    for (int i = 0; i < 2; i++) {
        if (m_scenes[i] != g_nullScene) {
            m_scenes[i]->Pause();
            m_scenes[i] = g_nullScene;
        }
    }
}

} // namespace AdvReal
