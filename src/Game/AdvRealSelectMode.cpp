/* AdvReal::SelectMode::Phase (file name inferred from the namespace/class name): the mode select
 * menu. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/AdvRealSelectMode.h"
#include "Game/CSD/csdmNode.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_802B7CC0.h"
#include "Game/fn_802BF244.h"
#include "Game/fn_80353808.h"
#include "Game/TGiNumberDisplay.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkState_802C7FC0.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801AC1B4.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/fn_802C8308.h"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Chao::CSD::Vector2;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace SelectMode {

/* The menu position: cur.field_0x0 and field_0x4 the story stage (column, row), field_0x8 the
 * expert icon below it, field_0xC and field_0x10 the extra column (names of the meanings
 * inferred). */
static UnkState_802C7FC0 s_settings;

static const char *s_projectName = "csdFiles/SelectMode";

/* The scene tours of the menu. */
static const char *const s_tourNames[3] = {"SelectMode", "IconsBG", "Star"};

/* The "mission_picture" pattern of each stage (index: stage table index). */
static const int s_stagePatterns[0x3B] = {
    0,    0,    0,    0,    0,    0,    1,    2,    3,    4,    5,    6,    7,    8,    9,
    0xA,  0xB,  0xC,  0xD,  0xE,  0xF,  0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0,    0x16, 0x17,
    0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0};

class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    bool UnkSlot1();
    bool UnkSlot2();
    void fn_802C7AAC(int state, bool restart);
    void fn_802C7A84();
    void fn_802C7A0C();
    void fn_802C7300();
    void fn_802C6FB0(bool panelOpen);
    void fn_802C5F60(int stage, int picture, bool selected, bool panelOpen);
    void fn_802C6784(int stage, int picture, int slot, bool selected, bool panelOpen);
    void fn_802C4828();
    void fn_802C47E8();
    bool fn_802C4628();
    void fn_802C4448();
    static void fn_802C7E9C();
    void fn_802C4334();
    void fn_802C485C();
    void fn_802C4F28(bool clearIcons, bool clearLines);
    void fn_802C5304(int stage);
    void fn_802C54A0(int stage, int picture, bool selected, bool panelOpen);

    /* 0x00 */ int m_state;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int m_step;
    /* 0x0C */ Chao::CSD::CProject *m_project;
    /* 0x10 */ UnkSceneTourList_8003CEF8 m_tours;
    /* 0x1C */ bool m_busy; /* a tour is still running (name inferred) */
    /* 0x1D */ bool field_0x1D;
    /* 0x20 */ boost::shared_ptr<SavedataAnalyzer::StoryCheck> field_0x20;
    /* 0x28 */ int field_0x28;
    /* 0x2C */ int field_0x2C;
    /* 0x30 */ int field_0x30;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x34);

/* Clears the selections (behaviour from the body). */
void Phase::phaseImpl::fn_802C7E9C() {
    s_settings.cur.field_0x0 = 0;
    s_settings.cur.field_0x4 = 2;
    s_settings.cur.field_0x8 = false;
    s_settings.cur.field_0xC = 5;
    s_settings.cur.field_0x10 = false;
}

Phase::phaseImpl::phaseImpl()
    : m_state(0), field_0x20(boost::shared_ptr<SavedataAnalyzer::StoryCheck>(
                      new SavedataAnalyzer::StoryCheck(fn_800BB74C()))) {
    memset(&field_0x28, 0, 0xC);
    fn_80173834(0.0f, 1);
    field_0x20->fn_801ABDB8();
}

/* Matching workaround: #pragma auto_inline on/reset as in Game/AdvRealMovie.cpp keeps
 * boost::checked_delete<phaseImpl> out of line. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {}
#pragma auto_inline reset

/* Runs the state's step; returns true. */
bool Phase::phaseImpl::UnkSlot1() {
    switch (m_state) {
    case 0:
        fn_802C7A0C();
        break;
    case 1:
        fn_802C7300();
        break;
    case 2:
        fn_802C4828();
        break;
    case 3:
        fn_802C47E8();
        break;
    }
    m_busy = m_tours.fn_8003CDF4();
    return true;
}

/* Enters a state; the step restarts at 0 when restarting, otherwise at 1. State 3 also starts a
 * fade out. */
void Phase::phaseImpl::fn_802C7AAC(int state, bool restart) {
    m_state = state;
    if (restart) {
        m_step = 0;
    } else {
        m_step = 1;
    }
    s_settings.dirty = true;
    if (m_state == 3) {
        fn_80173878(1.0f, 0, 1);
    }
}

/* Enters the state stored in field_0x4. */
void Phase::phaseImpl::fn_802C7A84() {
    fn_802C7AAC(field_0x4, field_0x1D);
}

/* State 0: loads the project and enters state 1 (music 3), otherwise state 4. */
void Phase::phaseImpl::fn_802C7A0C() {
    if (fn_802C4628()) {
        fn_802C4448();
        fn_802C7AAC(1, true);
        fn_802C6FB0(1);
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(3);
    } else {
        fn_802C7AAC(4, true);
    }
}

