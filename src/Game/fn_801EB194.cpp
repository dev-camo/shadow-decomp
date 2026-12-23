#include "Game/UnkTaskManager_8001C4F8.h"
#include "Game/Task.h"
#include <dolphin/types.h>

/* Layer names and creation order tables for UnkTaskManager_8001C4F8 (USA .data 0x8053DC18,
 * 0x8053DC64 and 0x8053DC7C; names inferred from the string literals and loops). */
static const char *s_layerNames[19] = {
    "System",     "Audio",       "Debug",      "Scene",     "PostSystem", "Render",  "Manager",
    "Controller", "Command",     "CharaColli", "Landscape", "Gadget",     "Vehicle", "Player",
    "Enemy",      "PostManager", "Particle",   "Editor",    "Camera",
};

static s32 s_rootLayers[6] = {0, 1, 2, 3, 4, 5};
static s32 s_sceneLayers[13] = {6, 7, 8, 9, 10, 11, 12, 14, 13, 15, 16, 17, 18};

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

UnkTaskManager_8001C4F8::UnkTaskManager_8001C4F8() {
    m_root = new Task(0);
    CreateRootLayers();
    CreateSceneLayers();
}

UnkTaskManager_8001C4F8::~UnkTaskManager_8001C4F8() {
    delete m_root;
    m_root = 0;
    for (int i = 0; i < 19; i++) {
        m_layers[i] = 0;
    }
}

void UnkTaskManager_8001C4F8::Update(float dt) {
    if (m_root != 0) {
        fn_8004EC68(m_root, dt);
    }
}

void UnkTaskManager_8001C4F8::Pause() {
    lbl_805EE1DC = 1;
}

void UnkTaskManager_8001C4F8::Resume() {
    lbl_805EE1DC = 0;
}

void UnkTaskManager_8001C4F8::ResetScene() {
    fn_8004EE88(m_layers[3]);
    fn_8004EC68(m_layers[3], 0.0f);
    CreateSceneLayers();
}

Task *UnkTaskManager_8001C4F8::GetLayer(int index) {
    return m_layers[index];
}

void UnkTaskManager_8001C4F8::fn_801EB2C4() {
    fn_8004EE88(m_layers[11]);
    fn_8004EE88(m_layers[12]);
    fn_8004EE88(m_layers[14]);
}

/* Dereferences each allocated task without a null check. */
void UnkTaskManager_8001C4F8::CreateRootLayers() {
    for (int i = 0; i < 6; i++) {
        s32 layer = s_rootLayers[i];
        m_layers[layer] = new Task(m_root);
        m_layers[layer]->SetUpdateWhilePaused();
        m_layers[layer]->m_name = s_layerNames[layer];
    }
}

/* Dereferences each allocated task without a null check. */
void UnkTaskManager_8001C4F8::CreateSceneLayers() {
    for (int i = 0; i < 13; i++) {
        s32 layer = s_sceneLayers[i];
        m_layers[layer] = new Task(m_layers[3]);
        m_layers[layer]->SetUpdateWhilePaused();
        m_layers[layer]->m_name = s_layerNames[layer];
    }
}
