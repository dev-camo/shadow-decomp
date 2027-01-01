/* TGiCommandWindow (class name from RTTI): the task that shows the command window of the in-game
 * display, with its implementation class TGiCommandWindowImpl (name from the RTTI name of its draw
 * callback's binder). File name inferred from the class, without its T (see VehicleCar.cpp).
 * Method, member and nested type names are inferred. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/GiCommandWindow.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GameInfo/GameInfomation.h"
#include "Game/GameInfo/GiNumberDisplay.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Stage/StageStatus.h"
#include "Game/Weapon/WeaponBase.h"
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

/* The command window: the CSD project CommandWindow and, in two-player play
 * (g_gameState.currentStage.isTwoPlayer set), the project 2P_CommandWindow for player 0, drawn
 * through a draw layer, with a number display for each player's bullets.
 *
 * How it must be used (from what the functions check and what they do not):
 * - The constructor requires live RenderLevelManager::Instance() and TCsdSystem::Instance()
 *   objects, a non-null draw layer from CreateRender, and the projects' scenes "Window", "Weapon",
 *   "Car_BCom" and "CarMeter": InitScenes uses each lookup without a null check, and the
 *   constructor uses the new projects and number displays without one (operator new is assumed to
 *   succeed). g_numberTexDictionary (the "number.txd" dictionary that TGameInfomation loads) is
 *   passed to the number displays as it is.
 * - The draw callback holds the raw `this`: the layer must not draw after the object is destroyed,
 *   so nothing else may keep the layer drawing once m_layer is released.
 * - In matching builds, the constructor leaves the windows' pausedTime unset, as the original does:
 *   Update reads both to add the frame time (even in single-player mode, where only m_windows[0]
 *   reaches UpdateWindow), so it can be read before UpdateWindow first resets it. Portable builds
 *   initialize both pausedTime timers to 0.0f. No other code uses the accumulated value.
 * - Update and the draw callback require a live StageStatus::Instance(). In two-player play both
 *   projects must be non-null; otherwise player 0 and project 0 are used. Update reads the window
 *   scenes "Weapon" and "Car_BCom" only after checking them, but the scenes "CarMeter" and the
 *   second "Window" lookup, and the nodes "icon_gun", "button1", "icon_car" and "button2", are used
 *   without a null check.
 * - The draw callback formats the players' bullets with "%03d" into an 8-byte buffer, so the count
 *   must lie between -999999 and 9999999.
 * - The CarMeter frame divides the vehicle's health by its maximum without a zero check. */
class TGiCommandWindowImpl {
  public:
    /* The patterns of the nodes "icon_gun" (the first six) and "icon_car" (the others). The names
     * are inferred from the pictures that the pattern lists of the two CSD projects select, and
     * from what the player holds or can do when each is shown: the weapon's type
     * (Weapon::WeaponBase::GetType), the vehicle's kind (Vehicle::TVehicleBase::GetKind) or the
     * command that Player::Control::UserInput offers. */
    enum Icon {
        ICON_STICK,  /* a knife */
        ICON_GUN,    /* a pistol */
        ICON_CANNON, /* a bazooka */
        ICON_LOCKON, /* a launcher in front of a target mark */
        ICON_VACUUM, /* a Black Arms weapon */
        ICON_LASER,  /* a barrel with a bright tip */
        ICON_CAR,
        ICON_BIKE,
        ICON_WALKER,
        ICON_SAUCER,
        ICON_BIRD,
        ICON_LIGHT_DASH,  /* an arrow into a ring */
        ICON_HAND,        /* to pick up, throw or approach something */
        ICON_SWAP_WEAPON, /* two arrows in a circle */
        ICON_CANCEL,      /* a cross */
        ICON_DARK_SPIN,   /* an arrow into a dark disc */
        ICON_NONE
    };

    /* The patterns of the nodes "button1" and "button2" (names from the pictures, as for Icon). */
    enum Button { BUTTON_B, BUTTON_X, BUTTON_A, BUTTON_NONE };

    /* What an icon node and its button node show. */
    struct Patterns {
        /* 0x0 */ Icon icon;
        /* 0x4 */ Button button;
    };

    /* What one player's window shows. */
    struct PlayerWindow {
        /* The weapon's patterns, then those of the vehicle or of another command (an array: the
         * constructor fills both in one loop). */
        /* 0x00 */ Patterns patterns[2];
        /* 0x10 */ bool open;
        /* Frame time accumulated in Update for both windows (even in single-player mode, where only
         * m_windows[0] reaches UpdateWindow); UpdateWindow resets it to 0 while the "Window" scene
         * is missing or playing. No other code uses the accumulated value. */
        /* 0x14 */ float pausedTime;
    };