/* State 2: leaves the menu once no tour runs. */
void Phase::phaseImpl::fn_802C4828() {
    if (!m_busy) {
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            1);
    }
}

/* State 3: once the fade is done, stops the music and returns to phase 0. */
void Phase::phaseImpl::fn_802C47E8() {
    if (fn_80044E10() == 1) {
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(0);
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            0);
    }
}

/* The rank icons of the three parts in the information panel. */
static const char *s_rankNodes[3] = {"rank_dark", "rank_normal", "rank_hero"};

/* Like fn_802C5F60 for extra stage slot (icon "1" to "10" of the "IconsBG" tour); picture is
 * unused (parameter names inferred). */
void Phase::phaseImpl::fn_802C6784(int stage, int picture, int slot, bool selected,
                                   bool panelOpen) {
    char iconName[0x20];
    sprintf(iconName, "%d", slot + 1);
    RCPtr<CNode> icon =
        m_tours.fn_8003CEAC(s_tourNames[1])->fn_8003CBEC().Get()->fn_803666B4(iconName);
    if (icon == lbl_805EE11C) {
        return;
    }
    RCPtr<CNode> cursor =
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4("cursor");
    if (selected) {
        RCPtr<CNode> mission = m_tours.fn_8003CEAC(s_tourNames[0])
                                   ->fn_8003CBEC()
                                   .Get()
                                   ->fn_803666B4("mission_picture");
        mission.Get()->SetPattern(s_stagePatterns[stage]);
        cursor.Get()->SetHidden(0);
        icon.Get()->GetTranslation();
        Vector2 position = icon.Get()->GetTranslation();
        cursor.Get()->SetTranslation(position);
        cursor.Get()->SetScaleX(0.5f);
        cursor.Get()->SetScaleY(0.5f);

        RCPtr<CNode> text =
            m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003CBEC().Get()->fn_803666B4("text");
        text.Get()->SetPattern(1);
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("key_no")
            .Get()
            ->SetHidden(1);
        for (int i = 0; i < 3; i++) {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_rankNodes[i])
                .Get()
                ->SetHidden(1);
        }
        const UnkRecord_801E5684 &saved = fn_800BB74C()->field_0x0.field_0x30.field_0x78[stage];
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4(s_rankNodes[2])
            .Get()
            ->SetHidden(0);
        if (saved.field_0x4[1].field_0x0) {
            switch (saved.field_0x4[1].field_0x4) {
            case 0:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(0);
                break;
            case 1:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(1);
                break;
            case 2:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(2);
                break;
            case 3:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(3);
                break;
            case 4:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(4);
                break;
            }
        } else {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_rankNodes[2])
                .Get()
                ->SetPattern(5);
        }
        if (panelOpen) {
            fn_802C5304(stage);
            field_0x28 = 2;
            field_0x2C = stage;
        }
    }
}

/* Updates the expert icon of picture ("%04d" of the "Star" tour) for stage; when selected, moves
 * the half-size cursor onto it and fills in the panel with the second part's rank only; when
 * panelOpen is set (the stage's panel is open) also the keys, and the panel shows this stage in
 * mode 2. Returns early when the icon is missing (parameter names inferred). stage must index the
 * stage table and the save records (unchecked). */
void Phase::phaseImpl::fn_802C5F60(int stage, int picture, bool selected, bool panelOpen) {
    char iconName[0x20];
    sprintf(iconName, "%04d", picture);
    RCPtr<CNode> icon =
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4(iconName);
    if (icon == lbl_805EE11C) {
        return;
    }
    RCPtr<CNode> cursor =
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4("cursor");
    if (selected) {
        RCPtr<CNode> mission = m_tours.fn_8003CEAC(s_tourNames[0])
                                   ->fn_8003CBEC()
                                   .Get()
                                   ->fn_803666B4("mission_picture");
        mission.Get()->SetPattern(s_stagePatterns[stage]);
        cursor.Get()->SetHidden(0);
        icon.Get()->GetTranslation();
        Vector2 position = icon.Get()->GetTranslation();
        cursor.Get()->SetTranslation(position);
        cursor.Get()->SetScaleX(0.5f);
        cursor.Get()->SetScaleY(0.5f);

        RCPtr<CNode> text =
            m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003CBEC().Get()->fn_803666B4("text");
        text.Get()->SetPattern(1);
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("key_no")
            .Get()
            ->SetHidden(1);
        for (int i = 0; i < 3; i++) {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_rankNodes[i])
                .Get()
                ->SetHidden(1);
        }
        const UnkRecord_801E5684 &saved = fn_800BB74C()->field_0x0.field_0x30.field_0x78[stage];
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4(s_rankNodes[2])
            .Get()
            ->SetHidden(0);
        if (saved.field_0x4[1].field_0x0) {
            switch (saved.field_0x4[1].field_0x4) {
            case 0:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(0);
                break;
            case 1:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(1);
                break;
            case 2:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(2);
                break;
            case 3:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(3);
                break;
            case 4:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[2])
                    .Get()
                    ->SetPattern(4);
                break;
            }
        } else {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_rankNodes[2])
                .Get()
                ->SetPattern(5);
        }
        if (panelOpen) {
            fn_802C5304(stage);
            field_0x28 = 2;
            field_0x2C = stage;
        }
    }
}

