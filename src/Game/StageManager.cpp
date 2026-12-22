/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h come first because the original's
 * .rodata starts with the RTTI names of CharaColliBase, CharaColliBaseCharInfo and the TNumEdit
 * classes, which these headers emit (as in BulletCannon and CircusPole). Their RTTI records are
 * unreferenced and the linker drops them, as in the original. Not reproduced: 0x1C zero bytes in
 * front of those names and 12 after the TNumEdit names (also seen in CircusPole and ElecCoreWall),
 * so the later .rodata offsets sit lower than the original's. Revisit when the source of the zero
 * bytes is known.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/StageManager.h"
#include "Game/PathCtrl.h"
#include "Game/TBlockManage.h"
#include "Game/Task.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/fn_80177CF8.h"
#include "Game/BulletManagerTask.h"
#include "Game/CharCommandManagerTask.h"
#include "Game/CharaColliManageTask.h"
#include "Game/EffectTask.h"
#include "Game/MissionManagerTask.h"
#include "Game/PlayerPostManager.h"
#include "Game/Render.h"
#include "Game/SetManagerTask.h"
#include "Game/TFogSet.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TPjsEventFolder.h"
#include "Game/TStageInitalizeTask.h"
#include "Game/TStageKeyNoInput.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkFollowerManager_80099954.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_80079808.h"
#include "Game/TPauseManager.h"
#include "Game/TBGReadManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/fn_802BEBE0.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkTaskGroup_801D0A78.h"
#include "Game/ActStageController.h"
#include "Game/Gadget.h"
#include "Game/IAudio.h"
#include "Game/PJSLauncher.h"
#include "Game/TGameInfomation.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkCharCommandManager_8009978C.h"
#include "Game/UnkCharInfoTable_800DDF20.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/CollisionEffect.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/Vibration.h"
#include "Game/Singleton.h"
#include "Game/UnkManager_80117578.h"
#include "Game/UnkManager_80013BC4.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkManager_80117514.h"
#include "Game/TMessageDisp.h"
#include "boost/weak_ptr.hpp"
#include "Game/UnkFile_8004CFB0.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80178678.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkTaskManager_8001C4F8.h"

#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The stage's table and file, loaded by fn_801775B0 (placeholder names; types from their uses). */

static UnkFile_8004CFB0 *lbl_805EF318;
/* The current StageManager, which fn_80177D14 returns. */
static StageManager *lbl_805EF320;
static void *lbl_805EF31C;
static UnkTable_8040E61C *lbl_805EF324;

/* Takes the path candidates whose first word has bit 22 set (behaviour from its body). */
extern "C" bool fn_80177860(const UnkPathFilterRecord_8001CDA0 *record);

UnkCheckpointEntry_8016F344::UnkCheckpointEntry_8016F344() {
    field_0xC.x = 0.0f;
    field_0xC.y = 0.0f;
    field_0xC.z = 0.0f;
}

UnkCheckpoints_80178D9C::UnkCheckpoints_80178D9C() {}

UnkManager_80079808::UnkManager_80079808() {
    fn_80178C54(this, true);
}

/* Resets the manager's starting values, the stage state, the value at 0x724 and both entries,
 * setting each entry's count for the stage mode when arg1 is set (the stage start passes true,
 * the restart action false); otherwise takes one from
 * entry 0's count, or, when it has none left, sets it to 5 (behaviour from its body). */
