#ifndef GAME_GAMEINFO_TGIHISSATU_H
#define GAME_GAMEINFO_TGIHISSATU_H

#include "Game/System/TPjsCsd.h"
#include "Game/System/Task.h"
#include "Game/System/Render.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* TGiHissatu (class name from RTTI): the task of the in-game display that shows the CSD projects
 * Hissatu_Hero and Hissatu_Dark through a draw layer. Each update compares what the Y button does
 * for player 0 with each display's command (Chaos Control for the hero display, Chaos Blast for the
 * dark one) and plays the display's opening or closing motions when that starts or stops matching.
 * TGameInfomation's constructor creates it. Member and method names are inferred. */
class TGiHissatu : public Task {
  public:
    TGiHissatu(Task *parent);
    virtual ~TGiHissatu();
    virtual void Update(float dt);

    /* Loads each display's project, names its scene and plays its closing motion. */
    void LoadProjects();
    /* Releases each display's project. Matching workaround: see its definition. */
    void ReleaseProjects();
    /* The draw layer's callback: while g_gameState.displayFlags.isShown[0] is set, calls each
     * display's draw routine (TPjsCsd::Draw), which has its own checks: it draws only when the
     * display has a project and g_isCsdDrawEnabled is set. */
    void OnDraw(RednerDrawArgs &args);

    struct Display {
        /* 0x00 */ TPjsCsd csd;
        /* 0x54 */ bool open; /* set while the Y button has the display's command */
    };

    /* 0x28 */ Display m_displays[2];
    /* 0xD8 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF(TGiHissatu, 0xE0);

#endif