/* Runs the menu (state 1): step 0 opens the three tours and goes to step 3; step 3 moves the
 * selection over the story grid (column, row), the expert icon below a story stage (expert) and
 * the extra row (slot, extra) with the pad directions, opens the panel on confirm when the
 * stage has save data and leaves on cancel (step 2); step 4 starts the stage on confirm or closes
 * the panel on cancel; step 2 closes the tours and hands over to fn_802C7A84. Steps 3 and 4 wait
 * while m_busy is set (names of the steps inferred). The lookups must not return -1 when the
 * selection is confirmed (unchecked). */
void Phase::phaseImpl::fn_802C7300() {
    switch (m_step) {
    case 0:
        m_tours.fn_8003C8D8(s_tourNames[0], true);
        m_tours.fn_8003C8D8(s_tourNames[1], true);
        m_tours.fn_8003C8D8(s_tourNames[2], true);
        m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003DA58("HiLiteOpen", 1);
        m_tours.fn_8003CEAC(s_tourNames[1])->fn_8003DA58("HiLiteOpen", 1);
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003DA58("HiLiteOpen", 1);
        fn_802C4F28(true, true);
        m_step = 3;
        break;
    case 3:
        if (!m_busy) {
            int column = s_settings.cur.field_0x0;
            int row = s_settings.cur.field_0x4;
            bool expert = s_settings.cur.field_0x8;
            int slot = s_settings.cur.field_0xC;
            bool extra = s_settings.cur.field_0x10;
            if (fn_802B7D5C(3, 4)) {
                if (extra) {
                    if (--slot < 0) {
                        slot = 0;
                    }
                } else if (expert) {
                    expert = false;
                } else {
                    row--;
                    if (fn_802BF2EC(column, row, true) != -1) {
                        expert = true;
                    } else {
                        expert = false;
                    }
                }
            } else if (fn_802B7D5C(4, 4)) {
                if (extra) {
                    if (++slot > 9) {
                        slot = 9;
                    }
                } else if (expert) {
                    row++;
                    if (fn_802BF3C0(column, row, false) != -1) {
                        expert = false;
                    }
                } else if (fn_802BF2EC(column, row, true) != -1) {
                    expert = true;
                } else {
                    row++;
                }
            } else if (fn_802B7D5C(5, 4)) {
                if (extra) {
                    extra = false;
                } else {
                    column--;
                    if (expert && fn_802BF3C0(column, row, false) != -1) {
                        expert = false;
                    }
                }
            } else if (fn_802B7D5C(6, 4)) {
                if (!extra && column == 5) {
                    extra = true;
                } else {
                    column++;
                    if (expert && fn_802BF3C0(column, row, false) != -1) {
                        expert = false;
                    }
                }
            } else if (fn_802B7D5C(1, 4)) {
                UnkObject_800BB74C *save = fn_800BB74C();
                bool played = false;
                if (extra) {
                    if (save->field_0x0.field_0x30.field_0x78[fn_802BF244(slot, false)].field_0x0 >
                        0) {
                        played = true;
                    }
                } else if (save->field_0x0.field_0x30.field_0x78[fn_802BF3C0(column, row, false)]
                               .field_0x0 > 0) {
                    played = true;
                }
                if (played) {
                    m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003DA58("SelectOpen", 1);
                    m_tours.fn_8003CEAC(s_tourNames[1])->fn_8003DA58("SelectOpen", 1);
                    m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003DA58("SelectOpen", 1);
                    fn_802C4F28(true, false);
                    m_step = 4;
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE003, 0, NULL);
                } else {
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE005, 0, NULL);
                }
            } else if (fn_802B7D5C(2, 4)) {
                field_0x4 = 2;
                field_0x1D = true;
                m_step = 2;
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE004, 0, NULL);
            }

            if (column != s_settings.cur.field_0x0 || row != s_settings.cur.field_0x4 ||
                expert != s_settings.cur.field_0x8 || slot != s_settings.cur.field_0xC ||
                extra != s_settings.cur.field_0x10) {
                bool moved = false;
                if (fn_802BF3C0(column, row, false) != -1) {
                    s_settings.cur.field_0x0 = column;
                    s_settings.cur.field_0x4 = row;
                    s_settings.cur.field_0x8 = expert;
                    moved = true;
                }
                if (extra != s_settings.cur.field_0x10) {
                    /* The extra row has two slots per story row. */
                    if (extra) {
                        s_settings.cur.field_0xC = s_settings.cur.field_0x4 * 2;
                        slot = s_settings.cur.field_0xC;
                    } else {
                        s_settings.cur.field_0x4 = s_settings.cur.field_0xC / 2;
                        slot = s_settings.cur.field_0xC;
                    }
                    s_settings.cur.field_0x10 = extra;
                    moved = true;
                }
                if (slot != s_settings.cur.field_0xC) {
                    s_settings.cur.field_0xC = slot;
                    moved = true;
                }
                if (moved) {
                    fn_801D560C(Singleton<UnkSoundManager_80053164,
                                          CreateStatic<UnkSoundManager_80053164> >::Instance(),
                                0xE002, 0, NULL);
                }
            }
        }
        fn_802C6FB0(false);
        break;
    case 4:
        if (!m_busy) {
            if (fn_802B7D5C(1, 4)) {
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE003, 0, NULL);
                fn_802C4334();
                fn_802C7AAC(3, true);
#if defined(VERSION_GUPE8P)
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                    ->field_0x11C[0] = fn_802B7CE0();
#else
                /* Matching workaround: Japan and PAL make the same two calls but store
                 * nothing; the source form behind that (possibly an inline whose body differs
                 * by region) is unknown, so the calls are written out. Revisit when the field's
                 * setter or another user of fn_802B7CE0 is recovered. */
                fn_802B7CE0();
                Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance();
#endif
            } else if (fn_802B7D5C(2, 4)) {
                m_step = 3;
                m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003DA58("SelectClose", 1);
                m_tours.fn_8003CEAC(s_tourNames[1])->fn_8003DA58("SelectClose", 1);
                m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003DA58("SelectClose", 1);
                fn_802C4F28(false, false);
                fn_801D560C(Singleton<UnkSoundManager_80053164,
                                      CreateStatic<UnkSoundManager_80053164> >::Instance(),
                            0xE004, 0, NULL);
                field_0x28 = 0;
            }
        }
        fn_802C6FB0(true);
        break;
    case 2:
        m_tours.fn_8003CEAC(s_tourNames[2])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("cursor")
            .Get()
            ->fn_8036AEE0(0);
        m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003DA58("HiLiteClose", 1);
        m_tours.fn_8003CEAC(s_tourNames[1])->fn_8003DA58("HiLiteClose", 1);
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003DA58("HiLiteClose", 1);
        fn_802C4F28(true, true);
        field_0x28 = 0;
        fn_802C7A84();
        break;
    }
}

