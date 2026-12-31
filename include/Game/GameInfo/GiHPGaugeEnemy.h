#ifndef GAME_GAMEINFO_GIHPGAUGEENEMY_H
#define GAME_GAMEINFO_GIHPGAUGEENEMY_H

#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The implementation object, defined in the gauge's file (class name from the RTTI name of its
 * draw callback's binder). */
class GiHPGaugeEnemyImpl;

/* GiHPGaugeEnemy (class name from the RTTI names of boost::checked_deleter<GiHPGaugeEnemy> and of
 * the shared_ptr counter that deletes it): an enemy HP gauge of the in-game display, a copy of the
 * CSD project HPBar drawn where a 3D position appears on the screen. Its users hold it through
 * boost::shared_ptr (Create returns one). It owns an implementation object and passes each call on
 * to it. Method and member names and the parameter and return types are inferred, and so is that
 * the functions which take no gauge are members; the scoped_ptr member follows from the out-of-line
 * operator-> (0x800BF000 in the USA release) and the member destructor's checked_delete call
 * (0x800BF1B4). */
class GiHPGaugeEnemy {
  public:
    /* Requires a live RenderLevelManager::Instance() and a layer from CreateRender for the draw
     * callback. Also requires the shared project loaded by LoadProject and its HPBar scene. Without
     * the project, the implementation leaves its copy pointer unset and still tests it on
     * destruction. With a copy, it looks up the nodes without checking the scene. */
    GiHPGaugeEnemy();
    ~GiHPGaugeEnemy();

    /* Returns a new gauge. */
    static boost::shared_ptr<GiHPGaugeEnemy> Create();
    /* Creates the project that every gauge copies and loads the project file CsdFiles/HPBar into it
     * (the file name goes through TCsdSystem::GetProjectFileName). TGameInfomation's constructor
     * calls it unless g_gameState.currentStage.isEvent is set. */
    static void LoadProject();
    /* Deletes the project that every gauge copies, when there is one. TGameInfomation's destructor
     * calls it. */
    static void ReleaseProject();

    /* Sets the gauge's width: the node "outline" gets a quarter of it as its x scale, and the x
     * translations of the three outline nodes are scaled by the same factor; a negative width
     * stands for 4 (-1 until set). */
    void SetWidth(float width);
    /* Sets the depth beyond which the gauge is not drawn (200 until set). */
    void SetFarDistance(float distance);
    /* Sets the distance that the gauge's scale is computed from: the scale is this distance
     * divided by the gauge's depth, adjusted by the sizes of the screen's two rectangles (50
     * until set). */
    void SetScaleDistance(float distance);
    /* Sets the 3D position that the gauge is drawn at once projected (the const reference is
     * inferred). */
    void SetPosition(const Vector3 &position);
    /* Sets the value that the gauge shows and returns the previous one: the scene's frame is 20
     * times 1 less the value (1 until set). */
    float SetValue(float value);
    /* Sets whether the gauge is drawn and returns the previous setting (false until set). */
    bool SetEnabled(bool enabled);
    /* Returns whether the gauge is drawn (the const qualifier is inferred). */
    bool IsEnabled() const;

    /* 0x0 */ boost::scoped_ptr<GiHPGaugeEnemyImpl> m_impl;
};
CHECK_SIZEOF(GiHPGaugeEnemy, 0x4);

#endif