    TGiCommandWindowImpl();
    ~TGiCommandWindowImpl();

    void Update(float dt);
    void OnDraw(RednerDrawArgs &args);

  private:
    void InitScenes(CProject *project);
    void UpdateWindow(CProject *project, PlayerStageStatus *playerStatus, PlayerWindow *window);
    Patterns GetVehiclePatterns(PlayerStageStatus *playerStatus);
    Patterns GetWeaponPatterns(PlayerStageStatus *playerStatus);

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_projects[2];
    /* 0x10 */ PlayerWindow m_windows[2];
    /* 0x40 */ boost::shared_ptr<TGiNumberDisplay> m_numbers[2];
};
CHECK_SIZEOF_GC(TGiCommandWindowImpl, 0x50);
CHECK_SIZEOF_PS2(TGiCommandWindowImpl, 0x38);

TGiCommandWindowImpl::TGiCommandWindowImpl() {
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiCommandWindowImpl::OnDraw, this, _1));

    m_projects[0] = new CProject;
    m_projects[0]->LoadFile(
        TCsdSystem::Instance()->GetProjectFileName("CsdFiles/CommandWindow", false));
    m_projects[0]->CreateScenes(0);
    InitScenes(m_projects[0]);

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            m_windows[i].patterns[j].icon = ICON_NONE;
            m_windows[i].patterns[j].button = BUTTON_NONE;
        }
        m_windows[i].open = false;
        //! @bug The constructor leaves both windows' pausedTime uninitialized (no +0x24 or +0x3C
        //! store in USA (GUPE8P) 0x801FF47C, Japan (GUPJ8P) 0x801FF798, or PAL (GUPP8P)
        //! 0x801FF78C), and Update reads and adds dt to both on the first frame (USA 0x801FEC04,
        //! Japan 0x801FEF20, PAL 0x801FEF14) before UpdateWindow can clear them. Portable builds
        //! initialize pausedTime to 0.0f.
#ifndef SHADOW_MATCHING
        m_windows[i].pausedTime = 0.0f;
#endif
    }

    m_projects[1] = 0;
    if (g_gameState.currentStage.isTwoPlayer) {
        m_projects[1] = new CProject;
        TCsdSystem::Instance()->LoadTexDictionary(
            m_projects[0], GetLocalizedTxdFileName("CsdFiles/2P_CommnandWindow"));
        m_projects[1]->LoadFile(
            TCsdSystem::Instance()->GetProjectFileName("CsdFiles/2P_CommandWindow", false));
        m_projects[1]->CreateScenes(0);
        InitScenes(m_projects[1]);
    }

    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 2; i++) {
        m_numbers[i] = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
        m_numbers[i]->FindTexture(g_numberTexDictionary, "ad_hpasc1");
        m_numbers[i]->SetupGlyphs(64, 64, 16, 18, 4);
        m_numbers[i]->SetColors(colors);
        m_numbers[i]->SetDepth(-2.7f);
    }
}

TGiCommandWindowImpl::~TGiCommandWindowImpl() {
    for (int i = 0; i < 2; i++) {
        if (m_projects[i]) {
            delete m_projects[i];
        }
    }
}

void TGiCommandWindowImpl::InitScenes(CProject *project) {
    RCPtr<CScene> scene;

    scene = project->GetScene("Window");
    scene->SetMotion("Open");
    scene->SetFrame(scene->GetMotionStart("Open"));
    scene->SetSpeed(-1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);

    scene = project->GetScene("Weapon");
    scene->SetMotion("Open");
    scene->SetFrame(scene->GetMotionStart("Open"));
    scene->SetSpeed(-1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);

    scene = project->GetScene("Car_BCom");
    scene->SetMotion("Open");
    scene->SetFrame(scene->GetMotionStart("Open"));
    scene->SetSpeed(-1.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);

    scene = project->GetScene("CarMeter");
    scene->SetMotion("DefaultAnim");
    scene->SetSpeed(0.0f);
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetHidden(1);
}

void TGiCommandWindowImpl::Update(float dt) {
    m_windows[0].pausedTime += dt;
    m_windows[1].pausedTime += dt;

    if (g_gameState.currentStage.isTwoPlayer) {
        UpdateWindow(m_projects[1], StageStatus::Instance()->GetPlayer(0), &m_windows[0]);
        UpdateWindow(m_projects[0], StageStatus::Instance()->GetPlayer(1), &m_windows[1]);
    } else {
        UpdateWindow(m_projects[0], StageStatus::Instance()->GetPlayer(0), &m_windows[0]);
    }

    for (int i = 0; i < 2; i++) {
        if (m_projects[i]) {
            m_projects[i]->Update();
        }
    }
}

