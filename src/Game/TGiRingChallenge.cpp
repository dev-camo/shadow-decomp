/* TGiRingChallenge (class name from RTTI): the task that shows the ring count of the in-game
 * display, with its implementation class TGiRingChallengeImpl (name from the RTTI name of its
 * draw callback's binder). File name inferred from the class. Method and member names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/TGiRingChallenge.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GiCsdHelpers.h"
#include "Game/TGameInfomation.h"
#include "Game/TGiNumberDisplay.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80079808.h"
#include "Game/TCsdSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The ring display: in two-player play (lbl_8057D6A0.field_0xA8.field_0xA set) the CSD project
 * 2P_Ring with a ring count for each player, otherwise the project InfoWindow with player 0's
 * ring count and, in its "Zanki" scene, the lives and key counts. It draws through a draw layer
 * and updates the project in its draw callback. The lives count is the count in the entry's
 * field_0x20, which fn_8016EF8C keeps between 0 and 99 (inferred from that clamp, the scene name
 * "Zanki" and the continue action's test of the count for 0).
 *
 * How it must be used (from what the functions check and what they do not):
 * - TGiRingChallenge's constructor assumes that allocating this object succeeds: this object's
 *   constructor sets up the draw callback, so the display exists only through it.
 * - The constructor requires live UnkLayerManager_80046178::Instance() and TCsdSystem::Instance()
 *   objects and a non-null draw layer from fn_8004E24C, and uses the new project and number
 *   displays without a null check (operator new is assumed to succeed). It checks each scene
 *   lookup.
 * - The draw callback holds the raw `this`: the layer must not draw after the object is
 *   destroyed, so nothing else may keep the layer drawing once m_layer is released.
 * - The draw callback requires a live UnkManager_80079808::Instance() manager. In two-player play
 *   it checks the project and both entries; otherwise it checks entry 0 and uses the project
 *   without a check.
 * - In one-player play, once the Zanki scene has stopped, the lives and key counts are drawn
 *   only while its speed is positive, before any change of direction. Each frame stamp
 *   (field_0x4 of the entry's count and the manager's field_0x724) gives its own unsigned test
 *   frame - stamp < 180 against the frame count at lbl_8057D6A0.field_0x88.field_0x8, so the
 *   test holds across a wrap of the count, and a stamp later than the count fails that test only;
 *   the flag at 0x84 or the other stamp can still ask the scene to open. The stored words are
 *   tested as they are, so a stamp that holds zero before any adjustment passes while the frame
 *   count is below 180. */
class TGiRingChallengeImpl {
  public:
    TGiRingChallengeImpl();
    ~TGiRingChallengeImpl();

    void OnDraw(RednerDrawArgs &args);

  private:
    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_project;
    /* The ring counts of players 0 and 1 (in one-player play: the ring count and the lives
     * count), then the key count. */
    /* 0x0C */ boost::shared_ptr<TGiNumberDisplay> m_numbers[3];
};
CHECK_SIZEOF(TGiRingChallengeImpl, 0x24);

TGiRingChallengeImpl::TGiRingChallengeImpl() {
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(14));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiRingChallengeImpl::OnDraw, this, _1));

    RCPtr<CScene> scene;
    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        m_project = new CProject;
        m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/2P_Ring", 0));
        m_project->fn_8036D598(0);

        scene = m_project->GetScene("Ring1P");
        if (scene.Get() != 0) {
            scene.Get()->SetFrame(scene.Get()->GetMotionEnd("OpenRing"));
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        scene = m_project->GetScene("Ring2P");
        if (scene.Get() != 0) {
            scene.Get()->SetFrame(scene.Get()->GetMotionEnd("OpenRing"));
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
    } else {
        m_project = new CProject;
        m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/InfoWindow", 0));
        m_project->fn_8036D598(0);

        scene = m_project->GetScene("Ring");
        if (scene.Get() != 0) {
            scene.Get()->SetMotion("Open");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("Open"));
            scene.Get()->SetSpeed(1.0f);
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene.Get()->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        scene = m_project->GetScene("Zanki");
        if (scene.Get() != 0) {
            scene.Get()->SetMotion("Open");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("Open"));
            scene.Get()->SetSpeed(1.0f);
            scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene.Get()->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
    }

    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 3; i++) {
        m_numbers[i] = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
        m_numbers[i]->fn_800BCEA8(lbl_805EE68C, "ad_hpasc1");
        m_numbers[i]->fn_800BCC54(64, 64, 16, 18, 4);
        m_numbers[i]->fn_800BCB7C(colors);
        m_numbers[i]->fn_800BCB2C(-2.7f);
    }
}

