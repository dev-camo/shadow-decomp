/* TGiCommandWindow (class name from RTTI): the task that shows the command window of the in-game
 * display, with its implementation class TGiCommandWindowImpl (name from the RTTI name of its draw
 * callback's binder). File name inferred from the class. Method, member and nested type names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/TGiCommandWindow.h"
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

/* The command window: the CSD project CommandWindow and, in two-player play
 * (lbl_8057D6A0.field_0xA8.field_0xA set), the project 2P_CommandWindow for player 0, drawn
 * through a draw layer, with a number display for each player's count.
 *
 * How it must be used (from what the functions check and what they do not):
 * - The constructor requires live UnkLayerManager_80046178::Instance() and TCsdSystem::Instance()
 *   objects, a non-null draw layer from fn_8004E24C, and the projects' scenes "Window", "Weapon",
 *   "Car_BCom" and "CarMeter": InitScenes uses each lookup without a null check, and the
 *   constructor uses the new projects and number displays without one (operator new is assumed to
 *   succeed). lbl_805EE68C (the "number.txd" dictionary that TGameInfomation loads) is passed to
 *   the number displays as it is.
 * - The draw callback holds the raw `this`: the layer must not draw after the object is
 *   destroyed, so nothing else may keep the layer drawing once m_layer is released.
 * - The constructor leaves the windows' field_0x14 unset, as the original does: Update reads it
 *   to add the frame time, so it can be read before UpdateWindow first resets it. No other code
 *   uses the accumulated value.
 * - Update and the draw callback require a live UnkManager_80079808::Instance() manager. In
 *   two-player play its entries 0 and 1 and both projects must be non-null; otherwise entry 0 and
 *   project 0 are used. Update reads the window scenes "Weapon" and "Car_BCom" only after checking
 *   them, but the scenes "CarMeter" and the second "Window" lookup, and the nodes "icon_gun",
 *   "button1", "icon_car" and "button2", are used without a null check.
 * - The draw callback formats the entries' word at 0x1C with "%03d" into an 8-byte buffer, so the
 *   value must lie between -999999 and 9999999.
 * - The CarMeter frame divides the entry's field_0x44 by field_0x48 without a zero check. */
class TGiCommandWindowImpl {
  public:
    /* The patterns of the nodes "icon_gun" (the first six) and "icon_car" (the others). The names
     * are inferred from the pictures that the pattern lists of the two CSD projects select, and
     * from what the player holds or can do when each is shown: the weapon's class kind
     * (Weapon::WeaponBase::GetField0x18), the vehicle's type (Vehicle::TVehicleBase::fn_801B6938)
     * or the command that Player::Control::UserInput offers. */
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
        /* Set to 0 while the window scene plays; Update adds the frame time to it. No other code
         * uses the accumulated value. */
        /* 0x14 */ float field_0x14;
    };

    TGiCommandWindowImpl();
    ~TGiCommandWindowImpl();

    void Update(float dt);
    void OnDraw(RednerDrawArgs &args);

  private:
    void InitScenes(CProject *project);
    void UpdateWindow(CProject *project, UnkEntry_80178B5C *entry, PlayerWindow *window);
    Patterns GetVehiclePatterns(UnkEntry_80178B5C *entry);
    Patterns GetWeaponPatterns(UnkEntry_80178B5C *entry);

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_projects[2];
    /* 0x10 */ PlayerWindow m_windows[2];
    /* 0x40 */ boost::shared_ptr<TGiNumberDisplay> m_numbers[2];
};
CHECK_SIZEOF(TGiCommandWindowImpl, 0x50);

TGiCommandWindowImpl::TGiCommandWindowImpl() {
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(21));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiCommandWindowImpl::OnDraw, this, _1));

    m_projects[0] = new CProject;
    m_projects[0]->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/CommandWindow", 0));
    m_projects[0]->fn_8036D598(0);
    InitScenes(m_projects[0]);

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            m_windows[i].patterns[j].icon = ICON_NONE;
            m_windows[i].patterns[j].button = BUTTON_NONE;
        }
        m_windows[i].open = false;
    }

    m_projects[1] = 0;
    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        m_projects[1] = new CProject;
        TCsdSystem::Instance()->fn_800422A8(m_projects[0],
                                            fn_800C02CC("CsdFiles/2P_CommnandWindow"));
        m_projects[1]->LoadFile(
            TCsdSystem::Instance()->fn_800423B8("CsdFiles/2P_CommandWindow", 0));
        m_projects[1]->fn_8036D598(0);
        InitScenes(m_projects[1]);
    }

    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 2; i++) {
        m_numbers[i] = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
        m_numbers[i]->fn_800BCEA8(lbl_805EE68C, "ad_hpasc1");
        m_numbers[i]->fn_800BCC54(64, 64, 16, 18, 4);
        m_numbers[i]->fn_800BCB7C(colors);
        m_numbers[i]->fn_800BCB2C(-2.7f);
    }
}