/* Shows the stage select (mode 3 of the information panel): for every cell of the story grid (6
 * columns of 5 rows), hides the expert icon ("%04d" of the "Star" tour) of fn_802BF2EC's stage
 * when its filtered lookup gives none, and updates the story stage (fn_802C54A0) and the expert
 * stage (fn_802C5F60) of the cell, the selected cell being the one in s_settings; then the ten
 * extra stages (fn_802C6784). Skips the rest of a cell whose expert icon is missing (parameter
 * name inferred). Matching workaround: each discarded fn_800B74B4() call plus lbl_804C4A18[index]
 * stands for a lookup through the object (fn_800B74B4()->record(index), inferred), the same form
 * as folderStoryRoute's. Revisit when UnkObject_800B74B4 is defined. */
void Phase::phaseImpl::fn_802C6FB0(bool panelOpen) {
    field_0x28 = 3;
    for (int column = 0; column < 6; column++) {
        for (int row = 0; row < 5; row++) {
            int icon = fn_802BF2EC(column, row, false);
            if (icon != -1) {
                char name[0x20];
                fn_800B74B4();
                sprintf(name, "%04d", lbl_804C4A18[icon].field_0x0);
                RCPtr<CNode> node =
                    m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4(name);
                if (node == lbl_805EE11C) {
                    continue;
                }
                if (fn_802BF2EC(column, row, true) == -1) {
                    node.Get()->SetHidden(1);
                } else {
                    node.Get()->SetHidden(0);
                }
            }

            int story = fn_802BF3C0(column, row, false);
            if (story != -1) {
                fn_800B74B4();
                const UnkRecord_80176C3C *stage = &lbl_804C4A18[story];
                if (stage != NULL) {
                    bool atCursor =
                        column == s_settings.cur.field_0x0 && row == s_settings.cur.field_0x4;
                    bool selected = atCursor;
                    if (s_settings.cur.field_0x8 || s_settings.cur.field_0x10) {
                        selected = false;
                    }
                    fn_802C54A0(story, stage->field_0x0, selected, panelOpen);
                }
            }

            int expert = fn_802BF2EC(column, row, true);
            if (expert != -1) {
                fn_800B74B4();
                const UnkRecord_80176C3C *stage = &lbl_804C4A18[expert];
                if (stage != NULL) {
                    bool atCursor =
                        column == s_settings.cur.field_0x0 && row == s_settings.cur.field_0x4;
                    bool selected = atCursor;
                    if (!s_settings.cur.field_0x8) {
                        selected = false;
                    }
                    fn_802C5F60(expert, stage->field_0x0, selected, panelOpen);
                }
            }
        }
    }
    for (int slot = 0; slot < 10; slot++) {
        int index = fn_802BF244(slot, false);
        if (index != -1) {
            fn_800B74B4();
            const UnkRecord_80176C3C *stage = &lbl_804C4A18[index];
            if (stage != NULL) {
                fn_802C6784(index, stage->field_0x0, slot,
                            s_settings.cur.field_0x10 && slot == s_settings.cur.field_0xC,
                            panelOpen);
            }
        }
    }
}

