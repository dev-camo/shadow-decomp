#ifndef GAME_GICSDHELPERS_H
#define GAME_GICSDHELPERS_H

#include "Game/CSD/csdmScene.h"
#include "Game/TGameInfomation.h"
#include "Game/UnkObject_8003F8D4.h"

/* Inline helpers that the in-game display's CSD users share (inferred: the bodies are recovered
 * from their callers, and the helper names and this header are ours).
 *
 * IsScenePaused: whether the scene's motion is paused, that is, whether it has stopped at an end.
 * Matching workaround: callers pass `scene.operator->()` to it. Called as a bare condition or as
 * the last operand of one, an inline function keeps the calls in its arguments out of line, as
 * the originals do (StageActionShowAction, StageRouteDisplay and TGiCommandWindow call the
 * out-of-line RCPtr<CScene>::operator-> at USA 0x801FE710 there). Revisit if the original form of
 * this test is found.
 *
 * ResolveCsdName: the localized texture dictionary name for a CSD project. The originals call
 * fn_8003F8D4 and discard its result before calling fn_800C02CC, which this helper reproduces
 * with an unused parameter. */
static inline bool IsScenePaused(const Chao::CSD::CScene *scene) {
    return scene->m_paused != 0;
}

static inline const char *ResolveCsdName(UnkObject_8003F8D4 *obj, const char *name) {
    (void)obj;
    return fn_800C02CC(name);
}

#endif