/* Matching workaround: auto_inline around this destructor, as for TGiHPGaugeBossImpl. The
 * original keeps checked_delete<T> out of line and emits this destructor at its definition; with
 * the stock GC/2.7 compiler and -inline noauto that needs auto_inline here. A tooling constraint,
 * not a claim about the original source; revisit if a destructor called from checked_delete turns
 * out to be inlined in the original. */
#pragma auto_inline on
TGiCommandWindowImpl::~TGiCommandWindowImpl() {
    for (int i = 0; i < 2; i++) {
        if (m_projects[i] != 0) {
            delete m_projects[i];
        }
    }
}
#pragma auto_inline reset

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
    m_windows[0].field_0x14 += dt;
    m_windows[1].field_0x14 += dt;

    if (lbl_8057D6A0.field_0xA8.field_0xA) {
        UpdateWindow(m_projects[1], fn_80178B5C(UnkManager_80079808::Instance(), 0), &m_windows[0]);
        UpdateWindow(m_projects[0], fn_80178B5C(UnkManager_80079808::Instance(), 1), &m_windows[1]);
    } else {
        UpdateWindow(m_projects[0], fn_80178B5C(UnkManager_80079808::Instance(), 0), &m_windows[0]);
    }

    for (int i = 0; i < 2; i++) {
        if (m_projects[i] != 0) {
            m_projects[i]->fn_8036DAD4();
        }
    }
}

void TGiCommandWindowImpl::OnDraw(RednerDrawArgs &args) {
    if (lbl_8057D6A0.field_0x148.field_0x0[0]) {
        for (int i = 0; i < 2; i++) {
            if (m_projects[i] != 0) {
                m_projects[i]->Draw();
            }
        }

        RCPtr<CScene> scene;
        char text[8];

        if (lbl_8057D6A0.field_0xA8.field_0xA) {
            scene = m_projects[1]->GetScene("Weapon");
            if (scene.Get() != 0 && IsScenePaused(scene.operator->()) &&
                scene.Get()->GetSpeed() > 0.0f) {
                sprintf(text, "%03d", fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x1C);
                m_numbers[0]->fn_800BC7BC(text, 1, 120.0f, 397.0f);
            }
            scene = m_projects[0]->GetScene("Weapon");
            if (scene.Get() != 0 && IsScenePaused(scene.operator->()) &&
                scene.Get()->GetSpeed() > 0.0f) {
                sprintf(text, "%03d", fn_80178B5C(UnkManager_80079808::Instance(), 1)->field_0x1C);
                m_numbers[1]->fn_800BC7BC(text, 1, 520.0f, 397.0f);
            }
        } else {
            scene = m_projects[0]->GetScene("Weapon");
            if (scene.Get() != 0 && IsScenePaused(scene.operator->()) &&
                scene.Get()->GetSpeed() > 0.0f) {
                sprintf(text, "%03d", fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x1C);
                m_numbers[0]->fn_800BC7BC(text, 1, 520.0f, 397.0f);
            }
        }
    }
}

TGiCommandWindowImpl::Patterns TGiCommandWindowImpl::GetWeaponPatterns(UnkEntry_80178B5C *entry) {
    Patterns patterns = {ICON_NONE, BUTTON_B};

    if (entry == 0) {
        return patterns;
    }

    switch (fn_8016EED0(entry)) {
    case 1:
        switch (entry->field_0x10) {
        case 1:
            patterns.icon = ICON_GUN;
            break;
        case 2:
            patterns.icon = ICON_CANNON;
            break;
        case 3:
            patterns.icon = ICON_LOCKON;
            break;
        case 4:
            patterns.icon = ICON_VACUUM;
            break;
        case 5:
            patterns.icon = ICON_STICK;
            break;
        case 6:
            patterns.icon = ICON_LASER;
            break;
        }
        break;
    case 2:
        /* Kind 2 keeps the default patterns; the original tests it as a case of its own. */
        break;
    }
    return patterns;
}

