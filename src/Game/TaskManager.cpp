#include "Game/TaskManager.h"
#include "Game/Task.h"
#include <dolphin/types.h>

/* The names of the task roots and the orders in which TaskManager creates them (USA .data
 * 0x8053DC18, 0x8053DC64 and 0x8053DC7C; names inferred from the string literals and loops). */
static const char *s_taskRootNames[19] = {
    "System",     "Audio",       "Debug",      "Scene",     "PostSystem", "Render",  "Manager",
    "Controller", "Command",     "CharaColli", "Landscape", "Gadget",     "Vehicle", "Player",
    "Enemy",      "PostManager", "Particle",   "Editor",    "Camera",
};

static s32 s_firstTaskRoots[6] = {0, 1, 2, 3, 4, 5};
static s32 s_sceneTaskRoots[13] = {6, 7, 8, 9, 10, 11, 12, 14, 13, 15, 16, 17, 18};

/* File name inferred from the class. Definitions are in reverse address order for MWCC's -inline
 * deferred emission. */

TaskManager::TaskManager() {
    m_root = new Task(0);
    CreateFirstTaskRoots();
    CreateSceneTaskRoots();
}

TaskManager::~TaskManager() {
    delete m_root;
    m_root = 0;
    for (int i = 0; i < 19; i++) {
        m_taskRoots[i] = 0;
    }
}

void TaskManager::Update(float dt) {
    if (m_root != 0) {
        m_root->UpdateDescendants(dt);
    }
}

void TaskManager::Pause() {
    g_tasksPaused = true;
}

void TaskManager::Resume() {
    g_tasksPaused = false;
}

void TaskManager::ResetScene() {
    Reset(3);
    m_taskRoots[3]->UpdateDescendants(0.0f);
    CreateSceneTaskRoots();
}

Task *TaskManager::GetTaskRoot(int index) {
    return m_taskRoots[index];
}

void TaskManager::Reset(int index) {
    m_taskRoots[index]->FinishDescendants();
}

void TaskManager::ResetSetObjects() {
    Reset(11);
    Reset(12);
    Reset(14);
}

/* Dereferences each allocated task without a null check. */
void TaskManager::CreateFirstTaskRoots() {
    for (int i = 0; i < 6; i++) {
        s32 index = s_firstTaskRoots[i];
        m_taskRoots[index] = new Task(m_root);
        m_taskRoots[index]->SetUpdateWhilePaused();
        m_taskRoots[index]->m_name = s_taskRootNames[index];
    }
}

/* Dereferences each allocated task without a null check. */
void TaskManager::CreateSceneTaskRoots() {
    for (int i = 0; i < 13; i++) {
        s32 index = s_sceneTaskRoots[i];
        m_taskRoots[index] = new Task(m_taskRoots[3]);
        m_taskRoots[index]->SetUpdateWhilePaused();
        m_taskRoots[index]->m_name = s_taskRootNames[index];
    }
}
