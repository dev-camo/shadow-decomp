/* The loading screen's CSD project (class, member, method and file names inferred; see the
 * header). */
#include "Game/Advertise/LoadingCsdProject.h"
#include "Game/GameState/GameState.h"
#include "Game/System/RsFramework.h"
#include "Game/System/CsdSystem.h"
#include <cstdio>

LoadingCsdProject::LoadingCsdProject() {
    m_lastDrawTime = 0.0f;
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    m_project = NULL;
#endif
}

bool LoadingCsdProject::Load() {
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    if (m_project) {
        Unload();
    }
#endif
    char path[32];
    const Language language = g_gameState.languageSettings.language;
    std::sprintf(path, "%s%s", "csdFiles/Loading", g_languageSuffixes[language]);
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
    m_loaded = m_project.LoadFile(TCsdSystem::Instance()->GetProjectFileName(path, false)) != 0;
    if (m_loaded) {
        m_project.CreateScenes(NULL);
    }
    return m_loaded;
#else
    m_project = new Chao::CSD::CProject;
    if (m_project) {
        m_loaded =
            m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName(path, false)) != 0;
        if (m_loaded) {
            m_project->CreateScenes(NULL);
        }
        return m_loaded;
    }
    return false;
#endif
}

#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
void LoadingCsdProject::Unload() {
    if (m_project) {
        delete m_project;
        m_project = NULL;
    }
    m_loaded = false;
}
#endif

bool LoadingCsdProject::UpdateAndDraw() {
    if (m_loaded) {
        float seconds = 0.000001f * static_cast<u64>(RsMicroTimer());
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
        m_project.Update(1.0f / g_gameState.refreshRate);
        m_project.Draw();
#else
        m_project->Update(1.0f / g_gameState.refreshRate);
        m_project->Draw();
#endif
        m_lastDrawTime = seconds;
    }
    return m_loaded;
}
