/* TGiPause (class name from RTTI): the task that shows the pause screen of the in-game display, two
 * CSD projects with a texture dictionary and the folder objects that work on them, drawn through a
 * draw layer. File name inferred from the class; folderPause, folderStoryRoute and
 * folderTargetWindow are defined in files of their own. Method, member and nested type names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/TGiPause.h"
#include "Game/TGameInfomation.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkObject_800B74B4.h"
/* Matching workaround: this file appears to supply the singleton's cached pointer
 * (USA (GUPE8P) 0x805EE624), just after the last one-byte local. Including the class here
 * emits the pointer without the accessor. The next file would place it four bytes later.
 * Revisit if the original header or the file that owns this pointer is identified. */
#include "Game/UnkObject_801E68A4.h"
#include "Game/TPauseManager.h"
#include "Game/folderPause.h"
#include "Game/folderStoryRoute.h"
#include "Game/folderTargetWindow.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rwcore.h"
#include <cstdio>

TGiPause::TGiPause(Task *parent) : Task(parent) {
    m_name = "TGiPause";
    SetUpdateWhilePaused();
    m_texDict = 0;

    if (LoadProjects()) {
        m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(14));
        m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&TGiPause::OnDraw, this, _1));
        m_pause = boost::shared_ptr<folderPause>(new folderPause(&m_projects.pause));
        m_storyRoute = boost::shared_ptr<folderStoryRoute>(new folderStoryRoute(&m_projects.pause));
        m_targetWindow =
            boost::shared_ptr<folderTargetWindow>(new folderTargetWindow(&m_projects.targetWindow));
    }
}

TGiPause::~TGiPause() {
    if (m_texDict != 0) {
        RwTexDictionaryDestroy(m_texDict);
        m_texDict = 0;
    }
}

/* Without loaded projects the task sets bit 0x1 of m_flags (a finished task, inferred). Otherwise
 * it updates the three folders and, when the pause manager exists, sets its byte at 0x4D to 0 when
 * the folderPause or the folderStoryRoute update returned true, otherwise to 1. */
void TGiPause::Update(float dt) {
    if (m_projects.loaded) {
        int count = m_pause->fn_800B9D04();

        count += m_storyRoute->fn_800BADF0();
        m_targetWindow->fn_800BC0C0();

        if (TPauseManager::Instance() != 0) {
            if (count != 0) {
                TPauseManager::Instance()->field_0x4D = 0;
            } else {
                TPauseManager::Instance()->field_0x4D = 1;
            }
        }
    } else {
        Finish();
    }
}

/* The project is "CsdFiles/pause/pauseBoss" when byte 0x9 of lbl_8057D6A0.field_0xA8 or
 * lbl_8057D6A0's byte at 0x125 is set, or when the stage record whose number is in
 * lbl_8057D6A0.field_0xA8 has bit 0x10 or bit 0x4 set; otherwise it is
 * "CsdFiles/pause/pause". */
const char *TGiPause::GetPauseProjectPath() {
    static char path[32];

    if (lbl_8057D6A0.field_0xA8.field_0x9 || lbl_8057D6A0.field_0xCC.field_0x59 ||
        (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x10) ||
        (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x4)) {
        sprintf(path, "CsdFiles/pause/pauseBoss");
    } else {
        sprintf(path, "CsdFiles/pause/pause");
    }

    return TCsdSystem::Instance()->fn_800423B8(path, 0);
}

/* The texture dictionary is "CsdFiles/pause/pauseBoss" under the same conditions as the project
 * (GetPauseProjectPath), otherwise "CsdFiles/pause/pause" followed by the number in
 * lbl_8057D6A0.field_0xA8 in four digits, with the language suffix and ".txd" that fn_800C02CC
 * adds. */
bool TGiPause::LoadProjects() {
    bool loaded = false;

    if (m_projects.pause.LoadFile(GetPauseProjectPath()) &&
        m_projects.targetWindow.LoadFile(
            TCsdSystem::Instance()->fn_800423B8("CsdFiles/TWindow", 0))) {
        loaded = true;
    }

    m_projects.loaded = loaded;

    if (m_projects.loaded) {
        char name[32];

        if (lbl_8057D6A0.field_0xA8.field_0x9 || lbl_8057D6A0.field_0xCC.field_0x59 ||
            (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x10) ||
            (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x4)) {
            sprintf(name, "CsdFiles/pause/pauseBoss");
        } else {
            sprintf(name, "CsdFiles/pause/pause%04d",
                    static_cast<int>(lbl_8057D6A0.field_0xA8.field_0x0));
        }

        if (LoadTextures(fn_800C02CC(name))) {
            TCsdSystem::Instance()->fn_800421BC(&m_projects.pause, m_texDict);
            TCsdSystem::Instance()->fn_800421BC(&m_projects.targetWindow, m_texDict);
        }
    }

    return m_projects.loaded != 0;
}

/* Requires a valid path and a successful copy. The file check receives the normalized copy
 * without a null check, but the read uses the original path. */
bool TGiPause::LoadTextures(const char *path) {
    char *checkedPath = fn_80051810(path);
    bool loaded = false;

    UnkFileManager_800371D8 *files = UnkFileManager_800371D8::Instance();
    if (files->m_exists(checkedPath)) {
        u32 size;
        void *data = UnkFileManager_800371D8::Instance()->Load(path, &size);

        if (data != 0) {
            RwMemory memory;
            RwStream *stream;

            memory.start = static_cast<RwUInt8 *>(data);
            memory.length = size;
            stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);

            if (stream != 0) {
                if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, 0, 0)) {
                    m_texDict = RwTexDictionaryStreamRead(stream);
                    loaded = true;
                }
                RwStreamClose(stream, &memory);
            }

            fn_80049B34(data);
        }
    }

    fn_80051830(checkedPath);
    return loaded;
}

void TGiPause::OnDraw(RednerDrawArgs &args) {
    if (lbl_8057D6A0.field_0x148.field_0x0[0]) {
        m_projects.targetWindow.Draw();
        m_targetWindow->fn_800BBF9C();
        m_projects.pause.Draw();
        m_pause->fn_800B9B2C();
    }
}
