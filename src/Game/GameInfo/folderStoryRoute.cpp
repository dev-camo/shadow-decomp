/* folderStoryRoute (class name from RTTI): the story route chart of the pause screen. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/GameInfo/folderStoryRoute.h"
#include <cstdio>
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* A stage or boss node of the "SRIconsBG" scene. A stage has -1 for the bit; a boss has Stage::None
 * for the stage and the number of its bit in GAME_DATA::reachedEndings. */
struct RouteIcon {
    /* 0x0 */ Stage::Id stage;
    /* 0x4 */ s32 bit;
    /* 0x8 */ const char *node;
};

static const RouteIcon s_routeIcons[] = {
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

/* A line node of the "StoryRoute" scene. A line to a boss has Stage::None for the stage,
 * Mission::Type::None for the mission and the number of the boss's bit; a line between stages has
 * the first stage, the mission that leads to the second one and -1 for the bit. */
struct RouteLine {
    /* 0x0 */ Stage::Id stage;
    /* 0x4 */ s32 mission; /* Mission::Type */
    /* 0x8 */ s32 bit;
    /* 0xC */ const char *node;
};

static const RouteLine s_routeLines[] = {
    {Stage::None, Mission::Type::None, 0, "hsline"},
    {Stage::None, Mission::Type::None, 1, "hsline2"},
    {Stage::None, Mission::Type::None, 2, "hsline3"},
    {Stage::None, Mission::Type::None, 3, "hsline4"},
    {Stage::None, Mission::Type::None, 4, "hsline5"},
    {Stage::None, Mission::Type::None, 5, "hsline6"},
    {Stage::None, Mission::Type::None, 6, "hsline7"},
    {Stage::None, Mission::Type::None, 7, "hsline8"},
    {Stage::None, Mission::Type::None, 8, "hsline9"},
    {Stage::None, Mission::Type::None, 9, "hsline10"},
    {Stage::City1, Mission::Type::Dark, -1, "line100-200"},
    {Stage::City1, Mission::Type::Normal, -1, "line100-201"},
    {Stage::City1, Mission::Type::Hero, -1, "line100-202"},
    {Stage::Circuit, Mission::Type::Dark, -1, "line200-300"},
    {Stage::Circuit, Mission::Type::Hero, -1, "line200-301"},
    {Stage::Canyon1, Mission::Type::Dark, -1, "line201-300"},
    {Stage::Canyon1, Mission::Type::Normal, -1, "line201-301"},
    {Stage::Canyon1, Mission::Type::Hero, -1, "line201-302"},
    {Stage::Highway, Mission::Type::Dark, -1, "line202-301"},
    {Stage::Highway, Mission::Type::Hero, -1, "line202-302"},
    {Stage::HorrorCastle, Mission::Type::Dark, -1, "line300-400"},
    {Stage::HorrorCastle, Mission::Type::Normal, -1, "line300-401"},
    {Stage::HorrorCastle, Mission::Type::Hero, -1, "line300-402"},
    {Stage::PrisonIsland, Mission::Type::Dark, -1, "line301-401"},
    {Stage::PrisonIsland, Mission::Type::Normal, -1, "line301-402"},
    {Stage::PrisonIsland, Mission::Type::Hero, -1, "line301-403"},
    {Stage::Circus, Mission::Type::Dark, -1, "line302-402"},
    {Stage::Circus, Mission::Type::Normal, -1, "line302-403"},
    {Stage::Circus, Mission::Type::Hero, -1, "line302-404"},
    {Stage::City2, Mission::Type::Dark, -1, "line400-500"},
    {Stage::City2, Mission::Type::Hero, -1, "line400-501"},
    {Stage::ARKPast1, Mission::Type::Dark, -1, "line401-500"},
    {Stage::ARKPast1, Mission::Type::Normal, -1, "line401-501"},
    {Stage::ARKPast1, Mission::Type::Hero, -1, "line401-502"},
    {Stage::Canyon2, Mission::Type::Dark, -1, "line402-501"},
    {Stage::Canyon2, Mission::Type::Normal, -1, "line402-502"},
    {Stage::Canyon2, Mission::Type::Hero, -1, "line402-503"},
    {Stage::EWorld, Mission::Type::Dark, -1, "line403-502"},
    {Stage::EWorld, Mission::Type::Normal, -1, "line403-503"},
    {Stage::EWorld, Mission::Type::Hero, -1, "line403-504"},
    {Stage::Ruins, Mission::Type::Dark, -1, "line404-503"},
    {Stage::Ruins, Mission::Type::Hero, -1, "line404-504"},
    {Stage::ARKRuins1, Mission::Type::Dark, -1, "line500-600"},
    {Stage::ARKRuins1, Mission::Type::Normal, -1, "line500-601"},
    {Stage::Sky, Mission::Type::Dark, -1, "line501-600"},
    {Stage::Sky, Mission::Type::Normal, -1, "line501-601"},
    {Stage::Sky, Mission::Type::Hero, -1, "line501-602"},
    {Stage::Jungle, Mission::Type::Dark, -1, "line502-601"},
    {Stage::Jungle, Mission::Type::Normal, -1, "line502-602"},
    {Stage::Jungle, Mission::Type::Hero, -1, "line502-603"},
    {Stage::Space, Mission::Type::Dark, -1, "line503-602"},
    {Stage::Space, Mission::Type::Normal, -1, "line503-603"},
    {Stage::Space, Mission::Type::Hero, -1, "line503-604"},
    {Stage::ARKPast2, Mission::Type::Normal, -1, "line504-603"},
    {Stage::ARKPast2, Mission::Type::Hero, -1, "line504-604"},
};

/* The icon node and its shadow node of the "SRIcons" scene for each Mission::Type. */
struct RouteMarker {
    /* 0x0 */ const char *node;
    /* 0x4 */ const char *shadow;
};

static RouteMarker s_routeMarkers[Mission::Type::Count] = {
    {"dark", "dark_shadow"},
    {"normal", "normal_shadow"},
    {"hero", "hero_shadow"},
};

/* Constructs the members, copies the pause manager's status, takes the scenes from the project,
 * puts each of the three scenes at the end of its motion and starts closed. */
folderStoryRoute::folderStoryRoute(CProject *project) : m_storyCheck(0) {
    m_status = TPauseManager::Instance()->m_status;
    CreateScenes(project);
    m_storyRoute.Stop();
    m_iconsBG.Stop();
    m_icons.Stop();
    m_state = STATE_CLOSED;
}

folderStoryRoute::~folderStoryRoute() {}

/* Creates the "Root/StoryRoute" scenes and, when that gives a scene list, takes the three scenes
 * from it. */
void folderStoryRoute::CreateScenes(CProject *project) {
    m_scenes = project->CreateScenes("Root/StoryRoute", 0);

    if (m_scenes != RCPtr<CSceneList>(0)) {
        m_storyRoute.SetScene(m_scenes->GetScene("StoryRoute"));
        m_iconsBG.SetScene(m_scenes->GetScene("SRIconsBG"));
        m_icons.SetScene(m_scenes->GetScene("SRIcons"));
    }
}

/* Sets the pattern and the colour of each icon node that the "SRIconsBG" scene has. A stage that is
 * on the way through the story (StoryProgress::route) gets pattern 1. Any other stage gets pattern
 * 0, and colour 0x828296FF on its four corners when none of its missions has been completed. A boss
 * gets pattern 0, and that colour when its bit is clear. */
void folderStoryRoute::SetupIcons() {
    /* A constant of the function (inferred): the original passes the address of one read-only
     * word, which .sdata2 holds among this function's constants. */
    static const u32 dimmed = 0x828296FF;
    SaveData *save = SaveData::Instance();
    const int iconCount = sizeof(s_routeIcons) / sizeof(s_routeIcons[0]);

    for (int i = 0; i < iconCount; i++) {
        const RouteIcon *icon = &s_routeIcons[i];
        RCPtr<CNode> node = m_iconsBG.GetScene()->GetNode(icon->node);

        if (node != RCPtr<CNode>(0)) {
            if (icon->bit == -1) {
                int index;

                for (index = 0; index <= save->m_current.game.progress.clearedStageCount; index++) {
                    if (save->m_current.game.progress.route[index] == icon->stage) {
                        break;
                    }
                }

                if (index <= save->m_current.game.progress.clearedStageCount) {
                    node->SetPattern(1);
                } else {
                    node->SetPattern(0);

                    const StageRecord *record = &save->m_current.game.stageRecords[icon->stage];

                    if (!record->missions[Mission::Type::Hero].isCleared &&
                        !record->missions[Mission::Type::Normal].isCleared &&
                        !record->missions[Mission::Type::Dark].isCleared) {
                        for (int corner = 0; corner < 4; corner++) {
                            node->SetColor(corner, dimmed);
                        }
                    }
                }
            } else {
                node->SetPattern(0);

                if (!save->m_current.game.reachedEndings.Test(icon->bit)) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, dimmed);
                    }
                }
            }
        }
    }
}

