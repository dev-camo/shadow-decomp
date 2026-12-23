/* TPjsCsd and TPjsSceneTour (class names from RTTI; file name inferred from the primary class),
 * with a list of named scene tours (UnkSceneTourList_8003CEF8, placeholder name). Definitions are
 * in reverse address order for MWCC's -inline deferred emission.
 *
 * The original file also held functions that the linker stripped from the game. GC/2.7 places its
 * copy of an inline function behind the first function that uses it, so the copies that no
 * remaining function explains show where the stripped ones stood and what they used. The functions
 * named TPjsCsd_Stripped... and UnkSceneTourList_8003CEF8::Remove stand in for them; the bodies,
 * names and signatures are inferred, not the original's, and the linker strips them again.
 * ClearMotions is a stripped function, too, but the E3 2005 prototype has it (see TPjsCsd.h).
 * Addresses are those of the USA release (GUPE8P).
 *
 * Residual (NonMatching): 251 of the 255 functions match, and all stand in the original order.
 * RCPtr<CScene>::Assign(CScene *) (0x8003DD94), RCPtr<CTexList>::Assign (0x8003EDA0) and the two
 * RCPtr<unsigned char> Assign copies (0x8003F4BC, 0x8003F6F8) differ in one word, the line number
 * that their allocation passes (410 and 428 of csdRCObject.h in the game). */

/* First: GC/2.7 emits the members of class templates that are not inline in the order in which the
 * templates are declared, and the original has those of <string> and <vector>, which this header
 * includes, before those of <list> and of the CSD library. */
#include "Game/TPjsSceneTour.h"

#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TCsdSystem.h"
#include "Game/TPjsCsd.h"
#include "Game/UnkFileManager_800371D8.h"
#include <cstring>

using Chao::CSD::CNode;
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
    if (m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8(name, 0)) == 0) {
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
    if (m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8(name, 0)) == 0) {
        fn_8003E490();
        return false;
    }
    TCsdSystem::Instance()->fn_800422A8(m_project, textures);
    field_0x50 = false;
    field_0x0 = NULL;
    return true;
}

/* Matching workaround: stand-in for a stripped function (see the file comment). The copy of
 * TCsdSystem's Instance (0x8003F8D4) stands between fn_8003E750 and fn_8003F938, so a function
 * defined here called it first. fn_8003FA08 and fn_8003F938 load a project by name without and with
 * textures, and only the first of the two forms of loading from memory, fn_8003E750, is in the
 * game. Revisit if the real body is found. */
static bool TPjsCsd_StrippedLoad(TPjsCsd *csd, void *data, u32 size, const char *textures) {
    if (!csd->fn_8003E750(data, size)) {
        return false;
    }
    TCsdSystem::Instance()->fn_800422A8(csd->m_project, textures);
    return true;
}

bool TPjsCsd::fn_8003E750(void *data, u32 size) {
    if (m_project != NULL) {
        return false;
    }
    m_project = new CProject();
    if (m_project->Load(data, size, NULL) == 0) {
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

/* The loop tests a bool in both builds. fn_8003FB10 ends with the same removal, so it was probably
 * a function of its own, which the compiler expanded in both places. */
void TPjsCsd::ClearMotions() {
    bool removed;
    do {
        if (field_0x0 != NULL) {
            UnkMotionRequest_8003E388 *next = field_0x0->next;
            fn_80049B34(field_0x0);
            field_0x0 = next;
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
    RCPtr<CNode> node(csd->fn_8003FAC4()->fn_803666B4(name));

    return node;
}

/* --- TPjsSceneTour --- */

TPjsSceneTour::TPjsSceneTour() {}

TPjsSceneTour::TPjsSceneTour(RCPtr<CScene> scene) : field_0xC(scene) {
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
        field_0xC->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        field_0x10 = false;
        break;
    case 2:
        field_0xC->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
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

/* Matching workaround: stand-in for a stripped function (see the file comment). The copies that an
 * erase from m_entries uses first (0x800409C0-0x80040A34) stand before the vector's insert, and no
 * remaining function erases a tour. Revisit if the real body is found. */
bool UnkSceneTourList_8003CEF8::Remove(const char *name) {
    std::vector<UnkSceneTourEntry_8003D080>::iterator entry = fn_8003C79C(name);

    if (entry == m_entries.end()) {
        return false;
    }
    m_entries.erase(entry);
    return true;
}

bool UnkSceneTourList_8003CEF8::fn_8003CEF8(RCPtr<CSceneList> scenes, const char *const *names,
                                            int count) {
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
