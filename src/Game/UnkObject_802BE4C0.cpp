/* The loading screen's CSD project (placeholder class name; see the header). */
#include "Game/UnkObject_802BE4C0.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_80051A94.h"
#include <cstdio>

UnkObject_802BE4C0::UnkObject_802BE4C0() {
    field_0x4 = 0.0f;
#if !defined(VERSION_GUPE8P)
    m_project = NULL;
#endif
}

bool UnkObject_802BE4C0::fn_802BE410() {
#if !defined(VERSION_GUPE8P)
    /* The original expands fn_802BE810's body here (Japan 0x802BE880): the project is deleted
     * and m_loaded cleared in place. */
    if (m_project != NULL) {
        fn_802BE810();
    }
#endif
    char path[32];
    const UnkLanguage language = lbl_8057D6A0.field_0x58.language;
    std::sprintf(path, "%s%s", "csdFiles/Loading", lbl_8051D528[language]);
#if defined(VERSION_GUPE8P)
    m_loaded = m_project.LoadFile(TCsdSystem::Instance()->fn_800423B8(path, 0)) != 0;
    if (m_loaded) {
        m_project.fn_8036D598(NULL);
    }
    return m_loaded;
#else
    m_project = new Chao::CSD::CProject;
    if (m_project != NULL) {
        m_loaded = m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8(path, 0)) != 0;
        if (m_loaded) {
            m_project->fn_8036D598(NULL);
        }
        return m_loaded;
    }
    return false;
#endif
}

#if !defined(VERSION_GUPE8P)
void UnkObject_802BE4C0::fn_802BE810() {
    if (m_project != NULL) {
        delete m_project;
        m_project = NULL;
    }
    m_loaded = false;
}
#endif

bool UnkObject_802BE4C0::fn_802BE374() {
    if (m_loaded) {
        float seconds = 0.000001f * static_cast<u64>(fn_80051A94());
#if defined(VERSION_GUPE8P)
        m_project.Update(1.0f / lbl_8057D6A0.field_0x50);
        m_project.Draw();
#else
        m_project->Update(1.0f / lbl_8057D6A0.field_0x50);
        m_project->Draw();
#endif
        field_0x4 = seconds;
    }
    return m_loaded;
}
