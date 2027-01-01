/* The hint requests that player code makes (behaviour in the header). The file name is inferred
 * from the contents and the link order: the North American Xbox release links most files of this
 * folder in alphabetical order, and this one (0xAEBE0) stands between NpcSound.cpp and
 * NpcTarget.cpp there. The PS2 release (SLUS-21261) has these functions at 0x601520, apart from
 * those of the hint controller at 0x5E4F40, so they are a file of their own. The data of the two
 * are apart in the Xbox release as well: s_rows is at 0x44C1F0, the text "HINT CONTROLLER" at
 * 0x4673FC. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/Npc/NpcTalk.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"

/* The message ids of a stage (struct and member names inferred). CallMessageChangeNpc picks one of
 * changeNpc by the npc's GetMeetCount, CallMessageWaitTalkingNpc and CallMessageWaitTalking one of
 * waitTalking at random, and CallMessageShowNpc takes showNpc. A negative id requests nothing. */
struct StageMessageRow {
    /* 0x00 */ s32 changeNpc[3];
    /* 0x0C */ s32 waitTalking[4];
    /* 0x1C */ s32 showNpc;
};
CHECK_SIZEOF(StageMessageRow, 0x20);

/* The last three rows are all zero: indexed, they would request message 0. */
static const StageMessageRow s_rows[Stage::Count] = {
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* Practice */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* Practice01 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* Practice02 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* Practice03 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT */
    {{520, 530, 540}, {439, 440, 442, 443}, 1833}, /* City1 */
    {{580, 581, 582}, {439, 440, 444, 445}, 1834}, /* Circuit */
    {{566, 567, 568}, {439, 440, 446, 447}, 1835}, /* Canyon1 */
    {{554, 555, 556}, {439, 440, 448, 449}, 1836}, /* Highway */
    {{593, 594, 595}, {439, 440, 450, 451}, 1837}, /* HorrorCastle */
    {{607, 608, 609}, {439, 440, 452, 453}, 1838}, /* PrisonIsland */
    {{600, 601, 602}, {439, 440, 454, 455}, 1839}, /* Circus */
    {{560, 561, 562}, {439, 440, 456, 457}, 1840}, /* City2 */
    {{627, 628, 629}, {439, 440, 458, 459}, 1841}, /* ARKPast1 */
    {{573, 574, 575}, {439, 440, 460, 461}, 1842}, /* Canyon2 */
    {{586, 587, 588}, {439, 440, 462, 463}, 1843}, /* EWorld */
    {{614, 615, 616}, {439, 440, 464, 465}, 1844}, /* Ruins */
    {{634, 635, 636}, {439, 440, 466, 467}, 1845}, /* ARKRuins1 */
    {{659, 660, 661}, {439, 440, 468, 469}, 1846}, /* Sky */
    {{620, 621, 622}, {439, 440, 470, 471}, 1847}, /* Jungle */
    {{640, 641, 642}, {439, 440, 472, 473}, 1848}, /* Space */
    {{647, 648, 649}, {439, 440, 474, 475}, 1849}, /* ARKPast2 */
    {{666, 667, 668}, {439, 440, 476, 477}, 1850}, /* GunsBase */
    {{678, 679, 680}, {439, 440, 478, 479}, 1851}, /* DoomsBase1 */
    {{672, 673, 674}, {439, 440, 480, 481}, 1852}, /* EggmansBase */
    {{653, 654, 655}, {439, 440, 482, 483}, 1853}, /* ARKRuins2 */
    {{684, 685, 686}, {439, 440, 484, 485}, 1854}, /* DoomsBase2 */
    {{-1, -1, -1}, {439, 440, 486, 486}, -1},      /* DoomsCore */
    {{-1, -1, -1}, {439, 440, 487, 488}, -1},      /* BossBK1 */
    {{-1, -1, -1}, {439, 440, 489, 490}, -1},      /* BossEggMeka1 */
    {{-1, -1, -1}, {439, 440, 491, 492}, -1},      /* BossGUN1 */
    {{-1, -1, -1}, {439, 440, 493, 494}, -1},      /* BossEggMeka2 */
    {{-1, -1, -1}, {439, 440, 495, 496}, -1},      /* BossBK2 */
    {{-1, -1, -1}, {439, 440, 497, 498}, -1},      /* BossGUN2 */
    {{-1, -1, -1}, {439, 440, 499, 500}, -1},      /* BossEggMeka3 */
    {{-1, -1, -1}, {439, 440, 501, 502}, -1},      /* BossBlack_0610 */
    {{-1, -1, -1}, {439, 440, 503, 504}, -1},      /* BossSonic_0611 */
    {{-1, -1, -1}, {439, 440, 505, 506}, -1},      /* BossEggmanRobbo_0612 */
    {{-1, -1, -1}, {439, 440, 507, 508}, -1},      /* BossSonic_0613 */
    {{-1, -1, -1}, {439, 440, 509, 510}, -1},      /* BossEggmanRobbo_0614 */
    {{-1, -1, -1}, {439, 440, 511, 512}, -1},      /* BossEggmanRobbo_0615 */
    {{-1, -1, -1}, {439, 440, 513, 514}, -1},      /* BossBlack_0616 */
    {{-1, -1, -1}, {439, 440, 515, 516}, -1},      /* BossBlack_0617 */
    {{-1, -1, -1}, {439, 440, 517, 518}, -1},      /* BossSonic_0618 */
    {{-1, -1, -1}, {439, 440, 519, 519}, -1},      /* BossLast */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* GUN2P_0800 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* GUN2P_0801 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* GUN2P_0802 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0901 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0902 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0903 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0904 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0905 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0906 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0907 */
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},          /* EVENT0908 */
    {{0, 0, 0}, {0, 0, 0, 0}, 0},                  /* EVENT0909 */
    {{0, 0, 0}, {0, 0, 0, 0}, 0},                  /* EVENT0910 */
    {{0, 0, 0}, {0, 0, 0, 0}, 0},                  /* EVENT0911 */
};

