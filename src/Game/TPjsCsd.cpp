/* TPjsCsd and TPjsSceneTour (class names from RTTI; file name inferred from the primary class),
 * with a list of named scene tours (UnkSceneTourList_8003CEF8, placeholder name). Definitions are
 * in reverse address order for MWCC's -inline deferred emission.
 *
 * Residual (NonMatching, USA (GUPE8P) 0x8003C79C-0x80042164): 244 of the file's 255 functions
 * compile to the game's instructions and relocations. The others:
 * - fn_8003CEF8 differs only in register choice (the new-expression flag, the comparison result
 *   and the tour pointer: r23/r24 swapped).
 * - RCPtr<CScene>::Assign(CScene *) (0x8003DD94), RCPtr<CTexList>::Assign (0x8003EDA0) and the two
 *   RCPtr<unsigned char> Assign copies (0x8003F4BC, 0x8003F6F8) differ in one word, the line
 *   number that RCObject's operator new passes (156 in csdRCObject.h, 410 and 428 in the game).
 * - The RCPtr<CNode> copy constructor, Assign, RCObject destructor and destructor
 *   (0x8003DFB0-0x8003E388) are not emitted: nothing in this file uses RCPtr<CNode>, so the
 *   function that did is missing.
 * - basic_string::replace (0x80041F48) loads the length before the second max_size call in the
 *   game, and calls char_traits<char>::assign(char *, size_t, char) (0x80042138) where this
 *   source expands it.
 * From 0x80040088 on, the template and library copies are also emitted in a different order. */

#include "Game/TPjsCsd.h"

#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TCsdSystem.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkFileManager_800371D8.h"
#include <cstring>

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;

u8 lbl_805E3780 = 1;

/* --- TPjsCsd --- */

TPjsCsd::TPjsCsd() {
    m_project = NULL;
}

TPjsCsd::~TPjsCsd() {
    fn_8003E490();
}

bool TPjsCsd::fn_8003FE2C() {
    if (m_project != NULL) {
        m_project->fn_8036DAD4();
        RCPtr<CScene> scene(fn_8003FAC4());
        if (scene == lbl_805EE118) {
            field_0x50 = false;
            return false;
        }
        if (scene->GetLastFrame() >= scene->GetMotionEnd()) {
            if (field_0x0 != NULL) {
                fn_8003FB10();
                field_0x50 = true;
            } else {
                field_0x50 = false;
            }
        } else {
            field_0x50 = true;
        }
        return true;
    }
    return false;
}

void TPjsCsd::fn_8003FDF4() {
    if (lbl_805E3780 && m_project != NULL) {
        m_project->Draw();
    }
}

bool TPjsCsd::fn_8003FB10() {
    if (field_0x0 == NULL) {
        return false;
    }
    RCPtr<CScene> scene(fn_8003FAC4());
    UnkMotionRequest_8003E388 *request = field_0x0;
    if (request->index >= 0) {
        if (scene != lbl_805EE118) {
            scene->SetMotion(request->index);
        } else {
            scene = m_project->CreateScene(m_sceneName, request->index, NULL);
        }
    } else {
        if (scene != lbl_805EE118) {
            scene->SetMotion(request->name);
        } else {
            scene = m_project->fn_8036D7D4(m_sceneName, request->name, NULL);
        }
    }
    if (scene != lbl_805EE118) {
        if (field_0x0->flag) {
            if (scene->fn_803659D4() != Chao::CSD::MOTION_END_PAUSE) {
                scene->fn_803659DC(Chao::CSD::MOTION_END_PAUSE);
            }
        } else {
            if (scene->fn_803659D4() != Chao::CSD::MOTION_END_WRAP) {
                scene->fn_803659DC(Chao::CSD::MOTION_END_WRAP);
            }
        }
        scene->SetFrame(0.0f);
        scene->Resume();
        if (field_0x0 != NULL) {
            UnkMotionRequest_8003E388 *next = field_0x0->next;
            fn_80049B34(field_0x0);
            field_0x0 = next;
        }
    }
    return true;
}

RCPtr<CScene> TPjsCsd::fn_8003FAC4() const {
    if (m_project != NULL) {
        return m_project->GetScene(m_sceneName);
    }
    return lbl_805EE118;
}

bool TPjsCsd::fn_8003FA08(const char *name) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->LoadFile(fn_800423B8(fn_8003F8D4(), name, 0)) == 0) {
        fn_8003E490();
        return false;
    }
    field_0x50 = false;
    field_0x0 = NULL;
    return true;
}