extern "C" void fn_80178C54(UnkManager_80079808 *manager, bool arg1) {
    fn_8016F4E8(manager);
    fn_8016F1C8(&manager->field_0x70C, lbl_805F4BF0);
    fn_80335808(&manager->field_0x724);
    for (int i = 0; i < 2; i++) {
        UnkEntry_80178B5C *entry = manager->GetEntry(i);

        fn_8016EF10(entry);
        fn_8016EF74(&entry->field_0x1C, 0);
        fn_8016F2DC(&entry->field_0x28);
        fn_8016F62C(&entry->field_0x2C);
        fn_8016F674(&entry->field_0x44, 0.0f);
        if (arg1) {
            fn_8016EFE8(&entry->field_0x20);
        }
    }
    if (!arg1) {
        if (fn_8016EF84(&manager->field_0x728[0].field_0x20) > 0) {
            fn_8016EF8C(&manager->field_0x728[0].field_0x20, -1);
        } else {
            fn_8016EF8C(&manager->field_0x728[0].field_0x20,
                        -fn_8016EF84(&manager->field_0x728[0].field_0x20));
            fn_8016EF8C(&manager->field_0x728[0].field_0x20, 5);
        }
    }
}

/* Resets the stage state, copies the manager's two starting values to the stage clock, takes
 * one from entry 0's count when it is positive and resets both entries (behaviour from its
 * body). */
extern "C" void fn_80178B80(UnkManager_80079808 *manager) {
    fn_8016F1C8(&manager->field_0x70C, lbl_805F4BF0);
    lbl_8057D6A0.field_0x88.field_0x8 = manager->field_0x4;
    lbl_8057D6A0.field_0x88.field_0xC = manager->field_0x8;
    if (fn_8016EF84(&manager->field_0x728[0].field_0x20) > 0) {
        fn_8016EF8C(&manager->field_0x728[0].field_0x20, -1);
    }
    for (int i = 0; i < 2; i++) {
        UnkEntry_80178B5C *entry = manager->GetEntry(i);

        fn_8016EF10(entry);
        fn_8016EF74(&entry->field_0x1C, 0);
        fn_8016F2DC(&entry->field_0x28);
        fn_8016F62C(&entry->field_0x2C);
        fn_8016F674(&entry->field_0x44, 0.0f);
    }
}

extern "C" UnkEntry_80178B5C *fn_80178B5C(UnkManager_80079808 *manager, int index) {
    return manager->GetEntry(index);
}

extern "C" void fn_80178B20(UnkEntry_80178B5C *entry, s32 delta) {
    fn_8016EF8C(&entry->field_0x20, fn_8016F288(&entry->field_0x28, delta));
}

StageManager::StageManager(s32 stageId, bool arg1)
    : StageBase::Base(1), field_0x08(0), field_0x28(1), field_0x29(arg1) {
    TBGReadManager::SetPaused(true);
    field_0x0C = 0;
    fn_802038B4(&lbl_8057D6A0.field_0xA8, stageId);
    field_0x14 = 0;
    lbl_805EF320 = this;
    UnkManager_80178678::Instance()->field_0x0 = arg1;
    if (lbl_8057D6A0.field_0xCC.field_0x5A || arg1) {
        fn_802BEBE0(-1);
    } else {
        fn_802BEBE0(lbl_8057D6A0.field_0xA8.field_0x0);
    }
    UnkManager_80074470::Instance()->fn_80175F18();
    field_0x08 = 0;
    fn_8003AE90();
    Singleton<UnkManager_80044254, CreateStatic<UnkManager_80044254> >::Instance()->SetAlpha(1.0f);
}

StageManager::~StageManager() {
    fn_80203890(&lbl_8057D6A0.field_0xA8);
    lbl_805EF320 = 0;
    fn_801D4C5C(
        Singleton<UnkSoundManager_80053164, CreateStatic<UnkSoundManager_80053164> >::Instance());
    fn_802BEBE0(-1);
}

extern "C" void fn_80178784(StageManager *manager) {
    UnkManager_80074470 *actionManager = UnkManager_80074470::Instance();
    actionManager->field_0x10 = 2;
    TPauseManager *pauseManager = fn_800BADE8();
    fn_801E2F28(pauseManager);
    fn_801E2EDC(pauseManager);
    pauseManager->field_0x30 = 0;
    manager->field_0x0C = 1;
}

