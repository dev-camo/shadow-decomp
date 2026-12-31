/* TGiPause (class name from RTTI): the task that shows the pause screen of the in-game display, two
 * CSD projects with a texture dictionary and the folder objects that work on them, drawn through a
 * draw layer. File name inferred from the class; folderPause, folderStoryRoute and
 * folderTargetWindow are defined in files of their own. Method, member and nested type names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GameInfo/TGiPause.h"
#include "Game/GameInfo/TGameInfomation.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/System/RsFramework.h"
#include "Game/GameState/GameState.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Stage/StageInfoTable.h"
/* Matching workaround: this file appears to supply the singleton's cached pointer
 * (USA (GUPE8P) 0x805EE624), just after the last one-byte local. Including the class here
 * emits the pointer without the accessor. The next file would place it four bytes later.
 * Revisit if the original header or the file that owns this pointer is identified. */
#include "Game/Common/UnkObject_801E68A4.h"
#include "Game/Common/TPauseManager.h"
#include "Game/GameInfo/folderPause.h"
#include "Game/GameInfo/folderStoryRoute.h"
#include "Game/GameInfo/folderTargetWindow.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rwcore.h"
#include <cstdio>

TGiPause::TGiPause(Task *parent) : Task(parent) {
    m_name = "TGiPause";
    SetUpdateWhilePaused();
    m_texDict = 0;

    if (LoadProjects()) {
        m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
        m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&TGiPause::OnDraw, this, _1));
        m_pause = boost::shared_ptr<folderPause>(new folderPause(&m_projects.pause));
        m_storyRoute = boost::shared_ptr<folderStoryRoute>(new folderStoryRoute(&m_projects.pause));
        m_targetWindow =
            boost::shared_ptr<folderTargetWindow>(new folderTargetWindow(&m_projects.targetWindow));
    }
}

TGiPause::~TGiPause() {
    if (m_texDict) {
        RwTexDictionaryDestroy(m_texDict);
        m_texDict = 0;
    }
}

/* Without loaded projects the task finishes. Otherwise it updates the three folders and, when the
 * pause manager exists, turns its pad input off (m_isInputEnabled) when the folderPause or the
 * folderStoryRoute update returned true, otherwise on. */
void TGiPause::Update(float dt) {
    if (m_projects.loaded) {
        int count = m_pause->Update();

        count += m_storyRoute->Update();
        m_targetWindow->Update();

        if (TPauseManager::Instance()) {
            if (count != 0) {
                TPauseManager::Instance()->m_isInputEnabled = false;
            } else {
                TPauseManager::Instance()->m_isInputEnabled = true;
            }
        }
    } else {
        Finish();
    }
}

/* The project is "CsdFiles/pause/pauseBoss" when g_gameState.currentStage.isBoss or
 * g_gameState.sequence.isHardMode is set, or in a stage of the last story or for two players;
 * otherwise it is "CsdFiles/pause/pause". */
const char *TGiPause::GetPauseProjectPath() {
    static char path[32];

    if (g_gameState.currentStage.isBoss || g_gameState.sequence.isHardMode ||
        (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY) ||
        (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_TWO_PLAYER)) {
        sprintf(path, "CsdFiles/pause/pauseBoss");
    } else {
        sprintf(path, "CsdFiles/pause/pause");
    }

    return TCsdSystem::Instance()->GetProjectFileName(path, false);
}

/* The texture dictionary is "CsdFiles/pause/pauseBoss" under the same conditions as the project
 * (GetPauseProjectPath), otherwise "CsdFiles/pause/pause" followed by the stage's number in four
 * digits, with the language suffix and ".txd" that GetLocalizedTxdFileName adds. */
bool TGiPause::LoadProjects() {
    bool loaded = false;

    if (m_projects.pause.LoadFile(GetPauseProjectPath()) &&
        m_projects.targetWindow.LoadFile(
            TCsdSystem::Instance()->GetProjectFileName("CsdFiles/TWindow", false))) {
        loaded = true;
    }

    m_projects.loaded = loaded;

    if (m_projects.loaded) {
        char name[32];

        if (g_gameState.currentStage.isBoss || g_gameState.sequence.isHardMode ||
            (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY) ||
            (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_TWO_PLAYER)) {
            sprintf(name, "CsdFiles/pause/pauseBoss");
        } else {
            sprintf(name, "CsdFiles/pause/pause%04d",
                    static_cast<int>(g_gameState.currentStage.stageNumber));
        }

        if (LoadTextures(GetLocalizedTxdFileName(name))) {
            TCsdSystem::Instance()->SetTexDictionary(&m_projects.pause, m_texDict);
            TCsdSystem::Instance()->SetTexDictionary(&m_projects.targetWindow, m_texDict);
        }
    }

    return m_projects.loaded != 0;
}

/* Requires a valid path and a successful copy. The file check receives the normalized copy
 * without a null check, but the read uses the original path. */
bool TGiPause::LoadTextures(const char *path) {
    char *checkedPath = RsPathnameCreate(path);
    bool loaded = false;

    FileManager *files = FileManager::Instance();
    if (files->m_exists(checkedPath)) {
        u32 size;
        void *data = FileManager::Instance()->Load(path, &size);

        if (data) {
            RwMemory memory;
            RwStream *stream;

            memory.start = static_cast<RwUInt8 *>(data);
            memory.length = size;
            stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);

            if (stream) {
                if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, 0, 0)) {
                    m_texDict = RwTexDictionaryStreamRead(stream);
                    loaded = true;
                }
                RwStreamClose(stream, &memory);
            }

            FreeMemory(data);
        }
    }

    RsPathnameDestroy(checkedPath);
    return loaded;
}

void TGiPause::OnDraw(RednerDrawArgs &args) {
    if (!g_gameState.displayFlags.isShown[0]) {
        return;
    }

    m_projects.targetWindow.Draw();
    m_targetWindow->Draw();
    m_projects.pause.Draw();
    m_pause->Draw();
}