bool TPjsCsd::fn_8003F938(const char *name, const char *textures) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->LoadFile(fn_800423B8(fn_8003F8D4(), name, 0)) == 0) {
        fn_8003E490();
        return false;
    }
    /* Matching workaround: as in TGiPause, two statements stand for a call of a static member
     * function through the object (fn_8003F8D4()->fn_800422A8(...), inferred). */
    fn_8003F8D4();
    fn_800422A8(m_project, textures);
    field_0x50 = false;
    field_0x0 = NULL;
    return true;
}

/* --- TCsdSystem --- */

/* Matching workaround: dont_inline keeps the calls in fn_8003F938 and fn_8003FA08, which the
 * unit's automatic inlining (see configure.py) would otherwise expand; the game calls this
 * function there. Revisit with the unit's inlining flags. */
#pragma dont_inline on
TCsdSystem *fn_8003F8D4(void) {
    static TCsdSystem *s_instance;
    if (s_instance == NULL) {
        static TCsdSystem s_system;
        s_instance = &s_system;
    }
    return s_instance;
}
#pragma dont_inline reset

/* --- TPjsCsd --- */

bool TPjsCsd::fn_8003E750(const void *data, u32 size) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->Load(static_cast<const u32 *>(data), size, NULL) == 0) {
        fn_8003E490();
        return false;
    }
    field_0x50 = false;
    field_0x0 = NULL;
    return true;
}

void TPjsCsd::fn_8003E490() {
    if (m_project == NULL) {
        return;
    }
    while (field_0x0 != NULL) {
        UnkMotionRequest_8003E388 *next = field_0x0->next;
        fn_80049B34(field_0x0);
        field_0x0 = next;
    }
    m_texList = lbl_805EE110;
    delete m_project;
    m_project = NULL;
}

void TPjsCsd::fn_8003E414(s32 index, bool flag) {
    UnkMotionRequest_8003E388 *request =
        static_cast<UnkMotionRequest_8003E388 *>(fn_80049B90(sizeof(UnkMotionRequest_8003E388), 2));
    request->next = NULL;
    request->index = index;
    request->flag = flag;
    request->name[0] = '\0';
    UnkMotionRequest_8003E388 *last = field_0x0;
    if (last == NULL) {
        field_0x0 = request;
        return;
    }
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = request;
}

void TPjsCsd::fn_8003E388(const char *motion, bool flag) {
    UnkMotionRequest_8003E388 *request =
        static_cast<UnkMotionRequest_8003E388 *>(fn_80049B90(sizeof(UnkMotionRequest_8003E388), 2));
    request->next = NULL;
    request->index = -1;
    request->flag = flag;
    strcpy(request->name, motion);
    UnkMotionRequest_8003E388 *last = field_0x0;
    if (last == NULL) {
        field_0x0 = request;
        return;
    }
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = request;
}

/* --- TPjsSceneTour --- */

TPjsSceneTour::TPjsSceneTour() {}

TPjsSceneTour::TPjsSceneTour(const RCPtr<CScene> &scene) : field_0xC(scene) {
    field_0x10 = true;
}

bool TPjsSceneTour::fn_8003DBB0() {
    if (m_queue.empty() && fn_8003D7D8()) {
        return true;
    }
    return false;
}

void TPjsSceneTour::fn_8003DA58(const char *motion, int mode) {
    UnkMotionRequest_8003DA58 request;
    request.motion = motion;
    request.mode = mode;
    m_queue.push_back(request);
}

void TPjsSceneTour::fn_8003D9B0() {
    m_queue.clear();
    field_0xC->SetFrame(field_0xC->GetMotionEnd());
    field_0xC->Pause();
    field_0x10 = true;
}

bool TPjsSceneTour::fn_8003D914(bool updateWhenIdle) {
    if (fn_8003D7D8()) {
        if (m_queue.empty()) {
            if (updateWhenIdle) {
                field_0xC->fn_80366F9C();
            }
            return false;
        }
        fn_8003D870();
    }
    field_0xC->fn_80366F9C();
    return true;
}

bool TPjsSceneTour::fn_8003D870() {
    if (m_queue.empty()) {
        return false;
    }
    std::vector<UnkMotionRequest_8003DA58>::iterator request = m_queue.begin();
    fn_8003D6E8(request->motion.c_str(), request->mode);
    m_queue.erase(request);
    return true;
}