/* Updates the stage icon of picture ("star%04d" and "pic%04d" of the "Star" tour) for stage: shows
 * the picture when the story check's word for the stage has bit 0 set, and the star only while
 * save data is present and no part of the stage has a non-zero field_0x4; when selected, moves the
 * cursor onto the star and fills in the panel (picture, key count, ranks; when panelOpen is set,
 * the stage's panel being open, also the keys and panel mode 1), and makes the picture full size,
 * otherwise half size (parameter names inferred). Returns early when either node is missing. stage
 * must index the stage table and the save records (unchecked). Matching workaround: the discarded
 * fn_800B74B4() call plus &lbl_804C4A18[stage] stands for a lookup through the object
 * (fn_800B74B4()->record(stage), inferred), the same form as folderStoryRoute's. Revisit when
 * UnkObject_800B74B4 is defined. */
void Phase::phaseImpl::fn_802C54A0(int stage, int picture, bool selected, bool panelOpen) {
    char starName[0x20];
    char pictureName[0x20];
    sprintf(starName, "star%04d", picture);
    sprintf(pictureName, "pic%04d", picture);

    RCPtr<CNode> star =
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4(starName);
    if (star == lbl_805EE11C) {
        return;
    }
    RCPtr<CNode> pictureNode =
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4(pictureName);
    if (pictureNode == lbl_805EE11C) {
        return;
    }

    if (field_0x20->fn_801AC1A4(stage) & 1) {
        pictureNode.Get()->SetHidden(0);
    } else {
        pictureNode.Get()->SetHidden(1);
    }

    UnkObject_800BB74C *save = fn_800BB74C();
    fn_800B74B4();
    const UnkRecord_80176C3C *record = &lbl_804C4A18[stage];
    if (save != NULL &&
        (record->field_0x1C[0][1] == -1 ||
         save->field_0x0.field_0x30.field_0x78[stage].field_0x4[0].field_0x4 == 0) &&
        (record->field_0x1C[1][1] == -1 ||
         save->field_0x0.field_0x30.field_0x78[stage].field_0x4[1].field_0x4 == 0) &&
        (record->field_0x1C[2][1] == -1 ||
         save->field_0x0.field_0x30.field_0x78[stage].field_0x4[2].field_0x4 == 0)) {
        star.Get()->SetHidden(0);
    } else {
        star.Get()->SetHidden(1);
    }

    RCPtr<CNode> cursor =
        m_tours.fn_8003CEAC(s_tourNames[2])->fn_8003CBEC().Get()->fn_803666B4("cursor");
    if (selected) {
        RCPtr<CNode> mission = m_tours.fn_8003CEAC(s_tourNames[0])
                                   ->fn_8003CBEC()
                                   .Get()
                                   ->fn_803666B4("mission_picture");
        mission.Get()->SetPattern(s_stagePatterns[stage]);
        cursor.Get()->SetHidden(0);
        star.Get()->GetTranslation();
        Vector2 position = star.Get()->GetTranslation();
        cursor.Get()->SetTranslation(position);
        cursor.Get()->SetScaleX(1.0f);
        cursor.Get()->SetScaleY(1.0f);

        const UnkRecord_801E5684 &saved = fn_800BB74C()->field_0x0.field_0x30.field_0x78[stage];
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("key_no")
            .Get()
            ->SetPattern(saved.fn_801E5700());
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("key_no")
            .Get()
            ->SetHidden(0);
        RCPtr<CNode> text =
            m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003CBEC().Get()->fn_803666B4("text");
        text.Get()->SetPattern(0);
        for (int i = 0; i < 3; i++) {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_rankNodes[i])
                .Get()
                ->SetHidden(0);
            if (!saved.field_0x4[i].field_0x0) {
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[i])
                    .Get()
                    ->SetPattern(5);
                continue;
            }
            switch (saved.field_0x4[i].field_0x4) {
            case 0:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[i])
                    .Get()
                    ->SetPattern(0);
                break;
            case 1:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[i])
                    .Get()
                    ->SetPattern(1);
                break;
            case 2:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[i])
                    .Get()
                    ->SetPattern(2);
                break;
            case 3:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[i])
                    .Get()
                    ->SetPattern(3);
                break;
            case 4:
                m_tours.fn_8003CEAC(s_tourNames[0])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(s_rankNodes[i])
                    .Get()
                    ->SetPattern(4);
                break;
            }
        }
        if (panelOpen) {
            fn_802C5304(stage);
            field_0x28 = 1;
            field_0x2C = stage;
        }
        pictureNode.Get()->SetScaleX(1.0f);
        pictureNode.Get()->SetScaleY(1.0f);
    } else {
        pictureNode.Get()->SetScaleX(0.5f);
        pictureNode.Get()->SetScaleY(0.5f);
    }
}

/* The key icons of the information panel. */
static const char *s_keyNodes[5] = {"key1", "key2", "key3", "key4", "key5"};

/* Shows one key icon for each key word of the stage's save record that is set (the record's
 * fn_801E5700), for the first 0x1C stages; the icons of the other stages are all off. stage
 * must index the save data's 0x3B records (unchecked). */
