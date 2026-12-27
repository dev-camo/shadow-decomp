/* Static table of Effect::PJS::Launcher slots and archive loader (file name inferred from
 * Effect::PJS::Launcher). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). All table accessors assume index is in [0, 3] without bounds
 * checking, matching the original 4-entry tables. */
#include "Game/EffectLauncher.h"
#include "Game/PJSLauncher.h"
#include "Game/GameState.h"

/* Layout and member names inferred from s_launcherEntries and LoadEffectLauncher. */
struct LauncherArchiveEntry {
    /* 0x0 */ const char *path;
    /* 0x4 */ const char **stagePaths;
    /* 0x8 */ s32 minStageId;
    /* 0xC */ s32 maxStageId;
};
CHECK_SIZEOF(LauncherArchiveEntry, 0x10);

/* Boss effect archive paths indexed by (stageId - 0x1C) for stages 0x1C through 0x2C (behaviour
 * from LoadEffectLauncher). */
static const char *s_bossEffectPaths[] = {
    "enemy/boss/Boss0210.one",          /* 0x1C */
    "enemy/boss/Boss0310.one",          /* 0x1D */
    "enemy/boss/Boss0510.one",          /* 0x1E */
    "enemy/boss/Boss0310.one",          /* 0x1F */
    "enemy/boss/Boss0210.one",          /* 0x20 */
    "enemy/boss/Boss0510.one",          /* 0x21 */
    "enemy/boss/Boss0310.one",          /* 0x22 */
    "enemy/boss/BossBKlast.one",        /* 0x23 */
    "enemy/boss/diabloneffect.one",     /* 0x24 */
    "enemy/boss/EggLastMechEffect.one", /* 0x25 */
    "enemy/boss/diabloneffect.one",     /* 0x26 */
    "enemy/boss/EggLastMechEffect.one", /* 0x27 */
    "enemy/boss/EggLastMechEffect.one", /* 0x28 */
    "enemy/boss/BossBKlast.one",        /* 0x29 */
    "enemy/boss/BossBKlast.one",        /* 0x2A */
    "enemy/boss/diabloneffect.one",     /* 0x2B */
    "enemy/boss/BossDevilDoom.one",     /* 0x2C */
};

/* Archive specifications for the four launcher slots. */
static const LauncherArchiveEntry s_launcherEntries[EFFECT_LAUNCHER_COUNT] = {
    {"common/CommonEffect.one", 0, -1, -1},
    {"enemy/boss/diabloneffect.one", 0, -1, -1},
    {"common/SShadowEffect.one", 0, -1, -1},
    {0, s_bossEffectPaths, 0x1C, 0x2C},
};

/* Static table of four launcher slots. */
static boost::shared_ptr<Effect::PJS::Launcher> s_launchers[EFFECT_LAUNCHER_COUNT];

void LoadEffectLauncher(EffectLauncherIndex index) {
    if (s_launcherEntries[index].stagePaths != 0) {
        s32 stageId = g_gameState.currentStage.stageIndex;
        if (s_launcherEntries[index].minStageId > stageId ||
            s_launcherEntries[index].maxStageId < stageId) {
            return;
        }
        if (!s_launchers[index]) {
            s_launchers[index] = Effect::PJS::Launcher::Create(
                s_launcherEntries[index].stagePaths[stageId - s_launcherEntries[index].minStageId]);
        }
    } else {
        if (!s_launchers[index]) {
            s_launchers[index] = Effect::PJS::Launcher::Create(s_launcherEntries[index].path);
        }
    }
    if (s_launchers[index]) {
        s_launchers[index]->m_refCount++;
    }
}

void ReleaseEffectLauncher(EffectLauncherIndex index) {
    if (s_launchers[index]) {
        s_launchers[index]->m_refCount--;
        if (s_launchers[index]->m_refCount == 0) {
            s_launchers[index].reset();
        }
    }
}

boost::shared_ptr<Effect::PJS::Launcher> GetEffectLauncher(EffectLauncherIndex index) {
    return s_launchers[index];
}

bool IsEffectLauncherLoaded(EffectLauncherIndex index) {
    if (s_launchers[index].get() == 0) {
        return false;
    } else {
        return s_launchers[index]->IsLoaded();
    }
}

boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectFollowingMatrix(EffectLauncherIndex index, const Matrix34 *matrix, int id,
                            const float *timeScale) {
    return s_launchers[index]->LaunchFollowingMatrix(matrix, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectFollowingTransform(EffectLauncherIndex index, const Vector3 *translation,
                               const Vector3 *rotation, int id, const float *timeScale) {
    return s_launchers[index]->LaunchFollowingTransform(translation, rotation, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> LaunchEffect(EffectLauncherIndex index, int id,
                                                            const float *timeScale) {
    return s_launchers[index]->Launch(id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> LaunchEffectAtMatrix(EffectLauncherIndex index,
                                                                    const Matrix34 *matrix, int id,
                                                                    const float *timeScale) {
    return s_launchers[index]->LaunchAtMatrix(matrix, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectAtRotation(EffectLauncherIndex index, const Vector3 *position,
                       const UnkRotation3 *rotation, int id, const float *timeScale) {
    return s_launchers[index]->LaunchAtRotation(position, rotation, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectAtDirection(EffectLauncherIndex index, const Vector3 &position,
                        const Vector3 *direction, int id, const float *timeScale) {
    return s_launchers[index]->LaunchAtDirection(&position, direction, id, timeScale);
}