/* Colours the line nodes that the "StoryRoute" scene has: 0x5499DBC0 on the four corners when the
 * line's mission of its stage has been completed or, for a line to a boss, when its bit is set,
 * otherwise 0x96969680. Then, for the stages on the way through the story (StoryProgress::route) up
 * to Stage::DoomsCore, takes the stage's number (StageInfo::stageNumber) and, from the second one
 * on, colours the node "line%3d-%3d", named by the numbers of the previous stage and of this one,
 * 0xFFFFFFC0 when the scene has it. */
void folderStoryRoute::SetupLines() {
    /* Constants of the function (inferred, as in SetupIcons). */
    static const u32 lit = 0x5499DBC0;
    static const u32 unlit = 0x96969680;
    static const u32 passed = 0xFFFFFFC0;
    SaveData *save = SaveData::Instance();
    const int lineCount = sizeof(s_routeLines) / sizeof(s_routeLines[0]);

    for (int i = 0; i < lineCount; i++) {
        const RouteLine *line = &s_routeLines[i];
        RCPtr<CNode> node = m_storyRoute.GetScene()->GetNode(line->node);

        if (node != RCPtr<CNode>(0)) {
            if (line->bit == -1) {
                if (save->m_current.game.stageRecords[line->stage]
                        .missions[line->mission]
                        .isCleared) {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, lit);
                    }
                } else {
                    for (int corner = 0; corner < 4; corner++) {
                        node->SetColor(corner, unlit);
                    }
                }
            } else {
                if (save->m_current.game.reachedEndings.Test(line->bit)) {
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

    while (index <= save->m_current.game.progress.clearedStageCount) {
        stage = save->m_current.game.progress.route[index];

        if (stage > Stage::DoomsCore) {
            index++;
            continue;
        }

        int stageNumber = StageInfoTable::Instance()->GetRecord(stage)->stageNumber;

        if (previous != -1) {
            char name[0x18];

            sprintf(name, "line%3d-%3d", previous, stageNumber);

            RCPtr<CNode> node = m_storyRoute.GetScene()->GetNode(name);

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
void folderStoryRoute::SetupMarkers() {
    Stage::Id current = g_gameState.currentStage.stage;

#ifndef SHADOW_MATCHING
    if (current < 0 || current >= Stage::Count) {
        return;
    }
#endif
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(current);

    for (int i = 0; i < Mission::Type::Count; i++) {
        Stage::Id next = record->missions[i].nextStage;

        //! @bug The original takes the address of next's record before the >= 600 check, even when
        //! next is Stage::End, which forms a pointer before the table. Builds without
        //! SHADOW_MATCHING take it only on the < 600 branch and check the stages.
#ifdef SHADOW_MATCHING
        const StageInfo *target = StageInfoTable::Instance()->GetRecord(next);
#endif

        if (g_gameState.currentStage.stageNumber >= 600) {
            RCPtr<CNode> node;

            node = m_icons.GetScene()->GetNode(s_routeMarkers[i].node);
            node->SetHidden(1);
            node = m_icons.GetScene()->GetNode(s_routeMarkers[i].shadow);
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

            if (target && (target->flags & StageInfo::FLAG_BOSS)) {
                next = target->missions[i].nextStage;
                target = (next >= 0 && next < Stage::Count)
                             ? StageInfoTable::Instance()->GetRecord(next)
                             : 0;
            }
#endif

            if (target) {
                char name[0x18];

                sprintf(name, "%04d", static_cast<int>(target->stageNumber));

                RCPtr<CNode> place = m_icons.GetScene()->GetNode(name);

                if (place != RCPtr<CNode>(0)) {
                    RCPtr<CNode> node;

                    node = m_icons.GetScene()->GetNode(s_routeMarkers[i].node);
                    node->SetTranslation(place->GetTranslation());
                    node = m_icons.GetScene()->GetNode(s_routeMarkers[i].shadow);
                    node->SetTranslation(2.0f + place->GetTranslation().x,
                                         2.0f + place->GetTranslation().y);
                }
            }
        }
    }
}

/* While closed, it opens in the pause manager's PAUSE_STATE_STORY_ROUTE: it lets m_storyCheck
 * analyze the save data, queues the opening motions and sets up the icons, the lines and the
 * markers. Opening and closing last until the "StoryRoute" scene has nothing queued and its motion
 * is over. While open, it queues the closing motions when the pause manager has left that state.
 * Every call then updates the three scenes and returns whether any update returned true. */
bool folderStoryRoute::Update() {
    switch (m_state) {
    case STATE_CLOSED:
        if (TPauseManager::Instance()->m_status.state == PAUSE_STATE_STORY_ROUTE) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_storyCheck.Analyze();
            m_storyRoute.AddMotion("Open", TPjsSceneTour::REPEAT_ONCE);
            m_iconsBG.AddMotion("SRIconsOpen", TPjsSceneTour::REPEAT_ONCE);
            m_icons.AddMotion("SRIconsOpen", TPjsSceneTour::REPEAT_ONCE);
            SetupIcons();
            SetupLines();
            SetupMarkers();
            m_state = STATE_OPENING;
        }
        break;
    case STATE_OPENING:
        if (m_storyRoute.IsFinished()) {
            m_state = STATE_OPEN;
        }
        break;
    case STATE_OPEN:
        if (TPauseManager::Instance()->m_status.state != PAUSE_STATE_STORY_ROUTE) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_storyRoute.AddMotion("Close", TPjsSceneTour::REPEAT_ONCE);
            m_iconsBG.AddMotion("SRIconsClose", TPjsSceneTour::REPEAT_ONCE);
            m_icons.AddMotion("SRIconsClose", TPjsSceneTour::REPEAT_ONCE);
            m_state = STATE_CLOSING;
        }
        break;
    case STATE_CLOSING:
        if (m_storyRoute.IsFinished()) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_state = STATE_CLOSED;
        }
        break;
    }

    int count = m_storyRoute.Update(false);

    count += m_iconsBG.Update(false);
    count += m_icons.Update(false);
    return count != 0;
}
