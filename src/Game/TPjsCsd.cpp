/* TPjsCsd and TPjsSceneTour (class names from RTTI; file name inferred from the primary class),
 * with a list of named scene tours (TPjsSceneTourList). Definitions are in reverse address order
 * for MWCC's -inline deferred emission.
 *
 * The original file also held functions that the linker stripped from the game. GC/2.7 places its
 * copy of an inline function behind the first function that uses it, so the copies that no
 * remaining function explains show where the stripped ones stood and what they used. The functions
 * named TPjsCsd_Stripped... and TPjsSceneTourList::Remove stand in for them; the bodies,
 * names and signatures are inferred, not the original's, and the linker strips them again.
 * ClearMotions is a stripped function, too, but the E3 2005 prototype has it (see TPjsCsd.h).
 * Addresses are those of the USA release (GUPE8P). */

/* First: GC/2.7 emits the members of class templates that are not inline in the order in which the
 * templates are declared, and the original has those of <string> and <vector>, which this header
 * includes, before those of <list> and of the CSD library. */
#include "Game/TPjsSceneTour.h"

#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TCsdSystem.h"
#include "Game/TPjsCsd.h"
#include "Game/AllocateMemory.h"
#include <cstring>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;

bool g_isCsdDrawEnabled = true;

/* --- TPjsCsd --- */

TPjsCsd::TPjsCsd() {
    m_project = NULL;
}

TPjsCsd::~TPjsCsd() {
    Unload();
}

bool TPjsCsd::Update() {
    if (m_project != NULL) {
        m_project->Update();
        RCPtr<CScene> scene(GetScene());
        if (scene == g_nullScene) {
            m_isPlaying = false;
            return false;
        }
        if (scene->GetLastFrame() >= scene->GetMotionEnd()) {
            if (m_firstMotion != NULL) {
                StartNextMotion();
                m_isPlaying = true;
            } else {
                m_isPlaying = false;
            }
        } else {
            m_isPlaying = true;
        }
        return true;
    }
    return false;
}

void TPjsCsd::Draw() {
    if (g_isCsdDrawEnabled && m_project != NULL) {
        m_project->Draw();
    }
}

bool TPjsCsd::StartNextMotion() {
    if (m_firstMotion == NULL) {
        return false;
    }
    RCPtr<CScene> scene(GetScene());
    MotionRequest *request = m_firstMotion;
    if (request->index >= 0) {
        if (scene != g_nullScene) {
            scene->SetMotion(request->index);
        } else {
            scene = m_project->CreateScene(m_sceneName, request->index, NULL);
        }
    } else {
        if (scene != g_nullScene) {
            scene->SetMotion(request->name);
        } else {
            scene = m_project->CreateScene(m_sceneName, request->name, NULL);
        }
    }
    if (scene != g_nullScene) {
        if (m_firstMotion->isOnce) {
            if (scene->GetEndRepeatType() != Chao::CSD::MOTION_REPEAT_ONCE) {
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            }
        } else {
            if (scene->GetEndRepeatType() != Chao::CSD::MOTION_REPEAT_LOOP) {
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
            }
        }
        scene->SetFrame(0.0f);
        scene->Resume();
        if (m_firstMotion != NULL) {
            MotionRequest *next = m_firstMotion->next;
            FreeMemory(m_firstMotion);
            m_firstMotion = next;
        }
    }
    return true;
}

RCPtr<CScene> TPjsCsd::GetScene() const {
    if (m_project != NULL) {
        return m_project->GetScene(m_sceneName);
    }
    return g_nullScene;
}

bool TPjsCsd::LoadFile(const char *name) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName(name, false)) == 0) {
        Unload();
        return false;
    }
    m_isPlaying = false;
    m_firstMotion = NULL;
    return true;
}

bool TPjsCsd::LoadFile(const char *name, const char *textures) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName(name, false)) == 0) {
        Unload();
        return false;
    }
    TCsdSystem::Instance()->LoadTexDictionary(m_project, textures);
    m_isPlaying = false;
    m_firstMotion = NULL;
    return true;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copy of
 * TCsdSystem's Instance (0x8003F8D4) stands between Load and the first LoadFile, so a function
 * defined here called it first. The two LoadFile functions load a project by name with and without
 * textures, but only the form without them, Load, is in the game for loading from memory. Revisit
 * if the real body is found. */
