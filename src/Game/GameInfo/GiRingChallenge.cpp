/* TGiRingChallenge (class name from RTTI): the task that shows the ring count of the in-game
 * display, with its implementation class TGiRingChallengeImpl (name from the RTTI name of its draw
 * callback's binder). File name inferred from the class, without its T (see VehicleCar.cpp). Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/GameInfo/GiRingChallenge.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GameInfo/GameInfomation.h"
#include "Game/GameInfo/GiNumberDisplay.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/CsdSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The ring display: in two-player play (g_gameState.currentStage.isTwoPlayer set) the CSD project
 * 2P_Ring with a ring count for each player, otherwise the project InfoWindow with player 0's ring
 * count and, in its "Zanki" scene, the lives and key counts. It draws through a draw layer and
 * updates the project in its draw callback.
 *
 * How it must be used (from what the functions check and what they do not):
 * - TGiRingChallenge's constructor assumes that allocating this object succeeds: this object's
 *   constructor sets up the draw callback, so the display exists only through it.
 * - The constructor requires live RenderLevelManager::Instance() and TCsdSystem::Instance() objects
 *   and a non-null draw layer from CreateRender, and uses the new project and number displays
 *   without a null check (operator new is assumed to succeed). It checks each scene lookup.
 * - The draw callback holds the raw `this`: the layer must not draw after the object is destroyed,
 *   so nothing else may keep the layer drawing once m_layer is released.
 * - The draw callback requires a live StageStatus::Instance(). In two-player play it checks the
 *   project; otherwise it uses the project without a check.
 * - In one-player play, once the Zanki scene has stopped, the lives and key counts are drawn only
 *   while its speed is positive, before any change of direction. Each frame stamp (LifeCount's and
 *   KeyCount's GetChangeFrame) gives its own unsigned test frame - stamp < 180 against
 *   g_gameState.clock.stageFrameCount, so the test holds across a wrap of the count, and a stamp
 *   later than the count fails that test only; the pause or the other stamp can still ask the scene
 *   to open. The stored words are tested as they are, so a stamp that holds zero before any
 *   adjustment passes while the frame count is below 180. */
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
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiRingChallengeImpl::OnDraw, this, _1));

    RCPtr<CScene> scene;
    if (g_gameState.currentStage.isTwoPlayer) {
        m_project = new CProject;
        m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/2P_Ring", false));
        m_project->CreateScenes(0);

        scene = m_project->GetScene("Ring1P");
        if (scene) {
            scene->SetFrame(scene->GetMotionEnd("OpenRing"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        scene = m_project->GetScene("Ring2P");
        if (scene) {
            scene->SetFrame(scene->GetMotionEnd("OpenRing"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
    } else {
        m_project = new CProject;
        m_project->LoadFile(
            TCsdSystem::Instance()->GetProjectFileName("CsdFiles/InfoWindow", false));
        m_project->CreateScenes(0);

        scene = m_project->GetScene("Ring");
        if (scene) {
            scene->SetMotion("Open");
            scene->SetFrame(scene->GetMotionStart("Open"));
            scene->SetSpeed(1.0f);
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        scene = m_project->GetScene("Zanki");
        if (scene) {
            scene->SetMotion("Open");
            scene->SetFrame(scene->GetMotionStart("Open"));
            scene->SetSpeed(1.0f);
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
    }

    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 3; i++) {
        m_numbers[i] = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
        m_numbers[i]->FindTexture(g_numberTexDictionary, "ad_hpasc1");
        m_numbers[i]->SetupGlyphs(64, 64, 16, 18, 4);
        m_numbers[i]->SetColors(colors);
        m_numbers[i]->SetDepth(-2.7f);
    }
}

TGiRingChallengeImpl::~TGiRingChallengeImpl() {
    if (m_project) {
        delete m_project;
    }
}

void TGiRingChallengeImpl::OnDraw(RednerDrawArgs &args) {
    if (!g_gameState.displayFlags.isShown[0]) {
        return;
    }

    RCPtr<CScene> scene;
    RCPtr<CNode> node;
    PlayerStageStatus *playerStatus;
    /* Its size is inferred: the frame fits 5 to 20 bytes, and TGiCommandWindow's draw callback,
     * whose bytes do fix it, uses 8 for the same "%03d". The values fit 8 bytes: RingCount::Add
     * keeps the ring count between 0 and 999, LifeCount::Add the lives between 0 and 99, and
     * SecretKey::GetKeyCount counts at most five keys. */
    char text[8];

    if (g_gameState.currentStage.isTwoPlayer) {
        if (!m_project) {
            return;
        }
        m_project->Update();
        m_project->Draw();

        scene = m_project->GetScene("Ring1P");
        if (scene && (playerStatus = StageStatus::Instance()->GetPlayer(0)) != 0 &&
            scene->IsPaused()) {
            sprintf(text, "%03d", playerStatus->m_rings.Get());
            m_numbers[0]->Draw(84.0f, 68.0f, text, TGiNumberDisplay::ALIGN_CENTER);
        }
        scene = m_project->GetScene("Ring2P");
        if (scene && (playerStatus = StageStatus::Instance()->GetPlayer(1)) != 0 &&
            scene->IsPaused()) {
            sprintf(text, "%03d", playerStatus->m_rings.Get());
            m_numbers[1]->Draw(560.0f, 68.0f, text, TGiNumberDisplay::ALIGN_CENTER);
        }
    } else {
        playerStatus = StageStatus::Instance()->GetPlayer(0);
        if (!playerStatus) {
            return;
        }
        m_project->Update();
        m_project->Draw();

        scene = m_project->GetScene("Ring");
        if (scene && scene->IsPaused() && scene->GetSpeed() > 0.0f) {
            sprintf(text, "%03d", playerStatus->m_rings.Get());
            m_numbers[0]->Draw(78.0f, 395.0f, text, TGiNumberDisplay::ALIGN_CENTER);
        }

        scene = m_project->GetScene("Zanki");
        if (scene && scene->IsPaused()) {
            if (scene->GetSpeed() > 0.0f) {
                sprintf(text, "%d", playerStatus->m_lives.Get());
                m_numbers[1]->Draw(78.0f, 332.0f, text, TGiNumberDisplay::ALIGN_CENTER);
                sprintf(text, "%d", StageStatus::Instance()->m_keys.Get());
                m_numbers[2]->Draw(78.0f, 266.0f, text, TGiNumberDisplay::ALIGN_CENTER);
            }

            /* Once the Zanki scene has stopped, the numbers above are drawn first (while it stands
             * open), then its motion is changed. It is asked to open when any of three tests
             * holds: the game is paused, a key was added less than 180 frames ago, or the lives
             * count was adjusted less than 180 frames ago. An expired stamp only fails its own
             * test. When none holds, it is asked to close. Each request plays the scene in its
             * direction and is made only while the scene points the other way. */
            bool show = false;
            if (g_gameState.isPaused ||
                g_gameState.clock.stageFrameCount -
                        StageStatus::Instance()->m_keys.GetChangeFrame() <
                    180 ||
                g_gameState.clock.stageFrameCount - playerStatus->m_lives.GetChangeFrame() < 180) {
                show = true;
            }

            if (show && !(scene->GetSpeed() > 0.0f)) {
                scene->SetSpeed(1.0f);
                scene->Resume();
            } else if (!show && scene->GetSpeed() > 0.0f) {
                scene->SetSpeed(-1.0f);
                scene->Resume();
            }
        }
    }
}

TGiRingChallenge::TGiRingChallenge(Task *parent) : Task(parent), m_impl(new TGiRingChallengeImpl) {
    m_name = "TGiRingChallenge";
}

TGiRingChallenge::~TGiRingChallenge() {}

void TGiRingChallenge::Update(float dt) {}
