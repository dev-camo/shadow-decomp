#ifndef GAME_UNKTASKMANAGER_8001C4F8_H
#define GAME_UNKTASKMANAGER_8001C4F8_H

#include "Game/Singleton.h"
#include "layout_check.h"

class Task;

/* The task manager (placeholder name after its accessor, USA (GUPE8P) 0x8001C4F8; the class has no
 * RTTI). It owns the root of the task tree and the tasks of the 19 layers, which are the parents
 * of the game's other tasks: 0 System, 1 Audio, 2 Debug, 3 Scene, 4 PostSystem, 5 Render, 6
 * Manager, 7 Controller, 8 Command, 9 CharaColli, 10 Landscape, 11 Gadget, 12 Vehicle, 13 Player,
 * 14 Enemy, 15 PostManager, 16 Particle, 17 Editor and 18 Camera (the names that
 * Game/fn_801EB194.cpp gives them). Layers 6 to 18 are children of the Scene layer.
 *
 * Its functions are members by inference: every caller passes the object that the accessor returns
 * as the first argument, also to the two that do not use it. Their names are inferred from their
 * bodies. */
class UnkTaskManager_8001C4F8 : public Sonicteam::System::Singleton<UnkTaskManager_8001C4F8> {
  public:
    /* Creates the root task and all layers. */
    UnkTaskManager_8001C4F8();
    /* Deletes the root task, and with it the tree, and clears the layer pointers. */
    ~UnkTaskManager_8001C4F8();

    /* Updates the tree below the root task, when there is one. */
    void Update(float dt);
    /* Set and clear lbl_805EE1DC: while it is set, only tasks marked with
     * Task::SetUpdateWhilePaused are updated. */
    void Pause();
    void Resume();
    /* Finishes everything below the Scene layer, deletes it by an update with a time of 0 and
     * creates the layers 6 to 18 again. The Scene layer must exist. */
    void ResetScene();
    /* Returns the task of a layer. index is not checked: it must be 0 to 18. */
    Task *GetLayer(int index);
    /* Finishes everything below the Gadget, Vehicle and Enemy layers, which must exist
     * (placeholder name). */
    void fn_801EB2C4();

    /* 0x00 */ Task *m_root;
    /* 0x04 */ Task *m_layers[19];

  private:
    /* Create the layers 0 to 5 below the root task and 6 to 18 below the Scene layer. */
    void CreateRootLayers();
    void CreateSceneLayers();
};
CHECK_SIZEOF(UnkTaskManager_8001C4F8, 0x50);

#endif
