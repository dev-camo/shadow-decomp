#ifndef GAME_COMMON_TASKMANAGER_H
#define GAME_COMMON_TASKMANAGER_H

#include "Game/System/Singleton.h"
#include "layout_check.h"

class Task;

/* The task roots, which are the parents of the game's other tasks. The names are those that
 * TaskManager gives the tasks. An enumeration in the original too: the lists from which TaskManager
 * creates them hold words in the GameCube releases (USA (GUPE8P) 0x8053DC64 and 0x8053DC7C) and
 * single bytes in the PS2 release (SLUS-21261, 0x789170 and 0x789178), as the enumerations of the
 * two compilers are. */
namespace TaskRoot {
enum Id {
    /* No root (name and value inferred). The PS2 release sign-extends the ids from one byte
     * (0x2D6F90), and CodeWarrior makes the byte of an enumeration signed only when one of the
     * enumerators is negative. */
    None = -1,
    System = 0,
    Audio = 1,
    Debug = 2,
    Scene = 3, /* the parent of all roots from Manager on */
    PostSystem = 4,
    Render = 5,
    Manager = 6,
    Controller = 7,
    Command = 8,
    CharaColli = 9,
    Landscape = 10,
    Gadget = 11,
    Vehicle = 12,
    Player = 13,
    Enemy = 14,
    PostManager = 15,
    Particle = 16,
    Editor = 17,
    Camera = 18,
    Count
};
}

/* The task manager (its accessor is at USA (GUPE8P) 0x8001C4F8). The North American Xbox release
 * names it and GetTaskRoot in a message of the function at 0x61FF0. It owns the root of the task
 * tree and the task roots (TaskRoot::Id).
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
     * creates the roots below it again. The Scene root must exist. */
    void ResetScene();
    /* Returns a task root. */
    Task *GetTaskRoot(TaskRoot::Id root);
    /* Finishes everything below a task root, which must exist. Both functions that call it expand
     * it. The North American Xbox release names it in the message of its check, "TaskManager::Reset
     * : Null Pointer Exception", which stands three times in the function at 0x62020
     * (ResetSetObjects) and once in the one at 0x62210 (ResetScene). The parameter is inferred. */
    void Reset(TaskRoot::Id root);
    /* Finishes everything below the Gadget, Vehicle and Enemy roots, which must exist (name
     * inferred; confirmed member function in the North American Xbox release at 0x62020). */
    void ResetSetObjects();

    /* 0x00 */ Task *m_root;
    /* 0x04 */ Task *m_taskRoots[TaskRoot::Count];

  private:
    /* Create the task roots up to Render below the root task and the others below the Scene
     * root. */
    void CreateFirstTaskRoots();
    void CreateSceneTaskRoots();
};
CHECK_SIZEOF(TaskManager, 0x50);

#endif
