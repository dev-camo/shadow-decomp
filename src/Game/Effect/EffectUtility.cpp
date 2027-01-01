/* Static table of Effect::PJS::Launcher slots and archive loader. The file name is original: the E3
 * 2005 prototype (G9SJ8P) has the type names @unnamed@EffectUtility_cpp@::Load and
 * @unnamed@EffectUtility_cpp@::EffectLaunchInfoExpand (0x8042ECAC, 0x8042ED98), and the code that
 * uses Load's virtual table (0x8023334C, 0x80233604) stands among the functions of this file.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * All table accessors assume index is in [0, 3] without bounds checking, matching the original
 * 4-entry tables. */
#include "Game/Effect/EffectUtility.h"
#include "Game/Effect/EffectLauncherPJS.h"
#include "Game/GameState/GameState.h"

/* Layout and member names inferred from s_launcherEntries and LoadEffectLauncher. */
struct LauncherArchiveEntry {
    /* 0x0 */ const char *path;
    /* 0x4 */ const char **stagePaths;
    /* 0x8 */ Stage::Id firstStage;
    /* 0xC */ Stage::Id lastStage;
};
CHECK_SIZEOF_GC(LauncherArchiveEntry, 0x10);

/* The effect files of the stages with a boss, Stage::BossBK1 to Stage::BossLast (behaviour from
 * LoadEffectLauncher). */
static const char *s_bossEffectPaths[] = {
    "enemy/boss/Boss0210.one",          /* BossBK1 */
    "enemy/boss/Boss0310.one",          /* BossEggMeka1 */
    "enemy/boss/Boss0510.one",          /* BossGUN1 */
    "enemy/boss/Boss0310.one",          /* BossEggMeka2 */
    "enemy/boss/Boss0210.one",          /* BossBK2 */
    "enemy/boss/Boss0510.one",          /* BossGUN2 */
    "enemy/boss/Boss0310.one",          /* BossEggMeka3 */
    "enemy/boss/BossBKlast.one",        /* BossBlack_0610 */
    "enemy/boss/diabloneffect.one",     /* BossSonic_0611 */
    "enemy/boss/EggLastMechEffect.one", /* BossEggmanRobbo_0612 */
    "enemy/boss/diabloneffect.one",     /* BossSonic_0613 */
    "enemy/boss/EggLastMechEffect.one", /* BossEggmanRobbo_0614 */
    "enemy/boss/EggLastMechEffect.one", /* BossEggmanRobbo_0615 */
    "enemy/boss/BossBKlast.one",        /* BossBlack_0616 */
    "enemy/boss/BossBKlast.one",        /* BossBlack_0617 */
    "enemy/boss/diabloneffect.one",     /* BossSonic_0618 */
    "enemy/boss/BossDevilDoom.one",     /* BossLast */
};

/* Archive specifications for the four launcher slots. */
static const LauncherArchiveEntry s_launcherEntries[EFFECT_LAUNCHER_COUNT] = {
    {"common/CommonEffect.one", 0, Stage::None, Stage::None},
    {"enemy/boss/diabloneffect.one", 0, Stage::None, Stage::None},
    {"common/SShadowEffect.one", 0, Stage::None, Stage::None},
    {0, s_bossEffectPaths, Stage::BossBK1, Stage::BossLast},
};

/* Static table of four launcher slots. */
static boost::shared_ptr<Effect::PJS::Launcher> s_launchers[EFFECT_LAUNCHER_COUNT];

void LoadEffectLauncher(EffectLauncherIndex index) {
    if (s_launcherEntries[index].stagePaths) {
        Stage::Id stage = g_gameState.currentStage.stage;
        if (s_launcherEntries[index].firstStage > stage ||
            s_launcherEntries[index].lastStage < stage) {
            return;
        }
        if (!s_launchers[index]) {
            s_launchers[index] = Effect::PJS::Launcher::Create(
                s_launcherEntries[index].stagePaths[stage - s_launcherEntries[index].firstStage]);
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
    if (!s_launchers[index]) {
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
LaunchEffectAtRotation(EffectLauncherIndex index, const Vector3 *position, const Angle3 *rotation,
                       int id, const float *timeScale) {
    return s_launchers[index]->LaunchAtRotation(position, rotation, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectAtDirection(EffectLauncherIndex index, const Vector3 &position,
                        const Vector3 *direction, int id, const float *timeScale) {
    return s_launchers[index]->LaunchAtDirection(&position, direction, id, timeScale);
}