/* Matching workaround: auto_inline around this destructor, as for TGiCommandWindowImpl. The
 * original keeps checked_delete<T> out of line and emits this destructor at its definition; with
 * the stock GC/2.7 compiler and -inline noauto that needs auto_inline here. A tooling constraint,
 * not a claim about the original source; revisit if a destructor called from checked_delete turns
 * out to be inlined in the original. */
#pragma auto_inline on
TGiRingChallengeImpl::~TGiRingChallengeImpl() {
    if (m_project != 0) {
        delete m_project;
    }
}
#pragma auto_inline reset

void TGiRingChallengeImpl::OnDraw(RednerDrawArgs &args) {
    if (!lbl_8057D6A0.field_0x148.field_0x0[0]) {
        return;
    }

    RCPtr<CScene> scene;
    RCPtr<CNode> node;
    UnkEntry_80178B5C *entry;
    /* Its size is inferred: the frame fits 5 to 20 bytes, and TGiCommandWindow's draw callback,
     * whose bytes do fix it, uses 8 for the same "%03d". The values fit 8 bytes: fn_8016F288
     * keeps the ring count between 0 and 999, fn_8016EF8C the lives count between 0 and 99, and
     * fn_8011BE9C counts at most five keys. */
    char text[8];

    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        if (m_project == 0) {
            return;
        }
        m_project->fn_8036DAD4();
        m_project->Draw();

        scene = m_project->GetScene("Ring1P");
        if (scene.Get() != 0 && (entry = fn_80178B5C(UnkManager_80079808::Instance(), 0)) != 0 &&
            IsScenePaused(scene.operator->())) {
            sprintf(text, "%03d", fn_8016F280(&entry->field_0x28));
            m_numbers[0]->fn_800BC7BC(text, 1, 84.0f, 68.0f);
        }
        scene = m_project->GetScene("Ring2P");
        if (scene.Get() != 0 && (entry = fn_80178B5C(UnkManager_80079808::Instance(), 1)) != 0 &&
            IsScenePaused(scene.operator->())) {
            sprintf(text, "%03d", fn_8016F280(&entry->field_0x28));
            m_numbers[1]->fn_800BC7BC(text, 1, 560.0f, 68.0f);
        }
    } else {
        entry = fn_80178B5C(UnkManager_80079808::Instance(), 0);
        if (entry == 0) {
            return;
        }
        m_project->fn_8036DAD4();
        m_project->Draw();

        scene = m_project->GetScene("Ring");
        if (scene.Get() != 0 && IsScenePaused(scene.operator->()) &&
            scene.Get()->GetSpeed() > 0.0f) {
            sprintf(text, "%03d", fn_8016F280(&entry->field_0x28));
            m_numbers[0]->fn_800BC7BC(text, 1, 78.0f, 395.0f);
        }

        scene = m_project->GetScene("Zanki");
        if (scene.Get() != 0 && IsScenePaused(scene.operator->())) {
            if (scene.Get()->GetSpeed() > 0.0f) {
                sprintf(text, "%d", fn_8016EF84(&entry->field_0x20));
                m_numbers[1]->fn_800BC7BC(text, 1, 78.0f, 332.0f);
                sprintf(text, "%d", fn_803357B8(&UnkManager_80079808::Instance()->field_0x724));
                m_numbers[2]->fn_800BC7BC(text, 1, 78.0f, 266.0f);
            }

            /* Once the Zanki scene has stopped, the numbers above are drawn first (while it stands
             * open), then its motion is changed. It is asked to open when any of three tests
             * holds: the flag at 0x84 is set, a key was added less than 180 counts ago, or the
             * lives count was adjusted less than 180 counts ago. An expired stamp only fails its
             * own test. When none holds, it is asked to close. Each request plays the scene in its
             * direction and is made only while the scene points the other way. */
            bool show = false;
            if (lbl_8057D6A0.field_0x84 ||
                lbl_8057D6A0.field_0x88.field_0x8 -
                        fn_803357B0(&UnkManager_80079808::Instance()->field_0x724) <
                    180 ||
                lbl_8057D6A0.field_0x88.field_0x8 - fn_8016EF7C(&entry->field_0x20) < 180) {
                show = true;
            }

            if (show && !(scene.Get()->GetSpeed() > 0.0f)) {
                scene.Get()->SetSpeed(1.0f);
                scene.Get()->Resume();
            } else if (!show && scene.Get()->GetSpeed() > 0.0f) {
                scene.Get()->SetSpeed(-1.0f);
                scene.Get()->Resume();
            }
        }
    }
}

TGiRingChallenge::TGiRingChallenge(Task *parent) : Task(parent), m_impl(new TGiRingChallengeImpl) {
    m_name = "TGiRingChallenge";
}

TGiRingChallenge::~TGiRingChallenge() {}

void TGiRingChallenge::Update(float dt) {}