/* Requests the ending step (behaviour from its body). */
extern "C" void fn_80178778(StageManager *manager) {
    manager->field_0x08 = 3;
}

/* Runs the current step: starts the stage (steps 0 and 1, moving to 2 once loading has started),
 * runs it (2) or ends it (3, returning the action manager's result) (behaviour from its body). */
int StageManager::UnkSlot1() {
    switch (field_0x08) {
    case 0:
        if (fn_80178020()) {
            field_0x08 = 2;
            TPauseManager *pauseManager = fn_800BADE8();
            pauseManager->field_0x30 = 1;
            UnkManager_80074470::Instance()->fn_80175EEC(2, false);
        } else {
            field_0x08 = 1;
        }
        break;
    case 1:
        if (fn_80177FC8()) {
            field_0x08 = 2;
            TPauseManager *pauseManager = fn_800BADE8();
            pauseManager->field_0x30 = 1;
            UnkManager_80074470::Instance()->fn_80175EEC(2, false);
        }
        break;
    case 2:
        fn_80177D88();
        break;
    case 3:
        fn_80177E04();
        return UnkManager_80074470::Instance()->field_0x10;
    }
    return 1;
}

/* The second start step of UnkSlot1: creates the stage's tasks, sets up its systems, the stage
 * message data and the fog, then starts loading the stage data like fn_80177FC8 (behaviour from
 * its body). Returns whether loading started.
 * Not matching: 4 of 280 words differ in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) (r29 vs
 * r28 for the new TFogSet temporary at +0x3BC..+0x3E0). */
