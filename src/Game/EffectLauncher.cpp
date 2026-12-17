/* Static table of Effect::PJS::Launcher slots and archive loader (file name inferred from
 * Effect::PJS::Launcher). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). All table accessors assume index is in [0, 3] without bounds
 * checking, matching the original 4-entry tables. */
#include "Game/EffectElement.h"
#include "Game/PJSLauncher.h"
#include "Game/UnkGlobal_8057D6A0.h"

/* Layout and member names inferred from lbl_804D0294 and fn_801D2DE8. */
struct LauncherArchiveEntry {
    /* 0x0 */ const char *path;
    /* 0x4 */ const char **stagePaths;
    /* 0x8 */ s32 minStageId;
    /* 0xC */ s32 maxStageId;
};
CHECK_SIZEOF(LauncherArchiveEntry, 0x10);

/* Boss effect archive paths indexed by (stageId - 0x1C) for stages 0x1C through 0x2C
 * (behaviour from fn_801D2DE8 and the 17-entry table at lbl_8053CCB8). */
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

/* Archive specifications for the four launcher slots (indices 0..3). */
static const LauncherArchiveEntry s_launcherEntries[] = {
    {"common/CommonEffect.one", 0, -1, -1},
    {"enemy/boss/diabloneffect.one", 0, -1, -1},
    {"common/SShadowEffect.one", 0, -1, -1},
    {0, s_bossEffectPaths, 0x1C, 0x2C},
};

/* Static table of four launcher slots (lbl_80581394). */
static boost::shared_ptr<Effect::PJS::Launcher> s_launchers[4];

void fn_801D2DE8(int index) {
    if (s_launcherEntries[index].stagePaths != 0) {
        s32 stageId = lbl_8057D6A0.field_0xA8.field_0x4;
        if (s_launcherEntries[index].minStageId > stageId ||
            s_launcherEntries[index].maxStageId < stageId) {
            return;
        }
        if (!s_launchers[index]) {
            s_launchers[index] = fn_80304F40(
                s_launcherEntries[index].stagePaths[stageId - s_launcherEntries[index].minStageId]);
        }
    } else {
        if (!s_launchers[index]) {
            s_launchers[index] = fn_80304F40(s_launcherEntries[index].path);
        }
    }
    if (s_launchers[index]) {
        s_launchers[index]->field_0x10++;
    }
}

void fn_801D2D14(int index) {
    if (s_launchers[index]) {
        s_launchers[index]->field_0x10--;
        if (s_launchers[index]->field_0x10 == 0) {
            s_launchers[index].reset();
        }
    }
}

boost::shared_ptr<Effect::PJS::Launcher> fn_801D2CA4(int index) {
    return s_launchers[index];
}

bool fn_801D2C64(int index) {
    if (s_launchers[index].get() == 0) {
        return false;
    } else {
        return fn_803052B4(s_launchers[index].get());
    }
}

boost::weak_ptr<Effect::System::EffectElement> fn_801D2C28(int arg0, const Fn8040Matrix34 *matrix,
                                                           int id, const float *timeScale) {
    return fn_80305900(s_launchers[arg0].get(), matrix, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801D2BEC(int arg0,
                                                           const Fn8040Vector3 *translation,
                                                           const Fn8040Vector3 *rotation, int id,
                                                           const float *timeScale) {
    return fn_803057EC(s_launchers[arg0].get(), translation, rotation, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801D2BB0(int arg0, int id,
                                                           const float *timeScale) {
    return fn_803056F8(s_launchers[arg0].get(), id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801D2B74(int arg0, const Fn8040Matrix34 *matrix,
                                                           int id, const float *timeScale) {
    return fn_803055F8(s_launchers[arg0].get(), matrix, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801D2B38(int arg0, const Fn8040Vector3 *position,
                                                           const UnkRotation3 *rotation, int id,
                                                           const float *timeScale) {
    return fn_803054D0(s_launchers[arg0].get(), position, rotation, id, timeScale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801D2AFC(int arg0, const Fn8040Vector3 &position,
                                                           const Fn8040Vector3 *vector, int id,
                                                           const float *arg4) {
    return fn_8030536C(s_launchers[arg0].get(), &position, vector, id, arg4);
}
