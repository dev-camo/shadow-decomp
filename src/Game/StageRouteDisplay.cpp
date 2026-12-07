/* StageRouteDisplay (file name inferred from the class name). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/StageRouteDisplay.h"
#include "Game/CSD/csdm.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TGameInfomation.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_8003F8D4.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cstdio>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

extern "C" {
void fn_802BEB90(void);
}

static inline const char *ResolveCsdName(UnkObject_8003F8D4 *obj, const char *name) {
    (void)obj;
    return fn_800C02CC(name);
}

StageRouteDisplay::StageRouteDisplay(s32 stageId) : StageBase::Base(0), m_project(0) {
    if (stageId >= 700) {
        return;
    }
    stageId = (stageId % 100) / 10;
    if (stageId != 0) {
        return;
    }

    m_layer = fn_8004E24C(fn_80046178()->m_levels[21]);
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&StageRouteDisplay::Draw, this, _1));

    m_project = new CProject();
    fn_800422A8(m_project, ResolveCsdName(fn_8003F8D4(), "CsdFiles/RouteDisplay"));
    m_project->LoadFile(fn_800423B8(fn_8003F8D4(), "CsdFiles/RouteDisplay", 0));
    m_project->fn_8036D598(0);

    RCPtr<CScene> scene;
    scene = m_project->GetScene("IconsBG");
    scene.Get()->SetMotion("Open");
    scene.Get()->fn_803659DC(static_cast<Chao::CSD::MotionEndAction>(0));
    scene.Get()->SetSpeed(0.0f);

    scene = m_project->GetScene("Pics");
    scene.Get()->SetMotion("Open");
    scene.Get()->fn_803659DC(static_cast<Chao::CSD::MotionEndAction>(0));
    scene.Get()->SetSpeed(0.0f);

    scene = m_project->GetScene("Arrows");
    scene.Get()->SetMotion("Open");
    scene.Get()->fn_803659DC(static_cast<Chao::CSD::MotionEndAction>(0));
    scene.Get()->SetSpeed(0.0f);

    const char *stageNames[22] = {
        "0100", "0200", "0201", "0202", "0300", "0301", "0302", "0400", "0401", "0402", "0403",
        "0404", "0500", "0501", "0502", "0503", "0504", "0600", "0601", "0602", "0603", "0604",
    };
    const char *arrowNames[45] = {
        "line100-200", "line100-201", "line100-202", "line200-300", "line200-301", "line201-300",
        "line201-301", "line201-302", "line202-301", "line202-302", "line300-400", "line300-401",
        "line300-402", "line301-401", "line301-402", "line301-403", "line302-402", "line302-403",
        "line302-404", "line400-500", "line400-501", "line401-500", "line401-501", "line401-502",
        "line402-501", "line402-502", "line402-503", "line403-502", "line403-503", "line403-504",
        "line404-503", "line404-504", "line500-600", "line500-601", "line501-600", "line501-601",
        "line501-602", "line502-601", "line502-602", "line502-603", "line503-602", "line503-603",
        "line503-604", "line504-603", "line504-604",
    };

    RCPtr<CNode> node;
    char name[16];

    scene = m_project->GetScene("Pics");
    for (int i = 0; i < 22; i++) {
        std::sprintf(name, "pic%s", stageNames[i]);
        node = scene.Get()->fn_803666B4(name);
        node.Get()->SetHidden(1);
    }
    node = scene.Get()->fn_803666B4("cursor");
    node.Get()->SetHidden(1);

    scene = m_project->GetScene("Arrows");
    for (int i = 0; i < 45; i++) {
        node = scene.Get()->fn_803666B4(arrowNames[i]);
        node.Get()->SetHidden(1);
    }

    int i = 0;
    s32 curStageId;
    s32 prevStageId = 0;
    UnkObject_800BB74C *save = fn_800BB74C();
    while (i <= save->field_0x0.field_0x30.field_0x0) {
        s32 recIdx = save->field_0x0.field_0x30.field_0x4[i];
        fn_800B74B4();
        curStageId = lbl_804C4A18[recIdx].field_0x0;
        scene = m_project->GetScene("Pics");
        std::sprintf(name, "pic%04d", curStageId);
        node = scene.Get()->fn_803666B4(name);
        if (node.Get() == 0) {
            i++;
            continue;
        }
        if (i < save->field_0x0.field_0x30.field_0x0) {
            node.Get()->SetHidden(0);
        } else {
            RCPtr<CNode> cursor(scene.Get()->fn_803666B4("cursor"));
            cursor.Get()->SetTranslation(node.Get()->GetTranslation());
        }
        if (i != 0) {
            scene = m_project->GetScene("Arrows");
            std::sprintf(name, "line%03d-%03d", prevStageId, curStageId);
            node = scene.Get()->fn_803666B4(name);
            if (node.Get() != 0) {
                node.Get()->SetHidden(0);
            }
        }
        prevStageId = curStageId;
        i++;
    }

    fn_802BEB90();
    fn_80173834(0.0f, 1);
    m_state = 0;
}

StageRouteDisplay::~StageRouteDisplay() {
    if (m_project != 0) {
        delete m_project;
    }
}

static inline bool IsScenePaused(const CScene *scene) {
    return scene->m_paused != 0;
}

int StageRouteDisplay::UnkSlot1() {
    if (m_project == 0) {
        return 2;
    }
    m_project->fn_8036DAD4();
    m_elapsedTime += lbl_8057D6A0.field_0x18;
    RCPtr<CScene> scene;
    switch (m_state) {
    case 0:
        if (fn_80044E10() == 0) {
            scene = m_project->GetScene("IconsBG");
            scene.Get()->SetSpeed(1.0f);
            scene = m_project->GetScene("Pics");
            scene.Get()->SetSpeed(1.0f);
            scene = m_project->GetScene("Arrows");
            scene.Get()->SetSpeed(1.0f);
            m_elapsedTime = 0.0f;
            m_state = 1;
        }
        break;

    case 1:
        scene = m_project->GetScene("Pics");
        if (m_elapsedTime > 2.0f) {
            scene.Get()->fn_803666B4("cursor").Get()->SetHidden(0);
        }
        if (IsScenePaused(scene.operator->())) {
            scene = m_project->GetScene("IconsBG");
            if (IsScenePaused(scene.operator->())) {
                scene = m_project->GetScene("Arrows");
                if (IsScenePaused(scene.operator->())) {
                    fn_80173878(1.0f, 0, 1);
                    m_state = 2;
                }
            }
        }
        break;

    case 2:
        if (fn_80044E10() == 1) {
            if (m_project != 0) {
                delete m_project;
                m_project = 0;
            }
            return 2;
        }
        break;
    }
    return 1;
}

void StageRouteDisplay::Draw(RednerDrawArgs & /* args */) {
    if (m_project != 0) {
        m_project->Draw();
    }
}
