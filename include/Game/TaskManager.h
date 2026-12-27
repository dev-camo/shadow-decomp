#ifndef GAME_TASKMANAGER_H
#define GAME_TASKMANAGER_H

#include "Game/Singleton.h"
#include "layout_check.h"

class Task;

/* The task manager (its accessor is at USA (GUPE8P) 0x8001C4F8). The North American Xbox release
 * names it and GetTaskRoot in a message of the function at 0x61FF0. It owns the root of the task
 * tree and the 19 task roots, which are the parents of the game's other tasks: 0 System, 1 Audio, 2
 * Debug, 3 Scene, 4 PostSystem, 5 Render, 6 Manager, 7 Controller, 8 Command, 9 CharaColli, 10
 * Landscape, 11 Gadget, 12 Vehicle, 13 Player, 14 Enemy, 15 PostManager, 16 Particle, 17 Editor and
 * 18 Camera (the names that Game/TaskManager.cpp gives them). The roots 6 to 18 are children of the
 * Scene root.
 *
 * Its functions are members by inference: every caller passes the object that the accessor returns
 * as the first argument, also to the two that do not use it. The other names are inferred from the
 * functions' bodies. */
class TaskManager : public Sonicteam::System::Singleton<TaskManager> {
  public:
    /* Creates the root task and all task roots. */
    TaskManager();
    /* Deletes the root task, and with it the tree, and clears the pointers to the task roots. */
    ~TaskManager();

    /* Updates the tree below the root task, when there is one. */
    void Update(float dt);
    /* Set and clear g_tasksPaused: while it is set, only tasks marked with
     * Task::SetUpdateWhilePaused are updated. */
    void Pause();
    void Resume();
    /* Finishes everything below the Scene root, deletes it by an update with a time of 0 and
     * creates the roots 6 to 18 again. The Scene root must exist. */
    void ResetScene();
    /* Returns a task root. index is not checked: it must be 0 to 18. */
    Task *GetTaskRoot(int index);
    /* Finishes everything below a task root, which must exist. Both functions that call it expand
     * it. The North American Xbox release names it in the message of its check, "TaskManager::Reset
     * : Null Pointer Exception", which stands three times in the function at 0x62020
     * (ResetSetObjects) and once in the one at 0x62210 (ResetScene). The parameter is inferred. */
    void Reset(int index);
    /* Finishes everything below the Gadget, Vehicle and Enemy roots, which must exist (name
     * inferred; confirmed member function in the North American Xbox release at 0x62020). */
    void ResetSetObjects();

    /* 0x00 */ Task *m_root;
    /* 0x04 */ Task *m_taskRoots[19];

  private:
    /* Create the task roots 0 to 5 below the root task and 6 to 18 below the Scene root. */
    void CreateFirstTaskRoots();
    void CreateSceneTaskRoots();
};
CHECK_SIZEOF(TaskManager, 0x50);

#endif