bool StageManager::fn_80178020() {
    int act;
    int stage;

    fn_80178C54(UnkManager_80079808::Instance(), true);

    Task *setParent = UnkTaskManager_8001C4F8::Instance()->GetLayer(6);
    new SetManagerTask(setParent);
    new TStageInitalizeTask(setParent, 1);
    fn_801D2DE8(0);
    fn_801D2DE8(3);
    UnkManager_80178678::Instance();
    if (fn_8025DD20()) {
        lbl_8057D6A0.field_0xA8.field_0x18 = 1;
    }
    if (!field_0x29 && !lbl_8057D6A0.field_0xCC.field_0x5A &&
        !(UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 4)) {
        fn_801D3980(setParent, lbl_8057D6A0.field_0xA8.field_0x0);
    }

    Task *commandParent = UnkTaskManager_8001C4F8::Instance()->GetLayer(8);
    Singleton<UnkCharCommandManager_8009978C,
              CreateStatic<UnkCharCommandManager_8009978C> >::Instance()
        ->fn_801D9E4C();
    new CharCommandManagerTask(commandParent);

    Task *collisionParent = UnkTaskManager_8001C4F8::Instance()->GetLayer(9);
    new SonicteamUSA::System::CharaColli::CharaColliManageTask(collisionParent);

    Task *effectParent = UnkTaskManager_8001C4F8::Instance()->GetLayer(16);
    new Effect::PJS::EffectTask(effectParent, 0x100000);

    if (lbl_8057D6A0.field_0x38.rom == 4 || lbl_8057D6A0.field_0x38.rom == 5) {
        new TStageKeyNoInput(setParent, 60.0f);
    }
    fn_802064E4();
    UnkTaskManager_8001C4F8::Instance()->GetLayer(10);
    LandDispManager::CreateAll();

    act = lbl_8057D6A0.field_0xA8.field_0x4;
    float mipmapK = TGameDefaultParam::Instance()->field_0x10[act].field_0xA4;
    lbl_8057D6A0.field_0x60.field_0x14 = mipmapK;
    UnkManager_8003A840::Instance()->field_0x180C = mipmapK;
    fn_801D1E64(UnkManager_8003A840::Instance()->s_worldTable[0].disp);

    Task *stageParent = UnkTaskManager_8001C4F8::Instance()->GetLayer(15);
    fn_801E769C(stageParent);
    fn_80058A04(stageParent);
    UnkManager_8006D6A8::Instance()->fn_8016E108(stageParent, lbl_8057D6A0.field_0xA8.field_0x4);
    fn_8029773C(stageParent);
    UnkTaskManager_8001C4F8::Instance()->GetLayer(3);
    field_0x14 = 0;

    stage = lbl_8057D6A0.field_0xA8.field_0x0;
    fn_801D6340(
        Singleton<UnkSoundManager_80053164, CreateStatic<UnkSoundManager_80053164> >::Instance(),
        lbl_8057D6A0.field_0xA8.field_0x4, stage, lbl_8057D6A0.field_0xCC.field_0x58);
    if (field_0x29 || lbl_8057D6A0.field_0xCC.field_0x5A) {
        fn_801D4E78(Singleton<UnkSoundManager_80053164,
                              CreateStatic<UnkSoundManager_80053164> >::Instance());
    }

    char stageName[32];
    sprintf(stageName, "stg%04d", lbl_8057D6A0.field_0xA8.field_0x0);
    field_0x20 = boost::shared_ptr<TMessageDisp>(new TMessageDisp(stageName, true));
    fn_801FB0BC(UnkManager_80109D64::Instance(), boost::weak_ptr<TMessageDisp>(field_0x20));
    fn_802E597C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                boost::weak_ptr<TMessageDisp>(field_0x20));

    fn_800CB86C(UnkOwnerManager_800C9B84::Instance(), lbl_8057D6A0.field_0xA8.field_0x0,
                lbl_8057D6A0.field_0xA8.field_0x4);
    Singleton<Unk801A2AF4, CreateStatic<Unk801A2AF4> >::Instance()->fn_801A2940();
    UnkTaskGroup_801D0A78::Instance()->fn_801D0940();
    Singleton<UnkFollowerManager_80099954, CreateStatic<UnkFollowerManager_80099954> >::Instance()
        ->InitStage(lbl_8057D6A0.field_0xA8.field_0x0);
    UnkObject_801723E0::Instance();
    fn_801773E4();
    Vibration::Manager::Instance()->Start();
    fn_801743BC(UnkObject_801723E0::Instance());
    fn_800C03AC();

    const UnkRecord_80176C3C *record =
        UnkObject_800B74B4::Instance()->FindRecord(lbl_8057D6A0.field_0xA8.field_0x0);
    if (record != 0 && record->field_0xC != 0) {
        record->field_0xC();
    }
    fn_80344420();
    field_0x18 = boost::shared_ptr<TFogSet>(
        new TFogSet(UnkLayerManager_80046178::Instance()->GetLevel(2), 0));
    // The same load start as fn_80177FC8, written out here: the original repeats the body.
    if (fn_801774B4(true)) {
        lbl_8057D6A0.field_0xC.field_0x24 = 1.0f;
        lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
        lbl_8057D6A0.field_0xC.field_0x18 = 1.0f;
        fn_80336FE4(&lbl_8057D6A0.field_0x88);
        return true;
    }
    return false;
}

/* The first start step of UnkSlot1: starts loading the stage data in the background and, once it
 * has started, resets the game speed values and the stage clock (behaviour from its body). Returns
 * whether loading started. */
bool StageManager::fn_80177FC8() {
    if (fn_801774B4(true)) {
        lbl_8057D6A0.field_0xC.field_0x24 = 1.0f;
        lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
        lbl_8057D6A0.field_0xC.field_0x18 = 1.0f;
        fn_80336FE4(&lbl_8057D6A0.field_0x88);
        return true;
    }
    return false;
}

extern "C" void fn_80177FA4(UnkManager_80117578 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->m_flags |= 1;
        manager->field_0x0 = 0;
    }
}

/* The ending step of UnkSlot1: runs the current stage record's end callback, shuts down the stage's
 * systems, releases the stage data and the stage archive and resets the action manager (behaviour
 * from its body). Always returns true. */
