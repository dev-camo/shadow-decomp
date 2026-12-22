/* TGiScoreDisplay (class name from RTTI): the task that shows the stage time of the in-game
 * display, with its implementation class TGiScoreDisplayImpl (name from the RTTI name of its draw
 * callback's binder). File name inferred from the class. Method and member names are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/TGiScoreDisplay.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TGameInfomation.h"
#include "Game/TGiNumberDisplay.h"
#include "Game/UnkGameTime_801E45A4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80079808.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkSoundManager_80053164.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The time display, drawn through a draw layer in its draw callback. The callback returns at once
 * while lbl_8057D6A0.field_0x148.field_0x0[0] is clear, and in one-player play also when entry 0 of
 * UnkManager_80079808 is null. Otherwise:
 * - while lbl_8057D6A0.field_0x88.field_0x14 is positive, it processes the time in
 *   field_0x88.field_0x18: fn_8020114C colours m_numbers[4], updates the step state and pulse, and
 *   at a step asks for sound 0xE016 when field_0x14A is set. The time itself is drawn only while
 *   field_0x14A is set too;
 * - it draws the stage time (field_0x88.field_0xC) with m_numbers[0], except in two-player play
 *   (lbl_8057D6A0.field_0xA8.field_0xA set) when the time in field_0x88.field_0x18 was just
 *   drawn: that time then takes its place at (320, 41). In one-player play both are drawn, the time
 *   in field_0x88.field_0x18 below the stage time;
 * - in one-player play, the three counters of player 0's entry (field_0x2C.field_0x0[0..2]);
 * - in two-player play, the CSD project 2P_Star, whose star nodes star1P_1 and star1P_2 are shown
 *   while field_0xCC.field_0x68 is above 0 and 1, and star2P_1 and star2P_2 while
 *   field_0xCC.field_0x6C is (inferred: the rounds each player has won).
 *
 *   How it must be used (from what the functions check and what they do not):
 * - TGiScoreDisplay's constructor assumes that allocating this object succeeds: this object's
 *   constructor sets up the draw callback, so the display exists only through it.
 * - The constructor requires live UnkLayerManager_80046178::Instance() and, in two-player play,
 *   TCsdSystem::Instance() objects and a non-null draw layer from fn_8004E24C. It uses the new
 *   project and number displays without a null check (operator new is assumed to succeed) and
 *   checks the scene and node lookups.
 * - The draw callback holds the raw `this`: the layer must not draw after the object is
 *   destroyed, so nothing else may keep the layer drawing once m_layer is released.
 * - The draw callback reads lbl_8057D6A0.field_0xA8.field_0xA again on every call: the project
 *   exists only if the flag was set when the object was constructed, and the two-player branch uses
 *   it without a null check. In one-player play it requires a live UnkManager_80079808::Instance()
 *   manager and checks entry 0.
 * - The draw callback returns at once while lbl_8057D6A0.field_0x148.field_0x0[0] is clear, so a
 *   step is measured against the time of the last call that reached fn_8020114C, starting from the
 *   zero time that the constructor leaves in m_lastTime.
 * - TGiScoreDisplay's Update uses m_impl without a null check (the constructor always sets it).
 * - The sound request uses UnkSoundManagerSingleton_80053164::Instance(), which constructs its
 *   manager on first use, and ignores
 *   the result of fn_801D560C, which can return false without playing anything.
 * - The times are split by UnkGameTime_801E45A4, which requires finite values whose truncated
 *   seconds fit in s32. A time of 100 minutes or more is shown as 99:59:99. The text buffer
 *   assumes times that are not negative; see its comment. */
class TGiScoreDisplayImpl {
  public:
    TGiScoreDisplayImpl();
    ~TGiScoreDisplayImpl();

    void OnDraw(RednerDrawArgs &args);
    /* Colours the digits for time and makes them pulse when it crosses a step (behaviour from
     * the body). */
    void fn_8020114C(boost::shared_ptr<TGiNumberDisplay> numbers, UnkGameTime_801E45A4 time);

    /* Shrinks the pulse by dt, down to 1 (name inferred).
     * Matching workaround: an inline member, because TGiScoreDisplay::Update calls the scoped
     * pointer's operator-> out of line (USA (GUPE8P) 0x80201008, 0x58 bytes for Update), as
     * happens under -inline noauto,level=1,deferred where the member called through it is inline
     * (as for SetScale, whose second caller is in the next file). Measured direct forms in Update
     * (the arithmetic through m_impl->, through a pointer from m_impl.operator->() or
     * m_impl.get(), through a reference to *m_impl or to the member) all expand the operator in
     * place, giving a 0x28-byte Update without the out-of-line accessor. No other code supports
     * this member's boundary or name; revisit if another build or caller shows it. */
    void UpdatePulse(float dt) {
        m_pulse -= dt;
        if (m_pulse < 1.0f) {
            m_pulse = 1.0f;
        }
    }

