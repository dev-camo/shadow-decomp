#ifndef GAME_GICSDHELPERS_H
#define GAME_GICSDHELPERS_H

#include "Game/CSD/csdmScene.h"

/* IsScenePaused: whether the scene's motion is paused, that is, whether it has stopped at an end
 * (inferred: the body is recovered from its callers, and the helper name and this header are ours).
 *
 * Matching workaround: callers pass `scene.operator->()` to it. Called as a bare condition or as
 * the last operand of one, an inline function keeps the calls in its arguments out of line, as
 * the originals do (StageActionShowAction, StageRouteDisplay and TGiCommandWindow call the
 * out-of-line RCPtr<CScene>::operator-> at USA 0x801FE710 there); testing m_paused through the
 * RCPtr directly inlines operator->. Revisit if the original form of this test is found. */
static inline bool IsScenePaused(const Chao::CSD::CScene *scene) {
    return scene->m_paused != 0;
}

#endif