bool StageManager::fn_80177E04() {
    int stage = lbl_8057D6A0.field_0xA8.field_0x0;
    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(stage);

    if (record != 0 && record->field_0x18 != 0) {
        record->field_0x18();
    }
    fn_803443CC();
    fn_80177FA4(Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance());
    fn_802E5958(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance());
    fn_801FAFFC(UnkManager_80109D64::Instance());
    fn_8004FF84(Singleton<UnkManager_80013BC4, CreateStatic<UnkManager_80013BC4> >::Instance());
    fn_800C0388();
    fn_801743B8(UnkObject_801723E0::Instance());
    fn_801D615C(
        Singleton<UnkSoundManager_80053164, CreateStatic<UnkSoundManager_80053164> >::Instance(),
        lbl_8057D6A0.field_0xCC.field_0x58);
    fn_80206494();
    Singleton<UnkCharCommandManager_8009978C,
              CreateStatic<UnkCharCommandManager_8009978C> >::Instance()
        ->fn_801D9E00();
    LandDispManager::FinishAll();
    UnkTaskManager_8001C4F8::Instance()->ResetScene();
    fn_801DCCA8(
        Singleton<UnkCharInfoTable_800DDF20, CreateStatic<UnkCharInfoTable_800DDF20> >::Instance());
    fn_801D2D14(0);
    fn_801D2D14(3);
    Singleton<Unk801A2AF4, CreateStatic<Unk801A2AF4> >::Instance()->fn_801A2540();
    fn_800CB820(UnkOwnerManager_800C9B84::Instance());
    fn_800C8B80(Singleton<UnkWorld_80021B08, CreateStatic<UnkWorld_80021B08> >::Instance());
    fn_80177494();
    fn_801773AC();
    Vibration::Manager::Instance()->Reset();
    fn_80411714();
    field_0x14 = 0;
    if (lbl_805EF318 != 0) {
        delete lbl_805EF318;
        lbl_805EF318 = 0;
    }
    UnkManager_80074470::Instance()->fn_80174504();
    return true;
}

/* The running step of UnkSlot1: updates the action manager and, while field_0x0C is set,
 * requests action 16 in action states 3 to 6 and 11 to 14 (behaviour from its body). Always
 * returns true. */
bool StageManager::fn_80177D88() {
    UnkManager_80074470::Instance()->fn_80174544();
    if (field_0x0C) {
        switch (UnkManager_80074470::Instance()->field_0x8) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 11:
        case 12:
        case 13:
        case 14:
            UnkManager_80074470::Instance()->fn_80175EEC(16, false);
            break;
        }
    }
    return true;
}

extern "C" StageManager *fn_80177D14(void) {
    return lbl_805EF320;
}

extern "C" u8 fn_80177CF8(void) {
    if (lbl_805EF320 != 0) {
        return lbl_805EF320->field_0x14;
    }
    return 0;
}

/* Returns whether there is a current StageManager whose stage archive is loaded (behaviour from
 * its body). */
extern "C" bool fn_80177CB8(void) {
    if (lbl_805EF320 != 0 && lbl_805EF318 != 0) {
        return fn_8004CAF8(lbl_805EF318);
    }
    return false;
}

extern "C" boost::shared_ptr<TMessageDisp> fn_80177C80(void) {
    if (lbl_805EF320 != 0) {
        return lbl_805EF320->field_0x20;
    }
    return boost::shared_ptr<TMessageDisp>();
}

/* Loads the message data called name, or the current stage's "stgNNNN" data when name is null,
 * into the current StageManager, starts showing it and returns it (behaviour from its body).
 * Without a current StageManager it only notifies UnkManager_80117514. */