  private:
    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* Created only in two-player play; null otherwise. */
    /* 0x08 */ CProject *m_project;
    /* The stage time, the three counters of player 0's entry (one-player play) and the time in
     * lbl_8057D6A0.field_0x88.field_0x18. */
    /* 0x0C */ boost::shared_ptr<TGiNumberDisplay> m_numbers[5];
    /* The time that fn_8020114C was last given. */
    /* 0x34 */ UnkGameTime_801E45A4 m_lastTime;
    /* The scale of the digits that fn_8020114C colours: 1.5 after a step, shrinking to 1. */
    /* 0x40 */ float m_pulse;
};
CHECK_SIZEOF(TGiScoreDisplayImpl, 0x44);

/* Writes time as minutes, seconds and centiseconds, or 99:59:99 from 100 minutes on. A file-local
 * helper for the four sites that format a time (not known from the original; with the four sites
 * written out the object is the same). The bytes pass the three values to the constant format
 * too. */
static inline void FormatTime(char *text, const UnkGameTime_801E45A4 &time) {
    if (time.m_minutes >= 100) {
        sprintf(text, "99:59:99", time.m_minutes, time.m_seconds, time.m_centiseconds);
    } else {
        sprintf(text, "%02d:%02d:%02d", time.m_minutes, time.m_seconds, time.m_centiseconds);
    }
}

TGiScoreDisplayImpl::TGiScoreDisplayImpl() {
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(21));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiScoreDisplayImpl::OnDraw, this, _1));

    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        m_project = new CProject;
        m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/2P_Star", 0));
        m_project->fn_8036D598(0);

        RCPtr<CScene> scene;
        scene = m_project->GetScene("Star");
        if (scene.Get() != 0) {
            RCPtr<CNode> node;
            if ((node = scene.Get()->fn_803666B4("star1P_1")).Get() != 0) {
                node.Get()->SetHidden(1);
            }
            if ((node = scene.Get()->fn_803666B4("star1P_2")).Get() != 0) {
                node.Get()->SetHidden(1);
            }
            if ((node = scene.Get()->fn_803666B4("star2P_1")).Get() != 0) {
                node.Get()->SetHidden(1);
            }
            if ((node = scene.Get()->fn_803666B4("star2P_2")).Get() != 0) {
                node.Get()->SetHidden(1);
            }
        }
    } else {
        m_project = 0;
    }

    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 5; i++) {
        m_numbers[i] = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
        m_numbers[i]->fn_800BCEA8(lbl_805EE68C, "ad_hpasc1");
        m_numbers[i]->fn_800BCC54(64, 64, 16, 18, 4);
        m_numbers[i]->fn_800BCB7C(colors);
        m_numbers[i]->fn_800BCB2C(-2.7f);
    }
    m_pulse = 1.0f;
}

/* Matching workaround: auto_inline around this destructor, as for TGiRingChallengeImpl. The
 * original keeps checked_delete<T> out of line and emits this destructor at its definition; with
 * the stock GC/2.7 compiler and -inline noauto that needs auto_inline here. A tooling constraint,
 * not a claim about the original source; revisit if a destructor called from checked_delete turns
 * out to be inlined in the original. */
#pragma auto_inline on
TGiScoreDisplayImpl::~TGiScoreDisplayImpl() {
    if (m_project != 0) {
        delete m_project;
    }
}
#pragma auto_inline reset