static bool TPjsCsd_StrippedLoad(TPjsCsd *csd, void *data, u32 size, const char *textures) {
    if (!csd->Load(data, size)) {
        return false;
    }
    TCsdSystem::Instance()->LoadTexDictionary(csd->m_project, textures);
    return true;
}

bool TPjsCsd::Load(void *data, u32 size) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->Load(data, size, NULL) == 0) {
        Unload();
        return false;
    }
    m_isPlaying = false;
    m_firstMotion = NULL;
    return true;
}

void TPjsCsd::Unload() {
    if (m_project == NULL) {
        return;
    }
    while (m_firstMotion != NULL) {
        MotionRequest *next = m_firstMotion->next;
        FreeMemory(m_firstMotion);
        m_firstMotion = next;
    }
    m_texList = g_nullTexList;
    delete m_project;
    m_project = NULL;
}

void TPjsCsd::AddMotionByIndex(s32 index, bool isOnce) {
    MotionRequest *request =
        static_cast<MotionRequest *>(AllocateMemory(sizeof(MotionRequest), HEAP_ETC));
    request->next = NULL;
    request->index = index;
    request->isOnce = isOnce;
    request->name[0] = '\0';
    MotionRequest *last = m_firstMotion;
    if (last == NULL) {
        m_firstMotion = request;
        return;
    }
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = request;
}

void TPjsCsd::AddMotion(const char *motion, bool isOnce) {
    MotionRequest *request =
        static_cast<MotionRequest *>(AllocateMemory(sizeof(MotionRequest), HEAP_ETC));
    request->next = NULL;
    request->index = -1;
    request->isOnce = isOnce;
    strcpy(request->name, motion);
    MotionRequest *last = m_firstMotion;
    if (last == NULL) {
        m_firstMotion = request;
        return;
    }
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = request;
}

/* The loop tests a bool in both builds. StartNextMotion ends with the same removal, so it was
 * probably a function of its own, which the compiler expanded in both places. */
void TPjsCsd::ClearMotions() {
    bool removed;
    do {
        if (m_firstMotion != NULL) {
            MotionRequest *next = m_firstMotion->next;
            FreeMemory(m_firstMotion);
            m_firstMotion = next;
            removed = true;
        } else {
            removed = false;
        }
    } while (removed);
}

/* Matching workaround: stand-in for a stripped function (see the file comment). No remaining
 * function of this file uses the copies of RCPtr<CNode>'s copy constructor and destructor and of
 * what they call (0x8003DFB0-0x8003E388). The E3 2005 prototype (G9SJ8P) has the two destructors
 * among them here, too (0x80054F70 and 0x80054FCC). Revisit if the real body is found. */
static RCPtr<CNode> TPjsCsd_StrippedGetNode(const TPjsCsd *csd, const char *name) {
    RCPtr<CNode> node(csd->GetScene()->GetNode(name));

    return node;
}

/* --- TPjsSceneTour --- */

TPjsSceneTour::TPjsSceneTour() {}

TPjsSceneTour::TPjsSceneTour(RCPtr<CScene> scene) : m_scene(scene) {
    m_isStopped = true;
}

bool TPjsSceneTour::IsFinished() {
    if (m_queue.empty() && IsMotionFinished()) {
        return true;
    }
    return false;
}

void TPjsSceneTour::AddMotion(const char *motion, Repeat repeat) {
    MotionRequest request;
    request.motion = motion;
    request.repeat = repeat;
    m_queue.push_back(request);
}

void TPjsSceneTour::Stop() {
    m_queue.clear();
    m_scene->SetFrame(m_scene->GetMotionEnd());
    m_scene->Pause();
    m_isStopped = true;
}

bool TPjsSceneTour::Update(bool updateWhenIdle) {
    if (IsMotionFinished()) {
        if (m_queue.empty()) {
            if (updateWhenIdle) {
                m_scene->Update();
            }
            return false;
        }
        StartNextMotion();
    }
    m_scene->Update();
    return true;
}