/* The first message id of each character (CharacterId), -1 for none. The entries of the
 * 2-player characters are 0. */
static const int s_npcMessages[20] = {-1,   1681, 1694, 1707, 1720, 1733, 1746, 1759, 1785, 1798,
                                      1772, 1824, 1811, -1,   -1,   0,    0,    0,    0,    0};

namespace Player {
namespace Npc {

/* Requests the given branch of message messageId when messageId is not negative. The North American
 * Xbox release prints the function's name with the two numbers (0xAEBA0); the file-local linkage is
 * inferred. */
static void EntryMessage(int messageId, int branch) {
    if (messageId >= 0) {
        MessageManager::Instance()->EntryMessage(messageId, branch, 1, 0);
    }
}

} // namespace Npc
} // namespace Player

void CallMessageChangeNpc(const boost::weak_ptr<Player::PlayerBase> &player) {
    if (player.expired()) {
        return;
    }

    const StageMessageRow *row = &s_rows[g_gameState.currentStage.stage];
    boost::shared_ptr<Player::PlayerBase> base = player.lock();
    boost::shared_ptr<Player::Npc::Npc> npc = boost::dynamic_pointer_cast<Player::Npc::Npc>(base);
    int index = Min(npc->GetMeetCount(), 2);
    if (row->changeNpc[index] < 0) {
        return;
    }

    int messageId = row->changeNpc[index];
    int branch = GetMessageBranch(npc->GetMissionType());
    Player::Npc::EntryMessage(messageId, branch);
}

void CallMessageShowNpc(const boost::weak_ptr<Player::PlayerBase> &player) {
    if (player.expired()) {
        return;
    }

    const StageMessageRow *row = &s_rows[g_gameState.currentStage.stage];
    if (row->showNpc < 0) {
        return;
    }

    boost::shared_ptr<Player::PlayerBase> base = player.lock();
    boost::shared_ptr<Player::Npc::Npc> npc = boost::dynamic_pointer_cast<Player::Npc::Npc>(base);
    int messageId = row->showNpc;
    int branch = GetMessageBranch(npc->GetMissionType());
    Player::Npc::EntryMessage(messageId, branch);
}

void CallMessageWaitTalking(float chance) {
    int branch = GetMessageBranch(Mission::Type::Normal);
    int messageId;
    if (RandomFloat() <= chance) {
        messageId = 441;
    } else {
        int index = RandomInt(g_gameState.currentStage.isBoss ? 2 : 4);
        const StageMessageRow *row = &s_rows[g_gameState.currentStage.stage];
        messageId = row->waitTalking[index];
    }

    Player::Npc::EntryMessage(messageId, branch);
}

void CallMessageWaitTalkingNpc(const boost::weak_ptr<Player::PlayerBase> &player, float chance) {
    if (player.expired()) {
        return;
    }

    boost::shared_ptr<Player::PlayerBase> base = player.lock();
    boost::shared_ptr<Player::Npc::Npc> npc = boost::dynamic_pointer_cast<Player::Npc::Npc>(base);
    int branch = GetMessageBranch(npc->GetMissionType());
    int messageId;
    if (RandomFloat() <= chance) {
        messageId = 441;
    } else {
        int index = RandomInt(4);
        const StageMessageRow *row = &s_rows[g_gameState.currentStage.stage];
        messageId = row->waitTalking[index];
    }

    Player::Npc::EntryMessage(messageId, branch);
}

void CallMessageEnemyDeadByPlayer(const boost::shared_ptr<Player::Npc::Npc> &npc, EnemyGroup group,
                                  int count) {
    int step = count - 1;
    if (step % 3 == 0) {
        CharacterId character = npc->m_character;
        int index = step / 3 % 3;
        if (character == CHARACTER_MARIA) {
            switch (group) {
            case ENEMY_GROUP_GUN:
                if (g_gameState.currentStage.stageNumber == 504) {
                    index += 3;
                }
                break;

            case ENEMY_GROUP_BK:
                index += 6;
                break;
            }
        } else {
            switch (group) {
            case ENEMY_GROUP_BK:
                index += 3;
                break;

            case ENEMY_GROUP_EGG:
                index += 6;
                break;
            }
        }

        if (s_npcMessages[character] >= 0) {
            Player::Npc::EntryMessage(index + s_npcMessages[character],
                                      GetMessageBranch(npc->GetMissionType()));
        }
    }
}