extern "C" boost::shared_ptr<TMessageDisp> fn_8017792C(const char *name) {
    if (lbl_805EF320 != 0) {
        fn_801FAFFC(UnkManager_80109D64::Instance());
        lbl_805EF320->field_0x20.reset();
        if (name != 0) {
            lbl_805EF320->field_0x20 =
                boost::shared_ptr<TMessageDisp>(new TMessageDisp(name, true));
        } else {
            char stageName[32];

            sprintf(stageName, "stg%04d", lbl_8057D6A0.field_0xA8.field_0x0);
            lbl_805EF320->field_0x20 =
                boost::shared_ptr<TMessageDisp>(new TMessageDisp(stageName, true));
        }
        fn_801FB0BC(UnkManager_80109D64::Instance(),
                    boost::weak_ptr<TMessageDisp>(lbl_805EF320->field_0x20));
        fn_802E597C(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance(),
                    boost::weak_ptr<TMessageDisp>(lbl_805EF320->field_0x20));
        return lbl_805EF320->field_0x20;
    }
    //! @bug Without a current StageManager this still resets and returns the shared pointer at
    //! 0x20 of the null pointer.
    lbl_805EF320->field_0x20.reset();
    fn_802E5958(Sonicteam::System::Singleton<
                UnkManager_80117514,
                Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance());
    return lbl_805EF320->field_0x20;
}

/* Ends the message the current stage shows and releases the stage's message data (behaviour from
 * its body). */
extern "C" void fn_8017786C(void) {
    StageManager *manager = lbl_805EF320;

    fn_801FAFFC(UnkManager_80109D64::Instance());
    if (manager->field_0x20) {
        manager->field_0x20.reset();
    }
}

extern "C" bool fn_80177860(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 >> 22) & 1;
}

/* Called when the stage's PATH.PTP data has been read: wraps it in a table and passes its paths
 * to the collision manager; stage 403 also places them along the x axis (behaviour from its
 * body; the meaning of stage 403 is not known). */
extern "C" void fn_8017777C(int size, void *arg) {
    SonicteamUSA::System::UnkPathPoints_80016AAC **paths;

    lbl_805EF324 = new UnkTable_8040E61C(lbl_805EF31C);
    paths = static_cast<SonicteamUSA::System::UnkPathPoints_80016AAC **>(lbl_805EF324->field_0x14);
    UnkPathManager_8001B494::Instance()->fn_8001E20C(paths);
    if (lbl_8057D6A0.field_0xA8.field_0x0 == 403) {
        UnkBss_80570B50 bounds(lbl_805E07A0, Fn8040Vector3(1.0f, 0.0f, 0.0f));

        UnkPathManager_8001B494::Instance()->fn_8001D9C0(paths, &lbl_805E07A0, lbl_805E07B8, 0, 0,
                                                         bounds, fn_80177860, 0);
    }
}

/* Called when the stage archive is loaded: loads the path data (PATH.PTP) in the background when
 * the manager's byte at 0x28 is set, and creates the block manager from each .BDT entry and
 * registers each .ADB entry (texture change data) with UnkManager_80013BC4 (behaviour from its
 * body). */