bool TPjsSceneTour::StartNextMotion() {
    if (m_queue.empty()) {
        return false;
    }
    std::vector<MotionRequest>::iterator request = m_queue.begin();
    StartMotion(request->motion.c_str(), request->repeat);
    m_queue.erase(request);
    return true;
}

bool TPjsSceneTour::IsMotionFinished() {
    if (m_isStopped) {
        return true;
    }
    return m_scene->GetLastFrame() >= m_scene->GetMotionEnd() - 0.001f;
}

void TPjsSceneTour::StartMotion(const char *motion, Repeat repeat) {
    m_scene->SetMotion(motion);
    m_scene->SetFrame(0.0f);
    m_scene->Resume();
    switch (repeat) {
    case REPEAT_ONCE:
        m_scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        m_isStopped = false;
        break;
    case REPEAT_LOOP:
        m_scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
        m_isStopped = false;
        break;
    }
}

/* --- TPjsSceneTourList --- */

TPjsSceneTourList::TPjsSceneTourList() {
    Initialize();
}

TPjsSceneTourList::~TPjsSceneTourList() {
    Finalize();
}

void TPjsSceneTourList::Initialize() {
    m_entries.clear();
}

void TPjsSceneTourList::Finalize() {
    m_entries.clear();
}

bool TPjsSceneTourList::Add(TPjsSceneTour *tour, const char *name) {
    if (tour == 0) {
        return false;
    }
    Entry entry;
    entry.tour = boost::shared_ptr<TPjsSceneTour>(tour);
    entry.name = name;
    entry.isVisible = false;
    m_entries.push_back(entry);
    return true;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies that an
 * erase from m_entries uses first (0x800409C0-0x80040A34) stand before the vector's insert, and no
 * remaining function erases a tour. Revisit if the real body is found. */
bool TPjsSceneTourList::Remove(const char *name) {
    std::vector<Entry>::iterator entry = Find(name);

    if (entry == m_entries.end()) {
        return false;
    }
    m_entries.erase(entry);
    return true;
}

bool TPjsSceneTourList::AddScenes(RCPtr<CSceneList> scenes, const char *const *names, int count) {
    if (scenes == g_nullSceneList) {
        return false;
    }
    int i;
    bool result = true;
    for (i = 0; i < count; ++i) {
        TPjsSceneTour *tour = new TPjsSceneTour(scenes->GetScene(names[i]));
        if (tour->GetScene() != g_nullScene) {
            result &= Add(tour, names[i]);
        } else {
            result = false;
        }
    }
    return result;
}

TPjsSceneTour *TPjsSceneTourList::GetTour(const char *name) {
    std::vector<Entry>::iterator entry = Find(name);
    if (entry != m_entries.end()) {
        return entry->tour.get();
    }
    return 0;
}

void TPjsSceneTourList::Stop() {
    for (std::vector<Entry>::iterator entry = m_entries.begin(); entry != m_entries.end();
         ++entry) {
        entry->tour->Stop();
    }
}

bool TPjsSceneTourList::Update() {
    int running = 0;
    for (std::vector<Entry>::iterator entry = m_entries.begin(); entry != m_entries.end();
         ++entry) {
        running += entry->tour->Update(true);
    }
    return running != 0;
}

RCPtr<CScene> TPjsSceneTour::GetScene() {
    return m_scene;
}

bool TPjsSceneTourList::Draw(const RCPtr<CTexList> &textures) {
    for (std::vector<Entry>::iterator entry = m_entries.begin(); entry != m_entries.end();
         ++entry) {
        if (entry->isVisible) {
            entry->tour->GetScene()->Draw(textures);
        }
    }
    return true;
}

bool TPjsSceneTourList::SetVisible(const char *name, bool isVisible) {
    std::vector<Entry>::iterator entry = Find(name);
    if (entry != m_entries.end()) {
        entry->isVisible = isVisible;
        return true;
    }
    return false;
}

std::vector<TPjsSceneTourList::Entry>::iterator TPjsSceneTourList::Find(const char *name) {
    std::vector<Entry>::iterator entry;
    for (entry = m_entries.begin(); entry != m_entries.end(); ++entry) {
        if (entry->name == name) {
            return entry;
        }
    }
    return entry;
}
