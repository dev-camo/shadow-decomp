#ifndef GAME_GAMEINFO_TGICOMMANDWINDOW_H
#define GAME_GAMEINFO_TGICOMMANDWINDOW_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The implementation object, defined in the task's file (class name from the RTTI name of its
 * draw callback's binder). */
class TGiCommandWindowImpl;

/* TGiCommandWindow (class name from RTTI): the task of the in-game display that shows the command
 * window, the icons of the weapon and the vehicle a player holds with their button prompts, from
 * the CSD project CommandWindow (and, in two-player play, a second project for the other
 * player). It owns an implementation object and updates it every frame. TGameInfomation's
 * constructor creates it. Member names are inferred. */
class TGiCommandWindow : public Task {
  public:
    explicit TGiCommandWindow(Task *parent);
    virtual ~TGiCommandWindow();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<TGiCommandWindowImpl> m_impl;
};
CHECK_SIZEOF(TGiCommandWindow, 0x30);

#endif