void TGiCommandWindowImpl::OnDraw(RednerDrawArgs &args) {
    if (g_gameState.displayFlags.isShown[0]) {
        for (int i = 0; i < 2; i++) {
            if (m_projects[i]) {
                m_projects[i]->Draw();
            }
        }

        RCPtr<CScene> scene;
        char text[8];

        if (g_gameState.currentStage.isTwoPlayer) {
            scene = m_projects[1]->GetScene("Weapon");
            if (scene && scene->IsPaused() && scene->GetSpeed() > 0.0f) {
                sprintf(text, "%03d", StageStatus::Instance()->GetPlayer(0)->m_bullets.m_count);
                m_numbers[0]->Draw(120.0f, 397.0f, text, TGiNumberDisplay::ALIGN_CENTER);
            }
            scene = m_projects[0]->GetScene("Weapon");
            if (scene && scene->IsPaused() && scene->GetSpeed() > 0.0f) {
                sprintf(text, "%03d", StageStatus::Instance()->GetPlayer(1)->m_bullets.m_count);
                m_numbers[1]->Draw(520.0f, 397.0f, text, TGiNumberDisplay::ALIGN_CENTER);
            }
        } else {
            scene = m_projects[0]->GetScene("Weapon");
            if (scene && scene->IsPaused() && scene->GetSpeed() > 0.0f) {
                sprintf(text, "%03d", StageStatus::Instance()->GetPlayer(0)->m_bullets.m_count);
                m_numbers[0]->Draw(520.0f, 397.0f, text, TGiNumberDisplay::ALIGN_CENTER);
            }
        }
    }
}

TGiCommandWindowImpl::Patterns
TGiCommandWindowImpl::GetWeaponPatterns(PlayerStageStatus *playerStatus) {
    Patterns patterns = {ICON_NONE, BUTTON_B};

    if (!playerStatus) {
        return patterns;
    }

    switch (playerStatus->m_buttons.GetCommandX()) {
    case ActionButtons::COMMAND_X_WEAPON:
        switch (playerStatus->m_buttons.m_weaponType) {
        case Weapon::Type::Gun:
            patterns.icon = ICON_GUN;
            break;
        case Weapon::Type::Cannon:
            patterns.icon = ICON_CANNON;
            break;
        case Weapon::Type::Lockon:
            patterns.icon = ICON_LOCKON;
            break;
        case Weapon::Type::Vacuum:
            patterns.icon = ICON_VACUUM;
            break;
        case Weapon::Type::Stick:
            patterns.icon = ICON_STICK;
            break;
        case Weapon::Type::Laser:
            patterns.icon = ICON_LASER;
            break;
        }
        break;
    case ActionButtons::COMMAND_X_VEHICLE:
        /* A vehicle keeps the default patterns; the original tests it as a case of its own. */
        break;
    }
    return patterns;
}

TGiCommandWindowImpl::Patterns
TGiCommandWindowImpl::GetVehiclePatterns(PlayerStageStatus *playerStatus) {
    Patterns patterns = {ICON_NONE, BUTTON_X};

    if (!playerStatus) {
        return patterns;
    }

    switch (playerStatus->m_buttons.GetCommandB()) {
    case ActionButtons::COMMAND_B_LIGHT_DASH:
        patterns.icon = ICON_LIGHT_DASH;
        break;
    case ActionButtons::COMMAND_B_PICKUP:
    case ActionButtons::COMMAND_B_THROW:
    case ActionButtons::COMMAND_B_TURN_OVER:
        patterns.icon = ICON_HAND;
        break;
    case ActionButtons::COMMAND_B_WEAPON_CHANGE:
        patterns.icon = ICON_SWAP_WEAPON;
        break;
    case ActionButtons::COMMAND_B_CANCEL:
        patterns.icon = ICON_CANCEL;
        break;
    case ActionButtons::COMMAND_B_DARK_SPIN_DASH:
        patterns.icon = ICON_DARK_SPIN;
        break;
    case ActionButtons::COMMAND_B_CONTROL_VEHICLE:
        patterns.button = BUTTON_A;
    case ActionButtons::COMMAND_B_GET_ON_VEHICLE:
        switch (playerStatus->m_buttons.m_vehicleKind) {
        case Vehicle::Kind::NormalCar:
        case Vehicle::Kind::OpenCar:
        case Vehicle::Kind::ArmedCar:
            patterns.icon = ICON_CAR;
            break;
        case Vehicle::Kind::Bike:
            patterns.icon = ICON_BIKE;
            break;
        case Vehicle::Kind::Walker:
        case Vehicle::Kind::WalkerCannon:
            patterns.icon = ICON_WALKER;
            break;
        case Vehicle::Kind::AirSaucer:
            patterns.icon = ICON_SAUCER;
            break;
        case Vehicle::Kind::AirWing:
        case Vehicle::Kind::AirBolt:
            patterns.icon = ICON_BIRD;
            break;
        }
        break;
    }
    return patterns;
}

