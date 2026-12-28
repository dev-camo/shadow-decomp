/* folderStoryRoute (class name from RTTI): the story route chart of the pause screen. File name
 * inferred from the class. Method names are placeholders. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/folderStoryRoute.h"
#include <cstdio>
#include "Game/GameState.h"
#include "Game/StageInfoTable.h"
#include "Game/UnkObject_800BB74C.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* A stage or boss node of the "SRIconsBG" scene. A stage has -1 for the bit; a boss has Stage::None
 * for the stage and the number of its bit in UnkObject_801E5614::field_0x16E0. */
struct RouteIcon {
    /* 0x0 */ Stage::Id stage;
    /* 0x4 */ s32 bit;
    /* 0x8 */ const char *node;
};

static const RouteIcon lbl_804B4738[0x20] = {
    {Stage::City1, -1, "0100"},
    {Stage::Circuit, -1, "0200"},
    {Stage::Canyon1, -1, "0201"},
    {Stage::Highway, -1, "0202"},
    {Stage::HorrorCastle, -1, "0300"},
    {Stage::PrisonIsland, -1, "0301"},
    {Stage::Circus, -1, "0302"},
    {Stage::City2, -1, "0400"},
    {Stage::ARKPast1, -1, "0401"},
    {Stage::Canyon2, -1, "0402"},
    {Stage::EWorld, -1, "0403"},
    {Stage::Ruins, -1, "0404"},
    {Stage::ARKRuins1, -1, "0500"},
    {Stage::Sky, -1, "0501"},
    {Stage::Jungle, -1, "0502"},
    {Stage::Space, -1, "0503"},
    {Stage::ARKPast2, -1, "0504"},
    {Stage::GunsBase, -1, "0600"},
    {Stage::DoomsBase1, -1, "0601"},
    {Stage::EggmansBase, -1, "0602"},
    {Stage::ARKRuins2, -1, "0603"},
    {Stage::DoomsBase2, -1, "0604"},
    {Stage::None, 0, "1"},
    {Stage::None, 1, "2"},
    {Stage::None, 2, "3"},
    {Stage::None, 3, "4"},
    {Stage::None, 4, "5"},
    {Stage::None, 5, "6"},
    {Stage::None, 6, "7"},
    {Stage::None, 7, "8"},
    {Stage::None, 8, "9"},
    {Stage::None, 9, "10"},
};

/* A line node of the "StoryRoute" scene. A line to a boss has Stage::None for the stage, -1 for the
 * part and the number of the boss's bit; a line between stages has the first stage, the index of a
 * part of its save record and -1 for the bit. */
struct RouteLine {
    /* 0x0 */ Stage::Id stage;
    /* 0x4 */ s32 part;
    /* 0x8 */ s32 bit;
    /* 0xC */ const char *node;
};