TGiCommandWindowImpl::Patterns TGiCommandWindowImpl::GetVehiclePatterns(UnkEntry_80178B5C *entry) {
    Patterns patterns = {ICON_NONE, BUTTON_X};

    if (entry == 0) {
        return patterns;
    }

    switch (fn_8016EEC8(entry)) {
    case 1:
        patterns.icon = ICON_LIGHT_DASH;
        break;
    case 2:
    case 5:
    case 6:
        patterns.icon = ICON_HAND;
        break;
    case 4:
        patterns.icon = ICON_SWAP_WEAPON;
        break;
    case 10:
        patterns.icon = ICON_CANCEL;
        break;
    case 7:
        patterns.icon = ICON_DARK_SPIN;
        break;
    case 12:
        patterns.button = BUTTON_A;
    case 11:
        switch (entry->field_0x18) {
        case 1:
        case 2:
        case 3:
            patterns.icon = ICON_CAR;
            break;
        case 4:
            patterns.icon = ICON_BIKE;
            break;
        case 5:
        case 6:
            patterns.icon = ICON_WALKER;
            break;
        case 7:
            patterns.icon = ICON_SAUCER;
            break;
        case 8:
        case 9:
            patterns.icon = ICON_BIRD;
            break;
        }
        break;
    }
    return patterns;
}

/* Plays the window's scenes towards what the player holds: once the "Window" scene has stopped,
 * a changed weapon or vehicle icon plays its scene backwards to hide the old icon, or, when
 * nothing is shown, forwards with the new patterns; the meter shows while a kind 12 vehicle stays
 * shown; and the window opens while any icon is shown and closes when none is. */
void TGiCommandWindowImpl::UpdateWindow(CProject *project, UnkEntry_80178B5C *entry,
                                        PlayerWindow *window) {
    RCPtr<CScene> scene;
    RCPtr<CNode> node;
    /* The patterns the player's weapon and vehicle call for. Its type is inferred from the frame:
     * the original keeps the two returned pairs in one record, the weapon's at 0x44 and the
     * vehicle's at 0x4C, besides the calls' return slots. */
    PlayerWindow next;

    scene = project->GetScene("Window");
    if (scene.Get() == 0 || !IsScenePaused(scene.operator->())) {
        window->field_0x14 = 0.0f;
        return;
    }

    next.patterns[0] = GetWeaponPatterns(entry);
    scene = project->GetScene("Weapon");
    if (scene.Get() != 0 && IsScenePaused(scene.operator->()) &&
        next.patterns[0].icon != window->patterns[0].icon) {
        if (window->patterns[0].icon == ICON_NONE) {
            scene.Get()->SetSpeed(1.0f);
            scene.Get()->Resume();
            node = scene.Get()->fn_803666B4("icon_gun");
            node.Get()->SetPattern(next.patterns[0].icon);
            node = scene.Get()->fn_803666B4("button1");
            node.Get()->SetPattern(next.patterns[0].button);
        } else {
            scene.Get()->SetSpeed(-1.0f);
            scene.Get()->Resume();
            next.patterns[0].icon = ICON_NONE;
        }
        window->patterns[0] = next.patterns[0];
    }

    next.patterns[1] = GetVehiclePatterns(entry);
    scene = project->GetScene("Car_BCom");
    bool showMeter = false;
    if (scene.Get() != 0 && IsScenePaused(scene.operator->())) {
        if (next.patterns[1].icon != window->patterns[1].icon ||
            next.patterns[1].button != window->patterns[1].button) {
            if (next.patterns[1].icon != ICON_NONE && window->patterns[1].icon == ICON_NONE) {
                scene.Get()->SetSpeed(1.0f);
                scene.Get()->Resume();
                node = scene.Get()->fn_803666B4("icon_car");
                node.Get()->SetPattern(next.patterns[1].icon);
                node = scene.Get()->fn_803666B4("button2");
                node.Get()->SetPattern(next.patterns[1].button);
            } else {
                scene.Get()->SetSpeed(-1.0f);
                scene.Get()->Resume();
                next.patterns[1].icon = ICON_NONE;
            }
            window->patterns[1] = next.patterns[1];
        } else if (window->patterns[1].icon != ICON_NONE) {
            showMeter = true;
        }
    }

    scene = project->GetScene("CarMeter");
    if (showMeter && fn_8016EEC8(entry) == 12) {
        scene.Get()->SetHidden(0);
        scene.Get()->SetFrame(20.0f * (1.0f - entry->field_0x44 / entry->field_0x48));
    } else {
        scene.Get()->SetHidden(1);
    }

    scene = project->GetScene("Window");
    if (window->open) {
        if (window->patterns[0].icon == ICON_NONE && window->patterns[1].icon == ICON_NONE) {
            scene.Get()->SetSpeed(-1.0f);
            scene.Get()->Resume();
            window->open = false;
        }
    } else if (window->patterns[0].icon != ICON_NONE || window->patterns[1].icon != ICON_NONE) {
        scene.Get()->SetSpeed(1.0f);
        scene.Get()->Resume();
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