/* Plays the window's scenes towards what the player holds: once the "Window" scene has stopped, a
 * changed weapon or vehicle icon plays its scene backwards to hide the old icon, or, when nothing
 * is shown, forwards with the new patterns; the meter shows while a vehicle that the player
 * controls stays shown; and the window opens while any icon is shown and closes when none is. */
void TGiCommandWindowImpl::UpdateWindow(CProject *project, PlayerStageStatus *playerStatus,
                                        PlayerWindow *window) {
    RCPtr<CScene> scene;
    RCPtr<CNode> node;
    /* The patterns the player's weapon and vehicle call for. Its type is inferred from the frame:
     * the original keeps the two returned pairs in one record, the weapon's at 0x44 and the
     * vehicle's at 0x4C, besides the calls' return slots. */
    PlayerWindow next;

    scene = project->GetScene("Window");
    if (!scene || !scene->IsPaused()) {
        window->pausedTime = 0.0f;
        return;
    }

    next.patterns[0] = GetWeaponPatterns(playerStatus);
    scene = project->GetScene("Weapon");
    if (scene && scene->IsPaused() && next.patterns[0].icon != window->patterns[0].icon) {
        if (window->patterns[0].icon == ICON_NONE) {
            scene->SetSpeed(1.0f);
            scene->Resume();
            node = scene->GetNode("icon_gun");
            node->SetPattern(next.patterns[0].icon);
            node = scene->GetNode("button1");
            node->SetPattern(next.patterns[0].button);
        } else {
            scene->SetSpeed(-1.0f);
            scene->Resume();
            next.patterns[0].icon = ICON_NONE;
        }
        window->patterns[0] = next.patterns[0];
    }

    next.patterns[1] = GetVehiclePatterns(playerStatus);
    scene = project->GetScene("Car_BCom");
    bool showMeter = false;
    if (scene && scene->IsPaused()) {
        if (next.patterns[1].icon != window->patterns[1].icon ||
            next.patterns[1].button != window->patterns[1].button) {
            if (next.patterns[1].icon != ICON_NONE && window->patterns[1].icon == ICON_NONE) {
                scene->SetSpeed(1.0f);
                scene->Resume();
                node = scene->GetNode("icon_car");
                node->SetPattern(next.patterns[1].icon);
                node = scene->GetNode("button2");
                node->SetPattern(next.patterns[1].button);
            } else {
                scene->SetSpeed(-1.0f);
                scene->Resume();
                next.patterns[1].icon = ICON_NONE;
            }
            window->patterns[1] = next.patterns[1];
        } else if (window->patterns[1].icon != ICON_NONE) {
            showMeter = true;
        }
    }

    scene = project->GetScene("CarMeter");
    if (showMeter &&
        playerStatus->m_buttons.GetCommandB() == ActionButtons::COMMAND_B_CONTROL_VEHICLE) {
        scene->SetHidden(0);
        scene->SetFrame(20.0f * (1.0f - playerStatus->m_vehicle.m_health /
                                            playerStatus->m_vehicle.m_maxHealth));
    } else {
        scene->SetHidden(1);
    }

    scene = project->GetScene("Window");
    if (window->open) {
        if (window->patterns[0].icon == ICON_NONE && window->patterns[1].icon == ICON_NONE) {
            scene->SetSpeed(-1.0f);
            scene->Resume();
            window->open = false;
        }
    } else if (window->patterns[0].icon != ICON_NONE || window->patterns[1].icon != ICON_NONE) {
        scene->SetSpeed(1.0f);
        scene->Resume();
        window->open = true;
    }
}

TGiCommandWindow::TGiCommandWindow(Task *parent) : Task(parent), m_impl(new TGiCommandWindowImpl) {
    m_name = "TGiCommandWindow";
}

TGiCommandWindow::~TGiCommandWindow() {}

void TGiCommandWindow::Update(float dt) {
    m_impl->Update(dt);
}