extern "C" void fn_801775B0(void *manager) {
    UnkArchiveHeader_8004CFB0 *header;

    printf("ステージデータコールバック\n");
    header = lbl_805EF318->m_header;
    for (int index = 2; index < header->m_entryCount + 2; index++) {
        /* Entries are indexed from 0x34 into the header, as fn_8004CA28 does. */
        UnkArchiveEntry_8004CA28 *entry = reinterpret_cast<UnkArchiveEntry_8004CA28 *>(
            reinterpret_cast<u8 *>(header) + index * sizeof(UnkArchiveEntry_8004CA28) + 0x34);

        if (strcmp(entry->name, "PATH.PTP") == 0) {
            if (static_cast<StageManager *>(manager)->field_0x28) {
                printf("パスPATH.PTPの読み込み\n");
                lbl_805EF31C = fn_80049B90(entry->field_0x2C, 2);
                if (lbl_805EF31C != 0) {
                    fn_8004C748(lbl_805EF318, index, lbl_805EF31C, fn_8017777C, 0);
                }
                printf("パスPATH.PTPの読み込み完了\n");
            }
        } else if (strstr(entry->name, "BDT") != 0) {
            printf("ブロックデータ%sの読み込み\n", entry->name);
            UnkBlockFile_8003AB68 *data =
                static_cast<UnkBlockFile_8003AB68 *>(fn_8004C358(lbl_805EF318, index, 0, 0));
            TBlockManage *blocks =
                new TBlockManage(UnkTaskManager_8001C4F8::Instance()->GetLayer(10), 0, 0, 0);
            blocks->fn_8003AB68(data);
            printf("ブロックデータ%sの読み込み完了\n", entry->name);
        } else if (strstr(entry->name, "ADB") != 0) {
            printf("テクスチャデータチェンジデータ%sの読み込み\n", entry->name);
            void *data = fn_8004C358(lbl_805EF318, index, 0, 0);
            fn_8004FE88(UnkManagerSingleton_80013BC4::Instance(), data);
            printf("テクスチャデータチェンジデータ%sの読み込み完了\n", entry->name);
        }
    }
}

/* Opens the current stage's data archive, stgNNNN/stgNNNN_dat.one. With background set the read
 * is queued and fn_801775B0 runs when it finishes; the result is whether it was queued. Otherwise
 * the archive is read at once, fn_801775B0 runs and the result is true. It is false when the
 * archive object cannot be allocated (behaviour from its body). */
bool StageManager::fn_801774B4(bool background) {
    char path[24];

    lbl_805EF31C = 0;
    lbl_805EF324 = 0;
    lbl_805EF318 = 0;
    sprintf(path, "stg%04d/stg%04d_dat.one", lbl_8057D6A0.field_0xA8.field_0x0,
            lbl_8057D6A0.field_0xA8.field_0x0);
    lbl_805EF318 = new UnkFile_8004CFB0(0, 0);
    if (lbl_805EF318 == 0) {
        return false;
    }
    if (background) {
        printf("%s を裏読み開始\n", path);
        return fn_8004CC6C(lbl_805EF318, path, fn_801775B0, this, 0, 0);
    }
    printf("%s を完了読み開始\n", path);
    fn_8004CDF4(lbl_805EF318, path);
    fn_801775B0(this);
    return true;
}

/* Forwards to fn_8017743C. */
void StageManager::fn_80177494() {
    fn_8017743C(this);
}

/* Releases the stage's collision data, table and file (behaviour from its body). */
extern "C" void fn_8017743C(StageManager *manager) {
    UnkPathManager_8001B494::Instance()->fn_8001E358();
    if (lbl_805EF324 != 0) {
        delete lbl_805EF324;
        lbl_805EF324 = 0;
    }
    if (lbl_805EF31C != 0) {
        fn_80049B34(lbl_805EF31C);
        lbl_805EF31C = 0;
    }
}

/* Reloads the render manager's lights for the current stage (behaviour from its body). */
void StageManager::fn_801773E4() {
    int stage;

    UnkRenderManagerSingleton_800289B0::Instance()->m_appliedEntry = -1;
    UnkRenderManagerSingleton_800289B0::Instance()->ResetEntries();
    stage = lbl_8057D6A0.field_0xA8.field_0x0;
    UnkRenderManagerSingleton_800289B0::Instance()->LoadStageLights(stage);
    UnkRenderManagerSingleton_800289B0::Instance()->CreateLights();
}

/* Removes the scene's lights and any lights added on top of them from the render manager
 * (behaviour from its body). */
void StageManager::fn_801773AC() {
    UnkRenderManager_800289B0 *renderManager = UnkRenderManagerSingleton_800289B0::Instance();

    renderManager->RemoveSceneLights();
    renderManager->RemoveAddedLights();
}