void Phase::phaseImpl::fn_802C5304(int stage) {
    const UnkRecord_801E5684 &record = fn_800BB74C()->field_0x0.field_0x30.field_0x78[stage];
    if (stage < 0x1C) {
        for (int i = 0; i < 5; i++) {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_keyNodes[i])
                .Get()
                ->fn_8036AEE0(i < record.fn_801E5700());
        }
    } else {
        for (int i = 0; i < 5; i++) {
            m_tours.fn_8003CEAC(s_tourNames[0])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(s_keyNodes[i])
                .Get()
                ->fn_8036AEE0(0);
        }
    }
}

/* The tints of fn_802C4F28: the story stage icons, the expert stage icons and the route lines. */
static u32 s_storyIconTint = 0xFFFFFFFF;
static u32 s_expertIconTint = 0xFFFFFFFF;
static u32 s_lineTint = 0x007CB0FF;

/* Tints the stage icons of the "IconsBG" tour (named after the stage number for the story stages
 * of fn_802BF3C0's table, "1" to "10" for fn_802BF244's) white, or clears their tint when
 * clearIcons is set; then the same for the "Null_lines" node of the "SelectMode" tour with
 * clearLines (parameter names inferred).
 * Matching workaround: each discarded fn_800B74B4() call plus &lbl_804C4A18[index] stands for a
 * lookup through the object (fn_800B74B4()->record(index), inferred), the same form as
 * folderStoryRoute's. Revisit when UnkObject_800B74B4 is defined. */
void Phase::phaseImpl::fn_802C4F28(bool clearIcons, bool clearLines) {
    char name[0x20];
    int i;
    int j;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 5; j++) {
            int index = fn_802BF3C0(i, j, false);
            if (index == -1) {
                continue;
            }
            fn_800B74B4();
            const UnkRecord_80176C3C *stage = &lbl_804C4A18[index];
            if (stage == NULL) {
                continue;
            }
            sprintf(name, "%04d", stage->field_0x0);
            if (clearIcons) {
                m_tours.fn_8003CEAC(s_tourNames[1])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(name)
                    .Get()
                    ->ClearTint();
            } else {
                m_tours.fn_8003CEAC(s_tourNames[1])
                    ->fn_8003CBEC()
                    .Get()
                    ->fn_803666B4(name)
                    .Get()
                    ->SetTint(s_storyIconTint);
            }
        }
    }
    for (i = 0; i < 10; i++) {
        int index = fn_802BF244(i, false);
        if (index == -1) {
            continue;
        }
        fn_800B74B4();
        const UnkRecord_80176C3C *stage = &lbl_804C4A18[index];
        if (stage == NULL) {
            continue;
        }
        sprintf(name, "%d", i + 1);
        if (clearIcons) {
            m_tours.fn_8003CEAC(s_tourNames[1])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(name)
                .Get()
                ->ClearTint();
        } else {
            m_tours.fn_8003CEAC(s_tourNames[1])
                ->fn_8003CBEC()
                .Get()
                ->fn_803666B4(name)
                .Get()
                ->SetTint(s_expertIconTint);
        }
    }
    if (clearLines) {
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("Null_lines")
            .Get()
            ->ClearTint();
    } else {
        m_tours.fn_8003CEAC(s_tourNames[0])
            ->fn_8003CBEC()
            .Get()
            ->fn_803666B4("Null_lines")
            .Get()
            ->SetTint(s_lineTint);
    }
}

/* A text and its position in the information panel (names inferred). */
struct InfoItem {
    /* 0x0 */ int text;
    /* 0x4 */ float x;
    /* 0x8 */ float y;
};

/* The panel's 4 by 4 grid of texts; fn_802C485C fills in the positions (name inferred). */
struct InfoLayout {
    /* 0x00 */ InfoItem items[16];
};
CHECK_SIZEOF(InfoLayout, 0xC0);

