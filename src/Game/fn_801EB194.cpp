#include "Game/Task.h"
#include <dolphin/types.h>

/* Task-system pause/skip flag read by fn_8004EC68 (USA .sbss 0x805EE1DC; defined elsewhere). */
extern u8 lbl_805EE1DC;

/* Layer names and creation order tables for UnkTaskManager_8001C4F8 (USA .data 0x8053DC18,
 * 0x8053DC64 and 0x8053DC7C; names inferred from the string literals and loops). */
static const char *s_layerNames[19] = {
    "System",     "Audio",       "Debug",      "Scene",     "PostSystem", "Render",  "Manager",
    "Controller", "Command",     "CharaColli", "Landscape", "Gadget",     "Vehicle", "Player",
    "Enemy",      "PostManager", "Particle",   "Editor",    "Camera",
};

static s32 s_rootLayers[6] = {0, 1, 2, 3, 4, 5};
static s32 s_sceneLayers[13] = {6, 7, 8, 9, 10, 11, 12, 14, 13, 15, 16, 17, 18};

extern "C" {
void fn_801EB194(UnkTaskManager_8001C4F8 *manager);
void fn_801EB22C(UnkTaskManager_8001C4F8 *manager);
void fn_801EB2C4(UnkTaskManager_8001C4F8 *manager);
void fn_801EB314(UnkTaskManager_8001C4F8 *manager);
void fn_801EB358(void);
void fn_801EB364(void);
void fn_801EB370(UnkTaskManager_8001C4F8 *manager, float dt);
}

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

UnkTaskManager_8001C4F8::UnkTaskManager_8001C4F8() {
    m_root = new Task(0);
    fn_801EB22C(this);
    fn_801EB194(this);
}

UnkTaskManager_8001C4F8::~UnkTaskManager_8001C4F8() {
    delete m_root;
    m_root = 0;
    for (int i = 0; i < 19; i++) {
        m_layers[i] = 0;
    }
}

extern "C" {

/* Updates the root task's children with dt when m_root is non-null (requires non-null manager). */
void fn_801EB370(UnkTaskManager_8001C4F8 *manager, float dt) {
    if (manager->m_root != 0) {
        fn_8004EC68(manager->m_root, dt);
    }
}

void fn_801EB364(void) {
    lbl_805EE1DC = 1;
}

void fn_801EB358(void) {
    lbl_805EE1DC = 0;
}

/* Marks all descendants of the Scene layer (index 3) finished, flushes them with dt = 0, and
 * recreates the 13 scene-level layer tasks (requires non-null manager and m_layers[3]). */
void fn_801EB314(UnkTaskManager_8001C4F8 *manager) {
    fn_8004EE88(manager->m_layers[3]);
    fn_8004EC68(manager->m_layers[3], 0.0f);
    fn_801EB194(manager);
}

/* Returns the layer task at index (requires non-null manager and 0 <= index < 19). */
Task *fn_801EB304(UnkTaskManager_8001C4F8 *manager, int index) {
    return manager->m_layers[index];
}

/* Marks all descendants of the Gadget (11), Vehicle (12) and Enemy (14) layers finished (requires
 * non-null manager and layer pointers). */
void fn_801EB2C4(UnkTaskManager_8001C4F8 *manager) {
    fn_8004EE88(manager->m_layers[11]);
    fn_8004EE88(manager->m_layers[12]);
    fn_8004EE88(manager->m_layers[14]);
}

/* Creates the six root-level layer tasks under m_root (dereferences each allocated task without a
 * null check). */
void fn_801EB22C(UnkTaskManager_8001C4F8 *manager) {
    for (int i = 0; i < 6; i++) {
        s32 layer = s_rootLayers[i];
        manager->m_layers[layer] = new Task(manager->m_root);
        manager->m_layers[layer]->m_flags |= 0x100;
        manager->m_layers[layer]->m_name = s_layerNames[layer];
    }
}

/* Creates the 13 scene-level layer tasks under the Scene layer (index 3; dereferences each
 * allocated task without a null check). */
void fn_801EB194(UnkTaskManager_8001C4F8 *manager) {
    for (int i = 0; i < 13; i++) {
        s32 layer = s_sceneLayers[i];
        manager->m_layers[layer] = new Task(manager->m_layers[3]);
        manager->m_layers[layer]->m_flags |= 0x100;
        manager->m_layers[layer]->m_name = s_layerNames[layer];
    }
}

} // extern "C"
