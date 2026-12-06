/* TGameInfomation (class name from RTTI, with Task as its only base). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/TGameInfomation.h"

#include "Game/GiHPGaugeEnemy.h"
#include "Game/Mission.h"
#include "Game/TGiHPGaugeBoss.h"
#include "Game/TGiHdGage.h"
#include "Game/TGiHissatu.h"
#include "Game/TGiPause.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_80014534.h"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

struct RwTexDictionary;

/* Child HUD tasks created by TGameInfomation (class names from RTTI; each allocates 0x30 bytes). */
class TGiCommandWindow : public Task {
  public:
    explicit TGiCommandWindow(Task *parent);

    /* 0x28 */ u8 field_0x28[0x30 - 0x28];
};
CHECK_SIZEOF(TGiCommandWindow, 0x30);

class TGiScoreDisplay : public Task {
  public:
    explicit TGiScoreDisplay(Task *parent);

    /* 0x28 */ u8 field_0x28[0x30 - 0x28];
};
CHECK_SIZEOF(TGiScoreDisplay, 0x30);

class TGiRingChallenge : public Task {
  public:
    explicit TGiRingChallenge(Task *parent);

    /* 0x28 */ u8 field_0x28[0x30 - 0x28];
};
CHECK_SIZEOF(TGiRingChallenge, 0x30);

extern "C" {
RwTexDictionary *fn_80039650(UnkObject_80014534 *manager, const char *name);
void fn_8009B6A0(void);
void fn_802B4124(void);
void fn_802B4194(int missionId);
void fn_802E0600(RwTexDictionary *txd);
void fn_80344F70(void);

/* Singleton TGameInfomation task pointer (name inferred; USA 0x805EE688). */
TGameInfomation *g_gameInfomation;
/* Shared "number.txd" texture dictionary loaded by TGameInfomation (USA 0x805EE68C). */
RwTexDictionary *lbl_805EE68C;
/* Read at 0x80202BDC (purpose unknown; placeholder name; USA 0x805EE690). */
u32 g_gameInfomationUnk_805EE690;
/* Active TGiPause child task pointer (name inferred; USA 0x805EE694). */
TGiPause *g_giPause;
}

static char lbl_8057A810[0x40];

TGameInfomation::TGameInfomation(Task *parent) : Task(parent) {
    m_name = "TGameInfomation";
    m_flags |= 0x100;
    g_giPause = 0;

    if (lbl_8057D6A0.field_0xA8.field_0xB[1] == 0) {
        if (lbl_805EE68C == 0) {
            lbl_805EE68C = fn_80039650(fn_80014534(), "number.txd");
        }

        if (lbl_8057D6A0.field_0xA8.field_0xA == 0) {
            new TGiHdGage(this);
            new TGiHissatu(this);
            if (lbl_8057D6A0.field_0xA8.field_0x9 != 0) {
                new TGiHPGaugeBoss(this);
            }

            UnkManager_8006D6A8 *manager = fn_8006D6A8();
            boost::weak_ptr<Mission::Mission> mission2 = fn_800740E4(manager, 2);
            boost::weak_ptr<Mission::Mission> mission0 = fn_800740E4(manager, 0);
            if (!mission2.expired()) {
                fn_802B4194(2);
            }
            if (!mission0.expired()) {
                fn_802B4194(0);
            }
        }

        new TGiCommandWindow(this);
        new TGiScoreDisplay(this);
        fn_800BECF8();
        fn_8009B6A0();
        fn_80344F70();
        g_giPause = new TGiPause(this);
        new TGiRingChallenge(this);
    }
}

TGameInfomation::~TGameInfomation() {
    fn_802B4124();
    fn_800BECB0();
    if (lbl_805EE68C != 0) {
        fn_802E0600(lbl_805EE68C);
        lbl_805EE68C = 0;
    }
}

extern "C" void fn_800C03AC(void) {
    if (g_gameInfomation == 0) {
        g_gameInfomation = new TGameInfomation(fn_801EB304(fn_8001C4F8(), 3));
    }
}

extern "C" void fn_800C0388(void) {
    if (g_gameInfomation != 0) {
        g_gameInfomation->m_flags |= 1;
        g_gameInfomation = 0;
    }
}

extern "C" bool fn_800C0358(void) {
    if (g_giPause != 0) {
        g_giPause->m_flags |= 1;
        g_giPause = 0;
        return true;
    }
    return false;
}

extern "C" const char *fn_800C02CC(const char *name) {
    std::sprintf(lbl_8057A810, "%s%s.txd", name, lbl_8051D528[lbl_8057D6A0.field_0x58.field_0x0]);
    char *copy = fn_80051810(lbl_8057A810);
    std::strcpy(lbl_8057A810, copy);
    fn_80051830(copy);
    return lbl_8057A810;
}