static const InfoLayout s_infoLayout = {{
    {0x170C, 0.0f, 0.0f},
    {0x16A9, 0.0f, 0.0f},
    {0x16AA, 0.0f, 0.0f},
    {0x16A8, 0.0f, 0.0f},
    {0x16B4, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B1, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B2, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
    {0x16B0, 0.0f, 0.0f},
}};

/* Draws the information panel of the selected stage (field_0x2C) from the save data: in mode 1
 * (field_0x28) its three parts with rank, score and time, in mode 2 the second part only, in mode
 * 3 the count at 0x16CC of the save data out of 71. */
void Phase::phaseImpl::fn_802C485C() {
    static float s_textScale = 0.03f;
    static float s_digitScaleX = 0.45f;
    static float s_digitScaleY = 0.8f;
    static float s_digitOffsetY = 2.0f;
    static float s_left = 160.0f;
    static float s_top = 310.0f;
    static float s_columnWidth = 110.0f;
    static float s_rowHeight = 25.0f;
    static float s_countX = 440.0f;
    static float s_countY = 80.0f;

    /* The scale of the panel's text positions (always 1). */
    float scale = 1.0f;
    InfoLayout layout = s_infoLayout;
    layout.items[0].x = s_left - s_columnWidth;
    layout.items[0].y = s_top;
    layout.items[1].x = s_left + s_columnWidth;
    layout.items[1].y = s_top;
    layout.items[2].x = s_left + 2.0f * s_columnWidth;
    layout.items[2].y = s_top;
    layout.items[3].x = s_left + 3.0f * s_columnWidth;
    layout.items[3].y = s_top;
    layout.items[4].x = s_left;
    layout.items[4].y = s_top + s_rowHeight;
    layout.items[5].x = s_left + s_columnWidth;
    layout.items[5].y = s_top + s_rowHeight;
    layout.items[6].x = s_left + 2.0f * s_columnWidth;
    layout.items[6].y = s_top + s_rowHeight;
    layout.items[7].x = s_left + 3.0f * s_columnWidth;
    layout.items[7].y = s_top + s_rowHeight;
    layout.items[8].x = s_left;
    layout.items[8].y = s_top + 2.0f * s_rowHeight;
    layout.items[9].x = s_left + s_columnWidth;
    layout.items[9].y = s_top + 2.0f * s_rowHeight;
    layout.items[10].x = s_left + 2.0f * s_columnWidth;
    layout.items[10].y = s_top + 2.0f * s_rowHeight;
    layout.items[11].x = s_left + 3.0f * s_columnWidth;
    layout.items[11].y = s_top + 2.0f * s_rowHeight;
    layout.items[12].x = s_left;
    layout.items[12].y = s_top + 3.0f * s_rowHeight;
    layout.items[13].x = s_left + s_columnWidth;
    layout.items[13].y = s_top + 3.0f * s_rowHeight;
    layout.items[14].x = s_left + 2.0f * s_columnWidth;
    layout.items[14].y = s_top + 3.0f * s_rowHeight;
    layout.items[15].x = s_left + 3.0f * s_columnWidth;
    layout.items[15].y = s_top + 3.0f * s_rowHeight;

    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEC5C(1.0f,
                                                                                              0);
    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->field_0x8 =
        s_textScale;
    Singleton<UnkDigitFontLoader_80353AB0, CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
        ->m_font->SetScale(s_digitScaleX, s_digitScaleY);

    UnkObject_800BB74C *save = fn_800BB74C();
    const UnkRecord_801E5684 &record = save->field_0x0.field_0x30.field_0x78[field_0x2C];
    switch (field_0x28) {
    case 1:
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[0].text + field_0x2C, 1, layout.items[0].x, layout.items[0].y * scale,
            false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[4].text, 1, layout.items[4].x, layout.items[4].y * scale, false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[8].text, 1, layout.items[8].x, layout.items[8].y * scale, false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[12].text, 1, layout.items[12].x, layout.items[12].y * scale, false);
        const InfoItem *column;
        for (int i = 0; i < 3; i++) {
            column = &layout.items[1 + i];
            Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                ->fn_802BEEC8(column[0].text, 1, column[0].x, column[0].y * scale, false);
            if (record.field_0x4[i].field_0x0) {
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEEC8(0x16AB + record.field_0x4[i].field_0x4, 1, column[4].x,
                                  column[4].y * scale, false);
                char score[0x20];
                sprintf(score, "%8d", record.field_0x4[i].field_0x14);
                Singleton<UnkDigitFontLoader_80353AB0,
                          CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
                    ->m_font->fn_800BC7BC(score, 0, column[8].x,
                                          s_digitOffsetY + (column[8].y - 18.0f * s_digitScaleY));
                char time[0x20];
                if (record.field_0x4[i].field_0x8.m_minutes == 99 &&
                    record.field_0x4[i].field_0x8.m_seconds == 59 &&
                    record.field_0x4[i].field_0x8.m_centiseconds == 98) {
                    sprintf(time, "99:59:99");
                } else {
                    sprintf(time, "%02d:%02d:%02d", record.field_0x4[i].field_0x8.m_minutes,
                            record.field_0x4[i].field_0x8.m_seconds,
                            record.field_0x4[i].field_0x8.m_centiseconds);
                }
                Singleton<UnkDigitFontLoader_80353AB0,
                          CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
                    ->m_font->fn_800BC7BC(time, 0, column[12].x,
                                          s_digitOffsetY + (column[12].y - 18.0f * s_digitScaleY));
            } else {
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEEC8(0x16B0, 1, column[4].x, column[4].y * scale, false);
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEEC8(0x16B0, 1, column[8].x, column[8].y * scale, false);
                Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                    ->fn_802BEEC8(0x16B0, 1, column[12].x, column[12].y * scale, false);
            }
        }
        break;
    case 2: {
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[0].text + field_0x2C, 1, layout.items[0].x, layout.items[0].y * scale,
            false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[4].text, 1, layout.items[4].x, layout.items[4].y * scale, false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[8].text, 1, layout.items[8].x, layout.items[8].y * scale, false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            layout.items[12].text, 1, layout.items[12].x, layout.items[12].y * scale, false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            0x16AB + record.field_0x4[1].field_0x4, 1, layout.items[5].x, layout.items[5].y * scale,
            false);
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()->fn_802BEEC8(
            0x16B0, 1, layout.items[9].x, layout.items[9].y * scale, false);
        char time[0x20];
        if (record.field_0x4[1].field_0x8.m_minutes == 99 &&
            record.field_0x4[1].field_0x8.m_seconds == 59 &&
            record.field_0x4[1].field_0x8.m_centiseconds == 98) {
            sprintf(time, "99:59:99");
        } else {
            sprintf(time, "%02d:%02d:%02d", record.field_0x4[1].field_0x8.m_minutes,
                    record.field_0x4[1].field_0x8.m_seconds,
                    record.field_0x4[1].field_0x8.m_centiseconds);
        }
        Singleton<UnkDigitFontLoader_80353AB0,
                  CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
            ->m_font->fn_800BC7BC(time, 0, layout.items[13].x,
                                  s_digitOffsetY + (layout.items[13].y - 18.0f * s_digitScaleY));
        break;
    }
    case 3: {
        char count[0x20];
        sprintf(count, "%02d/71", save->field_0x0.field_0x30.field_0x169C);
        Singleton<UnkDigitFontLoader_80353AB0,
                  CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
            ->m_font->SetScale(1.0f, 1.0f);
        Singleton<UnkDigitFontLoader_80353AB0,
                  CreateStatic<UnkDigitFontLoader_80353AB0> >::Instance()
            ->m_font->fn_800BC7BC(count, 0, s_countX, s_countY);
        break;
    }
    }
    /* Matching workaround: the text object is taken into a local before the store, which keeps
     * the 0.04 load after the call as in the original. Revisit if the store turns out to be an
     * inline setter. */
    UnkObject_802BF214 *text =
        Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance();
    text->field_0x8 = 0.04f;
}