void TGiScoreDisplayImpl::OnDraw(RednerDrawArgs &args) {
    if (!lbl_8057D6A0.field_0x148.field_0x0[0]) {
        return;
    }

    /* Its size is inferred: every size from 9 to 24 bytes gives the same frame. 16 holds any s32
     * counter in "%08d" or "%07d" (at most 11 characters). A time needs 9 bytes when it is not
     * negative (minutes below 100, seconds below 60, centiseconds below 100); a negative time
     * could need up to 22, so the callers' times are assumed not to be negative. Nothing here
     * bounds the counters. */
    char text[16];
    UnkGameTime_801E45A4 time;

    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        bool drawn = false;
        if (lbl_8057D6A0.field_0x88.field_0x14 > 0.0f) {
            time = UnkGameTime_801E45A4(lbl_8057D6A0.field_0x88.field_0x18);
            fn_8020114C(m_numbers[4], time);
            if (lbl_8057D6A0.field_0x148.field_0x0[2]) {
                drawn = true;
                FormatTime(text, time);
                m_numbers[4]->fn_800BC7BC(text, 1, 320.0f, 41.0f);
            }
        }
        if (!drawn) {
            time = UnkGameTime_801E45A4(lbl_8057D6A0.field_0x88.field_0xC);
            FormatTime(text, time);
            m_numbers[0]->fn_800BC7BC(text, 1, 320.0f, 41.0f);
        }

        /* Each player's two stars show the rounds that player has won. */
        RCPtr<CScene> scene = m_project->GetScene("Star");
        if (scene.Get() != 0) {
            RCPtr<CNode> node;
            if ((node = scene.Get()->fn_803666B4("star1P_1")).Get() != 0) {
                if (lbl_8057D6A0.field_0xCC.field_0x68 > 0) {
                    node.Get()->SetHidden(0);
                } else {
                    node.Get()->SetHidden(1);
                }
            }
            if ((node = scene.Get()->fn_803666B4("star1P_2")).Get() != 0) {
                if (lbl_8057D6A0.field_0xCC.field_0x68 > 1) {
                    node.Get()->SetHidden(0);
                } else {
                    node.Get()->SetHidden(1);
                }
            }
            if ((node = scene.Get()->fn_803666B4("star2P_1")).Get() != 0) {
                if (lbl_8057D6A0.field_0xCC.field_0x6C > 0) {
                    node.Get()->SetHidden(0);
                } else {
                    node.Get()->SetHidden(1);
                }
            }
            if ((node = scene.Get()->fn_803666B4("star2P_2")).Get() != 0) {
                if (lbl_8057D6A0.field_0xCC.field_0x6C > 1) {
                    node.Get()->SetHidden(0);
                } else {
                    node.Get()->SetHidden(1);
                }
            }
        }
        m_project->fn_8036DAD4();
        m_project->Draw();
    } else {
        UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), 0);
        if (entry == 0) {
            return;
        }

        time = UnkGameTime_801E45A4(lbl_8057D6A0.field_0x88.field_0xC);
        FormatTime(text, time);
        m_numbers[0]->fn_800BC7BC(text, 1, 320.0f, 41.0f);

        sprintf(text, "%08d", entry->field_0x2C.field_0x0[0]);
        m_numbers[1]->fn_800BC7BC(text, 1, 320.0f, 61.0f);
        sprintf(text, "%07d", entry->field_0x2C.field_0x0[1]);
        m_numbers[2]->fn_800BC7BC(text, 0, 477.0f, 61.0f);
        sprintf(text, "%07d", entry->field_0x2C.field_0x0[2]);
        m_numbers[3]->fn_800BC7BC(text, 0, 54.0f, 61.0f);

        if (lbl_8057D6A0.field_0x88.field_0x14 > 0.0f) {
            time = UnkGameTime_801E45A4(lbl_8057D6A0.field_0x88.field_0x18);
            fn_8020114C(m_numbers[4], time);
            if (lbl_8057D6A0.field_0x148.field_0x0[2]) {
                FormatTime(text, time);
                m_numbers[4]->fn_800BC7BC(text, 1, 320.0f, 100.0f);
            }
        }
    }
}

void TGiScoreDisplayImpl::fn_8020114C(boost::shared_ptr<TGiNumberDisplay> numbers,
                                      UnkGameTime_801E45A4 time) {
    /* Yellow, green from one minute up, red below 30 seconds. */
    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 0, 255}, {128, 128, 0, 255}, {64, 64, 0, 255}, {255, 255, 0, 255}};
    if (time.m_minutes >= 1) {
        colors[0].red = colors[1].red = colors[2].red = colors[3].red = 0;
    } else if (time.m_seconds < 30) {
        colors[0].green = colors[1].green = colors[2].green = colors[3].green = 0;
    }
    numbers->fn_800BCB7C(colors);

    /* A step is each new minute, then every 10 seconds of the last minute, every 5 seconds below
     * 30 and every second below 10. */
    bool step = false;
    if (time.m_minutes < m_lastTime.m_minutes) {
        step = true;
    }
    if (time.m_minutes == 0) {
        if (time.m_seconds >= 30) {
            if (time.m_seconds / 10 < m_lastTime.m_seconds / 10) {
                step = true;
            }
        } else if (time.m_seconds >= 10) {
            if (time.m_seconds / 5 < m_lastTime.m_seconds / 5) {
                step = true;
            }
        } else if (time.m_seconds < m_lastTime.m_seconds) {
            step = true;
        }
    }
    if (step) {
        m_pulse = 1.5f;
        if (lbl_8057D6A0.field_0x148.field_0x0[2]) {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE016, 0, 0);
        }
    }
    m_lastTime = time;
    numbers->SetScale(m_pulse, m_pulse);
}

TGiScoreDisplay::TGiScoreDisplay(Task *parent) : Task(parent), m_impl(new TGiScoreDisplayImpl) {
    m_name = "TGiScoreDisplay";
}

TGiScoreDisplay::~TGiScoreDisplay() {}

void TGiScoreDisplay::Update(float dt) {
    m_impl->UpdatePulse(dt);
}
