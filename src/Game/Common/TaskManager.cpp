#include "Game/Common/TaskManager.h"
#include "Game/System/Task.h"
#include <dolphin/types.h>

/* The names of the task roots and the orders in which TaskManager creates them (USA .data
 * 0x8053DC18, 0x8053DC64 and 0x8053DC7C; names inferred from the string literals and loops). */
static const char *s_taskRootNames[TaskRoot::Count] = {
    "System",     "Audio",       "Debug",      "Scene",     "PostSystem", "Render",  "Manager",
    "Controller", "Command",     "CharaColli", "Landscape", "Gadget",     "Vehicle", "Player",
    "Enemy",      "PostManager", "Particle",   "Editor",    "Camera",
};

static TaskRoot::Id s_firstTaskRoots[6] = {
    TaskRoot::System, TaskRoot::Audio,      TaskRoot::Debug,
    TaskRoot::Scene,  TaskRoot::PostSystem, TaskRoot::Render,
};
static TaskRoot::Id s_sceneTaskRoots[13] = {
    TaskRoot::Manager,   TaskRoot::Controller,  TaskRoot::Command,  TaskRoot::CharaColli,
    TaskRoot::Landscape, TaskRoot::Gadget,      TaskRoot::Vehicle,  TaskRoot::Enemy,
    TaskRoot::Player,    TaskRoot::PostManager, TaskRoot::Particle, TaskRoot::Editor,
    TaskRoot::Camera,
};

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
    for (int i = 0; i < TaskRoot::Count; i++) {
        m_taskRoots[i] = 0;
    }
}

void TaskManager::Update(float dt) {
    if (m_root) {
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
    Reset(TaskRoot::Scene);
    m_taskRoots[TaskRoot::Scene]->UpdateDescendants(0.0f);
    CreateSceneTaskRoots();
}

Task *TaskManager::GetTaskRoot(TaskRoot::Id root) {
    return m_taskRoots[root];
}

void TaskManager::Reset(TaskRoot::Id root) {
    m_taskRoots[root]->FinishDescendants();
}

void TaskManager::ResetSetObjects() {
    Reset(TaskRoot::Gadget);
    Reset(TaskRoot::Vehicle);
    Reset(TaskRoot::Enemy);
}

/* Dereferences each allocated task without a null check. */
void TaskManager::CreateFirstTaskRoots() {
    for (int i = 0; i < 6; i++) {
        TaskRoot::Id root = s_firstTaskRoots[i];
        m_taskRoots[root] = new Task(m_root);
        m_taskRoots[root]->SetUpdateWhilePaused();
        m_taskRoots[root]->m_name = s_taskRootNames[root];
    }
}

/* Dereferences each allocated task without a null check. */
void TaskManager::CreateSceneTaskRoots() {
    for (int i = 0; i < 13; i++) {
        TaskRoot::Id root = s_sceneTaskRoots[i];
        m_taskRoots[root] = new Task(m_taskRoots[TaskRoot::Scene]);
        m_taskRoots[root]->SetUpdateWhilePaused();
        m_taskRoots[root]->m_name = s_taskRootNames[root];
    }
}