static const RouteLine lbl_804B4AE0[0x37] = {
    {Stage::None, -1, 0, "hsline"},
    {Stage::None, -1, 1, "hsline2"},
    {Stage::None, -1, 2, "hsline3"},
    {Stage::None, -1, 3, "hsline4"},
    {Stage::None, -1, 4, "hsline5"},
    {Stage::None, -1, 5, "hsline6"},
    {Stage::None, -1, 6, "hsline7"},
    {Stage::None, -1, 7, "hsline8"},
    {Stage::None, -1, 8, "hsline9"},
    {Stage::None, -1, 9, "hsline10"},
    {Stage::City1, 0, -1, "line100-200"},
    {Stage::City1, 1, -1, "line100-201"},
    {Stage::City1, 2, -1, "line100-202"},
    {Stage::Circuit, 0, -1, "line200-300"},
    {Stage::Circuit, 2, -1, "line200-301"},
    {Stage::Canyon1, 0, -1, "line201-300"},
    {Stage::Canyon1, 1, -1, "line201-301"},
    {Stage::Canyon1, 2, -1, "line201-302"},
    {Stage::Highway, 0, -1, "line202-301"},
    {Stage::Highway, 2, -1, "line202-302"},
    {Stage::HorrorCastle, 0, -1, "line300-400"},
    {Stage::HorrorCastle, 1, -1, "line300-401"},
    {Stage::HorrorCastle, 2, -1, "line300-402"},
    {Stage::PrisonIsland, 0, -1, "line301-401"},
    {Stage::PrisonIsland, 1, -1, "line301-402"},
    {Stage::PrisonIsland, 2, -1, "line301-403"},
    {Stage::Circus, 0, -1, "line302-402"},
    {Stage::Circus, 1, -1, "line302-403"},
    {Stage::Circus, 2, -1, "line302-404"},
    {Stage::City2, 0, -1, "line400-500"},
    {Stage::City2, 2, -1, "line400-501"},
    {Stage::ARKPast1, 0, -1, "line401-500"},
    {Stage::ARKPast1, 1, -1, "line401-501"},
    {Stage::ARKPast1, 2, -1, "line401-502"},
    {Stage::Canyon2, 0, -1, "line402-501"},
    {Stage::Canyon2, 1, -1, "line402-502"},
    {Stage::Canyon2, 2, -1, "line402-503"},
    {Stage::EWorld, 0, -1, "line403-502"},
    {Stage::EWorld, 1, -1, "line403-503"},
    {Stage::EWorld, 2, -1, "line403-504"},
    {Stage::Ruins, 0, -1, "line404-503"},
    {Stage::Ruins, 2, -1, "line404-504"},
    {Stage::ARKRuins1, 0, -1, "line500-600"},
    {Stage::ARKRuins1, 1, -1, "line500-601"},
    {Stage::Sky, 0, -1, "line501-600"},
    {Stage::Sky, 1, -1, "line501-601"},
    {Stage::Sky, 2, -1, "line501-602"},
    {Stage::Jungle, 0, -1, "line502-601"},
    {Stage::Jungle, 1, -1, "line502-602"},
    {Stage::Jungle, 2, -1, "line502-603"},
    {Stage::Space, 0, -1, "line503-602"},
    {Stage::Space, 1, -1, "line503-603"},
    {Stage::Space, 2, -1, "line503-604"},
    {Stage::ARKPast2, 1, -1, "line504-603"},
    {Stage::ARKPast2, 2, -1, "line504-604"},
};

/* The icon node and its shadow node of the "SRIcons" scene for the three entries of the current
 * record. */
struct RouteMarker {
    /* 0x0 */ const char *node;
    /* 0x4 */ const char *shadow;
};

static RouteMarker lbl_805224D8[3] = {
    {"dark", "dark_shadow"},
    {"normal", "normal_shadow"},
    {"hero", "hero_shadow"},
};

/* Constructs the members, copies the pause manager's status, takes the scenes from the project,
 * puts each of the three scenes at the end of its motion and starts in state 0. */
folderStoryRoute::folderStoryRoute(CProject *project) : field_0x50(0) {
    m_status = TPauseManager::Instance()->m_status;
    fn_800BBA1C(project);
    m_storyRoute.fn_8003D9B0();
    m_iconsBG.fn_8003D9B0();
    m_icons.fn_8003D9B0();
    m_state = 0;
}

folderStoryRoute::~folderStoryRoute() {}

/* Creates the "Root/StoryRoute" scenes and, when that gives a scene list, takes the three scenes
 * from it. */
void folderStoryRoute::fn_800BBA1C(CProject *project) {
    m_scenes = project->CreateScenes("Root/StoryRoute", 0);

    if (m_scenes != RCPtr<CSceneList>(0)) {
        m_storyRoute.fn_800BAC10(m_scenes->GetScene("StoryRoute"));
        m_iconsBG.fn_800BAC10(m_scenes->GetScene("SRIconsBG"));
        m_icons.fn_800BAC10(m_scenes->GetScene("SRIcons"));
    }
}

/* Sets the pattern and the colour of each icon node that the "SRIconsBG" scene has. A stage that is
 * on the way through the story (UnkProgress_801E5040::field_0x4) gets pattern 1. Any other stage
 * gets pattern 0, and colour 0x828296FF on its four corners when the byte at 0x0 of all three parts
 * of its save record is clear. A boss gets pattern 0, and that colour when its bit is clear. */