bool TPjsSceneTour::fn_8003D7D8() {
    if (field_0x10) {
        return true;
    }
    return field_0xC->GetLastFrame() >= field_0xC->GetMotionEnd() - 0.001f;
}

void TPjsSceneTour::fn_8003D6E8(const char *motion, int mode) {
    field_0xC->SetMotion(motion);
    field_0xC->SetFrame(0.0f);
    field_0xC->Resume();
    switch (mode) {
    case 1:
        field_0xC->fn_803659DC(Chao::CSD::MOTION_END_PAUSE);
        field_0x10 = false;
        break;
    case 2:
        field_0xC->fn_803659DC(Chao::CSD::MOTION_END_WRAP);
        field_0x10 = false;
        break;
    }
}

/* --- UnkSceneTourList_8003CEF8 --- */

UnkSceneTourList_8003CEF8::UnkSceneTourList_8003CEF8() {
    fn_8003D514();
}

UnkSceneTourList_8003CEF8::~UnkSceneTourList_8003CEF8() {
    fn_8003D4D4();
}

void UnkSceneTourList_8003CEF8::fn_8003D514() {
    m_entries.clear();
}

void UnkSceneTourList_8003CEF8::fn_8003D4D4() {
    m_entries.clear();
}

bool UnkSceneTourList_8003CEF8::fn_8003D080(TPjsSceneTour *tour, const char *name) {
    if (tour == 0) {
        return false;
    }
    UnkSceneTourEntry_8003D080 entry;
    entry.tour = boost::shared_ptr<TPjsSceneTour>(tour);
    entry.name = name;
    entry.enabled = false;
    m_entries.push_back(entry);
    return true;
}

bool UnkSceneTourList_8003CEF8::fn_8003CEF8(const RCPtr<CSceneList> &scenes,
                                            const char *const *names, int count) {
    if (scenes == lbl_805EE114) {
        return false;
    }
    int i;
    bool result = true;
    for (i = 0; i < count; ++i) {
        TPjsSceneTour *tour = new TPjsSceneTour(scenes->fn_8036F470(names[i]));
        if (tour->fn_8003CBEC() != lbl_805EE118) {
            result &= fn_8003D080(tour, names[i]);
        } else {
            result = false;
        }
    }
    return result;
}

TPjsSceneTour *UnkSceneTourList_8003CEF8::fn_8003CEAC(const char *name) {
    std::vector<UnkSceneTourEntry_8003D080>::iterator entry = fn_8003C79C(name);
    if (entry != m_entries.end()) {
        return entry->tour.get();
    }
    return 0;
}

void UnkSceneTourList_8003CEF8::fn_8003CE5C() {
    for (std::vector<UnkSceneTourEntry_8003D080>::iterator entry = m_entries.begin();
         entry != m_entries.end(); ++entry) {
        entry->tour->fn_8003D9B0();
    }
}

bool UnkSceneTourList_8003CEF8::fn_8003CDF4() {
    int running = 0;
    for (std::vector<UnkSceneTourEntry_8003D080>::iterator entry = m_entries.begin();
         entry != m_entries.end(); ++entry) {
        running += entry->tour->fn_8003D914(true);
    }
    return running != 0;
}

RCPtr<CScene> TPjsSceneTour::fn_8003CBEC() {
    return field_0xC;
}

bool UnkSceneTourList_8003CEF8::fn_8003C92C(const RCPtr<CTexList> &textures) {
    for (std::vector<UnkSceneTourEntry_8003D080>::iterator entry = m_entries.begin();
         entry != m_entries.end(); ++entry) {
        if (entry->enabled) {
            entry->tour->fn_8003CBEC()->fn_803667A4(textures);
        }
    }
    return true;
}

bool UnkSceneTourList_8003CEF8::fn_8003C8D8(const char *name, bool enabled) {
    std::vector<UnkSceneTourEntry_8003D080>::iterator entry = fn_8003C79C(name);
    if (entry != m_entries.end()) {
        entry->enabled = enabled;
        return true;
    }
    return false;
}

std::vector<UnkSceneTourEntry_8003D080>::iterator
UnkSceneTourList_8003CEF8::fn_8003C79C(const char *name) {
    std::vector<UnkSceneTourEntry_8003D080>::iterator entry;
    for (entry = m_entries.begin(); entry != m_entries.end(); ++entry) {
        if (entry->name == name) {
            return entry;
        }
    }
    return entry;
}
