/* StageAction::GoalAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Sound/ActStageController.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Mission/Mission.h"
#include "Game/Gadget/Common/SecretKey.h"
#include "Game/System/Singleton.h"
#include "Game/Event/StageAction.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameInfo/TGameInfomation.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/TPjsEventActionManager.h"
#include "Game/Effect/EffectScreenParamsRW3.h"
#include "Game/Common/PlayTime.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Mission/MissionManager.h"
#include "Game/GameInfo/ResultTask.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Common/MessageManager.h"
#include "Game/GameInfo/ResultManager.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/System/TMessageDisp.h"
#include "Game/System/TBlockManage.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/System/LandManager.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Stage/StageTriggerEvent.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Fade::FadeManager;

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

static inline bool IsEarlierTime(const PlayTime &a, const PlayTime &b) {
    if (a.m_minutes < b.m_minutes) {
        return true;
    }
    if (a.m_minutes > b.m_minutes) {
        return false;
    }
    if (a.m_seconds < b.m_seconds) {
        return true;
    }
    if (a.m_seconds > b.m_seconds) {
        return false;
    }
    if (a.m_centiseconds < b.m_centiseconds) {
        return true;
    }
    return false;
}

namespace StageAction {

GoalAction::GoalAction() {
    PlayerManager::Instance()->EndAwake();
    PlayerManager::Instance()->StopChaosControl();
    g_gameState.currentStage.SetStopped(true);
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    AudioManager::Instance()->StopBGM();
    InitGoal();
    m_savedCanSkipEvent = g_gameState.sequence.canSkipEvent;
    g_gameState.sequence.canSkipEvent = false;
    g_gameState.currentStage.isDeathDisabled = true;
    DisableStageBGM();
}

GoalAction::~GoalAction() {
    PlayerManager::Instance()->ShowPlayers();
    g_gameState.sequence.canSkipEvent = m_savedCanSkipEvent;
    LandManager::Instance()->FreeAll();
    LandManager *landManager = LandManager::Instance();
    landManager->m_loadingStopped = true;
    g_gameState.currentStage.isDeathDisabled = false;
    MessageManager::Instance()->Enable();
    AudioManager::Instance()->StopAll();
}

void GoalAction::Update() {
    switch (m_state) {
    case STATE_WAIT_FADE_OUT:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            m_timer -= g_gameState.frameTime.frameCount;
            if (m_timer > 0) {
                return;
            }
            SetFadeDuration(1.0f);
            const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);
            PlayerManager::Instance()->HidePlayers();
            Sonicteam::System::Singleton<
                Effect::PJS::EffectManagerPJS,
                Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                ->Clear();
            Effect::RW3::BlurParam param =
                Sonicteam::System::Singleton<
                    Effect::PJS::EffectManagerPJS,
                    Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                    ->GetBlurParam();
            param.m_enable = false;
            Sonicteam::System::Singleton<
                Effect::PJS::EffectManagerPJS,
                Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                ->SetBlurParam(param);
            MessageManager::Instance()->Disable();
            m_state = STATE_WAIT_EVENT_START;
            int metCharacter = NpcManager::Instance()->GetMetCharacter(m_missionType);
            int activeCharacter = NpcManager::Instance()->GetActiveCharacter();
            GetStageManager()->ReleasePathData();
            NpcManager::Instance()->Clear();
            CharacterResourceManagerSingleton::Instance()->UnloadAll();
            int eventId;
            if (g_gameState.sequence.isHardMode || g_gameState.currentStage.stageNumber == 700) {
                eventId = 980;
            } else if ((StageInfoTable::Instance()->FindRecord(-1)->flags &
                        StageInfo::FLAG_LAST_BOSS) != 0) {
                eventId = 926;
            } else if ((record->flags & StageInfo::FLAG_BOSS) != 0) {
                eventId = EventMovieManager::Instance()->GetGoalEventId(activeCharacter);
            } else {
                switch (m_missionType) {
                case Mission::Type::Dark:
                case Mission::Type::Hero:
                    eventId = EventMovieManager::Instance()->GetGoalEventId(metCharacter);
                    break;
                case Mission::Type::Normal:
                    eventId = EventMovieManager::Instance()->GetGoalEventId(CHARACTER_SHADOW);
                    break;
                }
            }
            if (g_gameState.sequence.isHardMode) {
                m_voiceId = 0x24E;
            } else {
                const MessageEntry *entry = 0;
                boost::shared_ptr<TMessageDisp> msgData = GetStageMessageDisp();
                if (msgData) {
                    entry = msgData->FindEntry(record->missions[m_missionType].goalMessage, 1, 0);
                }
                if (entry) {
                    m_voiceId = entry->voiceId;
                } else {
                    m_voiceId = -1;
                }
            }
            ReleaseStageMessageDisp();
            MessageManager *manager = MessageManager::Instance();
            manager->m_drawEnabled = false;
            EventControl::Instance()->StartEvent(eventId);
            AudioManager::Instance()->SetMute();
            g_gameState.displayFlags.isShown[0] = 0;
            TGameInfomation::ClosePause();
        }
        break;
    case STATE_WAIT_EVENT_START: {
        TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
        if (ev) {
            if (ev->m_state == TPjsEventActionManager::STATE_PLAY) {
                ev->SetScenePaused(true);
                m_state = STATE_WAIT_BLOCK_LOAD;
                m_waitFrames = 0;
            }
        } else {
            m_state = STATE_WAIT_BLOCK_LOAD;
            m_waitFrames = 0;
        }
        break;
    }
    case STATE_WAIT_BLOCK_LOAD:
        m_waitFrames++;
        if (m_waitFrames > 2) {
            TBlockManage *blockManager = TBlockManage::s_instances[0];
            if (!(blockManager->m_loading | (blockManager->m_waitFrames != 0))) {
                TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
                if (ev) {
                    ev->SetScenePaused(false);
                }
                FadeIn(TRUE, 0.0f);
                m_state = STATE_WAIT_CLEAR_JINGLE;
                m_timer = 0xB4;
                g_gameState.splitScreen.screenMode = ScreenMode::Single;
            }
        }
        break;
    case STATE_WAIT_CLEAR_JINGLE:
        m_timer -= g_gameState.frameTime.frameCount;
        if (m_timer < 0x5A && m_prevTimer >= 0x5A && m_voiceId >= 0) {
            AudioManager::Instance()->PlaySerif(m_voiceId, -1, -1);
        }
        if (m_timer <= 0) {
            AudioManager::Instance()->PlayBGM("sng_jin_roundclear.adx");
            if (g_gameState.sequence.isHardMode) {
                m_state = STATE_WAIT_HARD_MODE;
                m_timer = 0;
            } else if ((StageInfoTable::Instance()->FindRecord(-1)->flags &
                        StageInfo::FLAG_LAST_STORY) != 0) {
                m_state = STATE_WAIT_LAST_STORY;
                m_timer = 0;
            } else if (!g_gameState.currentStage.isTwoPlayer) {
                if (g_gameState.currentStage.isBoss) {
                    Sonicteam::System::Singleton<
                        ResultManager, Sonicteam::System::CreateStatic<ResultManager> >::Instance()
                        ->Open(RESULT_TYPE_BOSS);
                } else {
                    switch (m_missionType) {
                    case Mission::Type::Dark:
                        Sonicteam::System::Singleton<ResultManager, Sonicteam::System::CreateStatic<
                                                                        ResultManager> >::Instance()
                            ->Open(RESULT_TYPE_DARK);
                        break;
                    case Mission::Type::Hero:
                        Sonicteam::System::Singleton<ResultManager, Sonicteam::System::CreateStatic<
                                                                        ResultManager> >::Instance()
                            ->Open(RESULT_TYPE_HERO);
                        break;
                    case Mission::Type::Normal:
                        Sonicteam::System::Singleton<ResultManager, Sonicteam::System::CreateStatic<
                                                                        ResultManager> >::Instance()
                            ->Open(RESULT_TYPE_NORMAL);
                        break;
                    }
                }
                m_state = STATE_WAIT_RESULT;
            }
        }
        break;
    case STATE_WAIT_LAST_STORY:
        m_timer += g_gameState.frameTime.frameCount;
        if (m_timer > 0x12C) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            SetFadeColor(&s_black);
            FadeOut(FALSE, TRUE, 1.0f);
            if (GetFadeState() == FadeManager::STATE_COVERED) {
                EventMovieEntry entry;
                if (EventMovieManager::Instance()->GetNext(&entry, EVENT_MOVIE_POST_STAGE, false) &&
                    entry.movie.stageNumber == g_gameState.currentStage.stageNumber) {
                    m_state = STATE_START_POST_EVENT;
                    m_timer = 0;
                } else {
                    m_state = STATE_FINISH;
                }
            }
        }
        break;
    case STATE_WAIT_RESULT:
        if (Sonicteam::System::Singleton<
                ResultManager, Sonicteam::System::CreateStatic<ResultManager> >::Instance()
                ->IsFinished()) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            SetFadeColor(&s_black);
            FadeOut(FALSE, TRUE, 1.0f);
            EventMovieEntry entry;
            if (EventMovieManager::Instance()->GetNext(&entry, EVENT_MOVIE_POST_STAGE, false) &&
                entry.movie.stageNumber == g_gameState.currentStage.stageNumber) {
                m_state = STATE_START_POST_EVENT;
                m_timer = 0;
            } else {
                m_state = STATE_FINISH;
            }
        }
        break;
    case STATE_WAIT_HARD_MODE:
        m_timer += g_gameState.frameTime.frameCount;
        if (m_timer > 0x12C) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            SetFadeColor(&s_black);
            FadeOut(FALSE, TRUE, 1.0f);
            if (GetFadeState() == FadeManager::STATE_COVERED) {
                m_state = STATE_FINISH;
            }
        }
        break;
    case STATE_START_POST_EVENT:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            if (m_timer == 0) {
                g_gameState.sequence.canSkipEvent = true;
                EventControl::Instance()->RequestSkip();
                Sonicteam::System::Singleton<
                    ResultManager, Sonicteam::System::CreateStatic<ResultManager> >::Instance()
                    ->Close();
            } else if (m_timer > 3 && EventControl::Instance()->m_manager == 0) {
                if (StageTriggerEvent::Instance()->StartEvent(EVENT_MOVIE_POST_STAGE)) {
                    m_state = STATE_WAIT_POST_EVENT_START;
                    LoadStageMessageDisp(0);
                    MessageManager::Instance()->Disable();
                } else {
                    m_state = STATE_FINISH;
                }
            }
            m_timer++;
        }
        break;
    case STATE_WAIT_POST_EVENT_START: {
        TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
        if (ev && ev->m_state == TPjsEventActionManager::STATE_PLAY) {
            FadeIn(TRUE, 0.0f);
            m_state = STATE_WAIT_POST_EVENT_END;
        }
        break;
    }
    case STATE_WAIT_POST_EVENT_END:
        if (EventControl::Instance()->m_manager == 0) {
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = STATE_FINISH;
        }
        break;
    case STATE_FINISH:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            if (g_gameState.currentStage.isBoss) {
                StageActionManager *mgr = StageActionManager::Instance();
                mgr->m_endMode = StageBase::EndMode::Clear;
            } else {
                switch (m_missionType) {
                case Mission::Type::Dark: {
                    StageActionManager *mgr = StageActionManager::Instance();
                    mgr->m_endMode = StageBase::EndMode::Dark;
                    break;
                }
                case Mission::Type::Hero: {
                    StageActionManager *mgr = StageActionManager::Instance();
                    mgr->m_endMode = StageBase::EndMode::Hero;
                    break;
                }
                case Mission::Type::Normal: {
                    StageActionManager *mgr = StageActionManager::Instance();
                    mgr->m_endMode = StageBase::EndMode::Normal;
                    break;
                }
                }
            }
            g_gameState.sequence.canSkipEvent = true;
            EventControl::Instance()->RequestSkip();
            SaveResult();
            switch (g_gameState.buildSettings.rom) {
            case ROM_ALPHA:
            case ROM_BETA:
            case ROM_FINAL:
                switch (g_gameState.currentStage.stage) {
                case Stage::BossBlack_0610:
                case Stage::BossSonic_0611:
                case Stage::BossEggmanRobbo_0612:
                case Stage::BossSonic_0613:
                case Stage::BossEggmanRobbo_0614:
                case Stage::BossEggmanRobbo_0615:
                case Stage::BossBlack_0616:
                case Stage::BossBlack_0617:
                case Stage::BossSonic_0618:
                case Stage::BossLast:
                    if (g_gameState.sequence.mode == StageSequence::Manager::MODE_STORY) {
                        StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
                    } else {
                        StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
                    }
                    break;
                case Stage::DoomsCore:
                    if (g_gameState.sequence.isHardMode) {
                        StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
                    } else {
                        StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
                    }
                    break;
                default:
                    StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
                    break;
                }
                break;
            default:
                StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
                break;
            }
        }
        break;
    }
    m_prevTimer = m_timer;
}

void GoalAction::InitGoal() {
    static const RwRGBA s_white = {255, 255, 255, 255};
    SetFadeColor(&s_white);
    SetFadeDuration(3.0f);
    FadeOut(FALSE, TRUE, 1.0f);
    m_state = STATE_WAIT_FADE_OUT;
    m_timer = 0x3C;
    m_missionType = Mission::Type::Normal;
    if (!g_gameState.currentStage.isBoss) {
        for (int i = 0; i < Mission::Type::Count; ++i) {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(static_cast<Mission::Type::Id>(i)).lock();
            if (mission && mission->IsCompleted()) {
                m_missionType = static_cast<Mission::Type::Id>(i);
            }
        }
    } else {
        switch (SaveData::Instance()->m_current.game.progress.lastEndMode) {
        case StageBase::EndMode::Dark:
            m_missionType = Mission::Type::Dark;
            break;
        case StageBase::EndMode::Normal:
            m_missionType = Mission::Type::Normal;
            break;
        case StageBase::EndMode::Hero:
            m_missionType = Mission::Type::Hero;
            break;
        }
    }
    g_gameState.currentStage.clearedMission = m_missionType;
}

void GoalAction::SaveResult() {
    SaveData *save = SaveData::Instance();
    if (!save) {
        return;
    }
    StoryProgress *progress = &save->m_current.game.progress;
    if (g_gameState.sequence.mode == StageSequence::Manager::MODE_STORY) {
        if ((StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY) != 0) {
            g_gameState.sequence.lastStoryLives =
                StageStatus::Instance()->GetPlayer(0)->m_lives.m_count;
        } else {
            progress->route[progress->clearedStageCount] = g_gameState.currentStage.stage;
            progress->clearedStageCount++;
            progress->route[progress->clearedStageCount] =
                StageInfoTable::Instance()->FindRecord(-1)->missions[m_missionType].nextStage;
            if (!g_gameState.currentStage.isBoss) {
                progress->lastEndMode = StageActionManager::Instance()->m_endMode;
            }
            for (int i = 0; i < 0x14; ++i) {
                if (g_gameState.sequence.metCharacters[i] != 0) {
                    progress->metCharacters.Set(i);
                } else {
                    progress->metCharacters.Reset(i);
                }
            }
            progress->lives = StageStatus::Instance()->GetPlayer(0)->m_lives.m_count;
        }
    }
    if (g_gameState.sequence.isHardMode) {
        progress->hardModeClearedStageCount++;
        progress->hardModeLives = StageStatus::Instance()->GetPlayer(0)->m_lives.m_count;
    } else {
        Mission::Type::Id mission =
            (g_gameState.currentStage.isBoss) ? Mission::Type::Normal : m_missionType;
        StageRecord *stageRecord =
            &save->m_current.game.stageRecords[g_gameState.currentStage.stage];
        stageRecord->missions[mission].isCleared = true;
        stageRecord->clearCount++;

        if (stageRecord->missions[mission].rank > g_gameState.currentStage.rank) {
            stageRecord->missions[mission].rank = g_gameState.currentStage.rank;
        }
        if (stageRecord->missions[mission].highScore < g_gameState.currentStage.score) {
            stageRecord->missions[mission].highScore = g_gameState.currentStage.score;
        }
        PlayTime clearTime(g_gameState.clock.stageTime);
        if (IsEarlierTime(clearTime, stageRecord->missions[mission].bestTime)) {
            stageRecord->missions[mission].bestTime = clearTime;
        }
        SecretKey::SaveKeys();
        if (!save->m_current.game.isHardModeUnlocked) {
            bool isAllRankA = true;
            s32 aCount = 0;
            for (int stage = Stage::City1; stage <= Stage::BossSonic_0618; ++stage) {
                if (stage == Stage::DoomsCore) {
                    continue;
                }
                const StageInfo *record =
                    StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(stage));
                if ((record->flags & StageInfo::FLAG_BOSS) != 0) {
                    if (save->m_current.game.stageRecords[stage]
                            .missions[Mission::Type::Normal]
                            .rank == RANK_A) {
                        aCount++;
                    } else {
                        isAllRankA = false;
                    }
                } else {
                    for (int j = 0; j < 3; ++j) {
                        if (record->missions[j].missionId != -1) {
                            if (save->m_current.game.stageRecords[stage].missions[j].rank ==
                                RANK_A) {
                                aCount++;
                            } else {
                                isAllRankA = false;
                            }
                        }
                    }
                }
            }
            save->m_current.game.rankACount = aCount;
            save->m_current.game.isHardModeUnlocked = isAllRankA;
        }
    }
    save->m_current.system.playFrameCount = g_gameState.clock.playFrameCount;
}

} // namespace StageAction