void folderStoryRoute::fn_800BB7A4() {
    /* A constant of the function (inferred): the original passes the address of one read-only
     * word, which .sdata2 holds among this function's constants. */
    static const u32 dimmed = 0x828296FF;
    UnkObject_800BB74C *object = UnkObject_800BB74C::Instance();

    for (int i = 0; i < 0x20; i++) {
        const RouteIcon *icon = &lbl_804B4738[i];
        RCPtr<CNode> node = m_iconsBG.fn_8003CBEC()->GetNode(icon->node);

        if (node != RCPtr<CNode>(0)) {
            if (icon->bit == -1) {
                int index;

                for (index = 0; index <= object->field_0x0.field_0x30.progress.field_0x0; index++) {
                    if (object->field_0x0.field_0x30.progress.field_0x4[index] == icon->stage) {
                        break;
                    }
                }

                if (index <= object->field_0x0.field_0x30.progress.field_0x0) {
                    node->SetPattern(1);
                } else {
                    node->SetPattern(0);

                    const UnkRecord_801E5684 *record =
                        &object->field_0x0.field_0x30.field_0x78[icon->stage];

                    if (!record->field_0x4[Mission::Type::Hero].field_0x0 &&
                        !record->field_0x4[Mission::Type::Normal].field_0x0 &&
                        !record->field_0x4[Mission::Type::Dark].field_0x0) {
                        for (int corner = 0; corner < 4; corner++) {
                            node->SetColor(corner, dimmed);
                        }
                    }
                }
            } else {
                node->SetPattern(0);

                if (!object->field_0x0.field_0x30.field_0x16E0.Test(icon->bit)) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, dimmed);
                    }
                }
            }
        }
    }
}

/* Colours the line nodes that the "StoryRoute" scene has: 0x5499DBC0 on the four corners when the
 * byte at 0x0 of the line's part of its stage's save record is non-zero or, for a line to a boss,
 * when its bit is set, otherwise 0x96969680. Then, for the stages on the way through the story
 * (UnkProgress_801E5040::field_0x4) up to Stage::DoomsCore, takes the stage's number
 * (StageInfo::stageNumber) and, from the second one on, colours the node "line%3d-%3d", named by
 * the numbers of the previous stage and of this one, 0xFFFFFFC0 when the scene has it. */
void folderStoryRoute::fn_800BB3B4() {
    /* Constants of the function (inferred, as in fn_800BB7A4). */
    static const u32 lit = 0x5499DBC0;
    static const u32 unlit = 0x96969680;
    static const u32 passed = 0xFFFFFFC0;
    UnkObject_800BB74C *object = UnkObject_800BB74C::Instance();

    for (int i = 0; i < 0x37; i++) {
        const RouteLine *line = &lbl_804B4AE0[i];
        RCPtr<CNode> node = m_storyRoute.fn_8003CBEC()->GetNode(line->node);

        if (node != RCPtr<CNode>(0)) {
            if (line->bit == -1) {
                if (object->field_0x0.field_0x30.field_0x78[line->stage]
                        .field_0x4[line->part]
                        .field_0x0) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, lit);
                    }
                } else {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, unlit);
                    }
                }
            } else {
                if (object->field_0x0.field_0x30.field_0x16E0.Test(line->bit)) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, lit);
                    }
                } else {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, unlit);
                    }
                }
            }
        }
    }

    int index = 0;
    Stage::Id stage;
    int previous = -1;

    while (index <= object->field_0x0.field_0x30.progress.field_0x0) {
        stage = object->field_0x0.field_0x30.progress.field_0x4[index];

        if (stage > Stage::DoomsCore) {
            index++;
            continue;
        }

        int stageNumber = StageInfoTable::Instance()->GetRecord(stage)->stageNumber;

        if (previous != -1) {
            char name[0x18];

            sprintf(name, "line%3d-%3d", previous, stageNumber);

            RCPtr<CNode> node = m_storyRoute.fn_8003CBEC()->GetNode(name);

            if (node != RCPtr<CNode>(0)) {
                for (int corner = 0; corner < 4; corner++) {
                    node->SetColor(corner, passed);
                }
            }
        }

        previous = stageNumber;
        index++;
    }
}

/* Places the three markers of the "SRIcons" scene, one for each mission of the current stage. When
 * g_gameState.currentStage.stageNumber is 600 or more it hides the icon and shadow nodes. Otherwise
 * it takes the stage that follows after the mission (StageMission::nextStage) and, when that is a
 * boss's stage, the one that follows after the same mission there; then it moves the icon node to
 * the node named by that stage's number in four digits, and the shadow node 2 further in both
 * directions, when the scene has that node.
 *
 * Neither lookup checks the stage, and nothing here ties currentStage.stageNumber to
 * currentStage.stage. In the table, a stage follows after each mission of Stage::City1 to
 * Stage::BossEggMeka3, and Stage::End stands in the records of the others. Starting from one of the
 * former, both lookups stay within the table; for Stage::Practice to Stage::EVENT, whose numbers
 * are below 600 as well, the first one takes the record of Stage::End. */