/* Draws the scene tours once the textures are loaded; false while they are not. field_0x30 counts
 * frames while no tour runs, and after more than 10 of them fn_802C485C runs. */
bool Phase::phaseImpl::UnkSlot2() {
    if (!Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5434(
            m_project)) {
        return false;
    }
    if (m_project->GetTexList() == lbl_805EE110) {
        return false;
    }
    m_tours.fn_8003C92C(m_project->GetTexList());
    if (m_busy) {
        field_0x30 = 0;
    }
    if (field_0x30 > 10) {
        fn_802C485C();
    } else {
        field_0x30++;
    }
    return true;
}

/* Loads the project and creates the scene tours; false when the project is not loaded. */
bool Phase::phaseImpl::fn_802C4628() {
    Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B57FC();
    m_project =
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5504(
            s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->fn_8036D598(0);
        m_tours.fn_8003CEF8(scenes, s_tourNames, 3);
        return true;
    }
    return false;
}

/* Resets the tours and selections, hides the star cursor and, with fn_802B7CC0, sets pattern 3 on
 * the select and exit buttons. */
void Phase::phaseImpl::fn_802C4448() {
    m_tours.fn_8003CE5C();
    fn_802C7E9C();
    m_tours.fn_8003CEAC(s_tourNames[2])
        ->fn_8003CBEC()
        .Get()
        ->fn_803666B4("cursor")
        .Get()
        ->SetHidden(1);
    field_0x28 = 0;
    field_0x30 = 0;
    if (fn_802B7CC0()) {
        RCPtr<CNode> node;
        node =
            m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003CBEC().Get()->fn_803666B4("select_button");
        node.Get()->SetPattern(3);
        node = m_tours.fn_8003CEAC(s_tourNames[0])->fn_8003CBEC().Get()->fn_803666B4("exit_button");
        node.Get()->SetPattern(3);
    }
}

/* Starts the selected stage: field_0x8 picks fn_802BF2EC's table, field_0x10 fn_802BF244's,
 * otherwise fn_802BF3C0's. Unchecked contract: the lookup returns a valid stage index (it returns
 * -1 only for selections out of range, which the menu does not produce).
 * Matching workaround: each discarded fn_800B74B4() call plus &lbl_804C4A18[index] stands for a
 * lookup through the object (fn_800B74B4()->record(index), inferred), the same form as
 * folderStoryRoute's. Revisit when UnkObject_800B74B4 is defined. */
void Phase::phaseImpl::fn_802C4334() {
    UnkStateFields_802C7FC0 &settings = s_settings.cur;
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(0);
    const UnkRecord_80176C3C *stage;
    if (s_settings.cur.field_0x8) {
        int index = fn_802BF2EC(settings.field_0x0, settings.field_0x4, false);
        fn_800B74B4();
        stage = &lbl_804C4A18[index];
    } else if (s_settings.cur.field_0x10) {
        int index = fn_802BF244(s_settings.cur.field_0xC, false);
        fn_800B74B4();
        stage = &lbl_804C4A18[index];
    } else {
        int index = fn_802BF3C0(settings.field_0x0, settings.field_0x4, false);
        fn_800B74B4();
        stage = &lbl_804C4A18[index];
    }
    lbl_80584720.field_0x00 = stage->field_0x0;
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace SelectMode
} // namespace AdvReal
