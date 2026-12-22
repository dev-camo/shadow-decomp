/* What a scene does at the two ends of its motion (file name inferred, see csdmSceneList.cpp). */
#include "Game/CSD/csdmProject.h"

namespace Chao {
namespace CSD {

void CSceneMotionRepeat::OnReachEnd(CScene *scene) {
    switch (m_endRepeatType) {
    case MOTION_REPEAT_ONCE:
        scene->Pause();
        break;
    case MOTION_REPEAT_LOOP:
        scene->SetFrame(scene->GetMotionStart());
        break;
    case MOTION_REPEAT_REVERSE:
        scene->SetSpeed(-1.0f * scene->GetSpeed());
        break;
    case MOTION_REPEAT_REMOVE:
        scene->GetProject()->RemoveScene(scene);
        break;
    }
}

void CSceneMotionRepeat::OnReachStart(CScene *scene) {
    switch (m_startRepeatType) {
    case MOTION_REPEAT_ONCE:
        scene->Pause();
        break;
    case MOTION_REPEAT_LOOP:
        scene->SetFrame(scene->GetMotionEnd());
        break;
    case MOTION_REPEAT_REVERSE:
        scene->SetSpeed(-1.0f * scene->GetSpeed());
        break;
    case MOTION_REPEAT_REMOVE:
        scene->GetProject()->RemoveScene(scene);
        break;
    }
}

} // namespace CSD
} // namespace Chao