void folderStoryRoute::fn_800BAF94() {
    Stage::Id current = g_gameState.currentStage.stage;

#ifndef SHADOW_MATCHING
    if (current < 0 || current >= Stage::Count) {
        return;
    }
#endif
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(current);

    for (int i = 0; i < 3; i++) {
        Stage::Id next = record->missions[i].nextStage;

        //! @bug The original takes the address of next's record before the >= 600 check, even when
        //! next is Stage::End, which forms a pointer before the table. Builds without
        //! SHADOW_MATCHING take it only on the < 600 branch and check the stages.
#ifdef SHADOW_MATCHING
        const StageInfo *target = StageInfoTable::Instance()->GetRecord(next);
#endif

        if (g_gameState.currentStage.stageNumber >= 600) {
            RCPtr<CNode> node;

            node = m_icons.fn_8003CBEC()->GetNode(lbl_805224D8[i].node);
            node->SetHidden(1);
            node = m_icons.fn_8003CBEC()->GetNode(lbl_805224D8[i].shadow);
            node->SetHidden(1);
        } else {
#ifdef SHADOW_MATCHING
            if (target->flags & StageInfo::FLAG_BOSS) {
                next = target->missions[i].nextStage;
                target = StageInfoTable::Instance()->GetRecord(next);
            }
#else
            const StageInfo *target = (next >= 0 && next < Stage::Count)
                                          ? StageInfoTable::Instance()->GetRecord(next)
                                          : 0;

            if (target != 0 && (target->flags & StageInfo::FLAG_BOSS)) {
                next = target->missions[i].nextStage;
                target = (next >= 0 && next < Stage::Count)
                             ? StageInfoTable::Instance()->GetRecord(next)
                             : 0;
            }
#endif

            if (target != 0) {
                char name[0x18];

                sprintf(name, "%04d", static_cast<int>(target->stageNumber));

                RCPtr<CNode> place = m_icons.fn_8003CBEC()->GetNode(name);

                if (place != RCPtr<CNode>(0)) {
                    RCPtr<CNode> node;

                    node = m_icons.fn_8003CBEC()->GetNode(lbl_805224D8[i].node);
                    node->SetTranslation(place->GetTranslation());
                    node = m_icons.fn_8003CBEC()->GetNode(lbl_805224D8[i].shadow);
                    node->SetTranslation(2.0f + place->GetTranslation().x,
                                         2.0f + place->GetTranslation().y);
                }
            }
        }
    }
}

/* State 0 opens in the pause manager's PAUSE_STATE_STORY_ROUTE: it calls field_0x50's fn_801ABDB8,
 * queues the opening motions and sets up the icons, the lines and the markers. States 1 and 3 wait
 * until the "StoryRoute" scene has nothing queued and its motion is over, then go to state 2 and
 * state 0. State 2 queues the closing motions and goes to state 3 when the pause manager has left
 * that state. Every call then updates the three scenes and returns whether any update returned
 * true. */
bool folderStoryRoute::fn_800BADF0() {
    switch (m_state) {
    case 0:
        if (TPauseManager::Instance()->m_status.state == PAUSE_STATE_STORY_ROUTE) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            field_0x50.fn_801ABDB8();
            m_storyRoute.fn_8003DA58("Open", 1);
            m_iconsBG.fn_8003DA58("SRIconsOpen", 1);
            m_icons.fn_8003DA58("SRIconsOpen", 1);
            fn_800BB7A4();
            fn_800BB3B4();
            fn_800BAF94();
            m_state = 1;
        }
        break;
    case 1:
        if (m_storyRoute.fn_8003DBB0()) {
            m_state = 2;
        }
        break;
    case 2:
        if (TPauseManager::Instance()->m_status.state != PAUSE_STATE_STORY_ROUTE) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_storyRoute.fn_8003DA58("Close", 1);
            m_iconsBG.fn_8003DA58("SRIconsClose", 1);
            m_icons.fn_8003DA58("SRIconsClose", 1);
            m_state = 3;
        }
        break;
    case 3:
        if (m_storyRoute.fn_8003DBB0()) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_state = 0;
        }
        break;
    }

    int count = m_storyRoute.fn_8003D914(false);

    count += m_iconsBG.fn_8003D914(false);
    count += m_icons.fn_8003D914(false);
    return count != 0;
}
