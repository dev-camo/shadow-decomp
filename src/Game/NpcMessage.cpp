/* The hint requests that player code makes (behaviour in the header; file name inferred). The PS2
 * release (SLUS-21261) has these functions at 0x601520, apart from those of the hint controller at
 * 0x5E4F40, so they are a file of their own. The data of the two are apart in the Xbox release
 * (NA) as well: s_rows is at 0x44C1F0, the text "HINT CONTROLLER" at 0x4673FC. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/NpcMessage.h"
#include "Game/MinMax.h"
#include "Game/Npc.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/fn_8040_random.h"

/* A row of message ids (struct and member names inferred; the rows are indexed by
 * g_gameState.currentStage.stageIndex). CallMessageChangeNpc picks one of changeNpc by the npc's
 * GetMeetCount, CallMessageWaitTalkingNpc and CallMessageWaitTalking one of waitTalking at random,
 * and CallMessageShowNpc takes showNpc. A negative id requests nothing. */
struct StageMessageRow {
    /* 0x00 */ s32 changeNpc[3];
    /* 0x0C */ s32 waitTalking[4];
    /* 0x1C */ s32 showNpc;
};
CHECK_SIZEOF(StageMessageRow, 0x20);

/* The last three rows are all zero: indexed, they would request message 0. */
static const StageMessageRow s_rows[59] = {
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{520, 530, 540}, {439, 440, 442, 443}, 1833},
    {{580, 581, 582}, {439, 440, 444, 445}, 1834},
    {{566, 567, 568}, {439, 440, 446, 447}, 1835},
    {{554, 555, 556}, {439, 440, 448, 449}, 1836},
    {{593, 594, 595}, {439, 440, 450, 451}, 1837},
    {{607, 608, 609}, {439, 440, 452, 453}, 1838},
    {{600, 601, 602}, {439, 440, 454, 455}, 1839},
    {{560, 561, 562}, {439, 440, 456, 457}, 1840},
    {{627, 628, 629}, {439, 440, 458, 459}, 1841},
    {{573, 574, 575}, {439, 440, 460, 461}, 1842},
    {{586, 587, 588}, {439, 440, 462, 463}, 1843},
    {{614, 615, 616}, {439, 440, 464, 465}, 1844},
    {{634, 635, 636}, {439, 440, 466, 467}, 1845},
    {{659, 660, 661}, {439, 440, 468, 469}, 1846},
    {{620, 621, 622}, {439, 440, 470, 471}, 1847},
    {{640, 641, 642}, {439, 440, 472, 473}, 1848},
    {{647, 648, 649}, {439, 440, 474, 475}, 1849},
    {{666, 667, 668}, {439, 440, 476, 477}, 1850},
    {{678, 679, 680}, {439, 440, 478, 479}, 1851},
    {{672, 673, 674}, {439, 440, 480, 481}, 1852},
    {{653, 654, 655}, {439, 440, 482, 483}, 1853},
    {{684, 685, 686}, {439, 440, 484, 485}, 1854},
    {{-1, -1, -1}, {439, 440, 486, 486}, -1},
    {{-1, -1, -1}, {439, 440, 487, 488}, -1},
    {{-1, -1, -1}, {439, 440, 489, 490}, -1},
    {{-1, -1, -1}, {439, 440, 491, 492}, -1},
    {{-1, -1, -1}, {439, 440, 493, 494}, -1},
    {{-1, -1, -1}, {439, 440, 495, 496}, -1},
    {{-1, -1, -1}, {439, 440, 497, 498}, -1},
    {{-1, -1, -1}, {439, 440, 499, 500}, -1},
    {{-1, -1, -1}, {439, 440, 501, 502}, -1},
    {{-1, -1, -1}, {439, 440, 503, 504}, -1},
    {{-1, -1, -1}, {439, 440, 505, 506}, -1},
    {{-1, -1, -1}, {439, 440, 507, 508}, -1},
    {{-1, -1, -1}, {439, 440, 509, 510}, -1},
    {{-1, -1, -1}, {439, 440, 511, 512}, -1},
    {{-1, -1, -1}, {439, 440, 513, 514}, -1},
    {{-1, -1, -1}, {439, 440, 515, 516}, -1},
    {{-1, -1, -1}, {439, 440, 517, 518}, -1},
    {{-1, -1, -1}, {439, 440, 519, 519}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{-1, -1, -1}, {-1, -1, -1, -1}, -1},
    {{0, 0, 0}, {0, 0, 0, 0}, 0},
    {{0, 0, 0}, {0, 0, 0, 0}, 0},
    {{0, 0, 0}, {0, 0, 0, 0}, 0},
};

/* The first message id of each character (UnkCharacterId), -1 for none. The entries of the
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
        UnkManager_80109D64::Instance()->EntryMessage(messageId, branch, 1, 0);
    }
}

} // namespace Npc
} // namespace Player

void CallMessageChangeNpc(const boost::weak_ptr<Player::PlayerBase> &player) {
    if (!player.expired()) {
        const StageMessageRow *row = &s_rows[g_gameState.currentStage.stageIndex];
        boost::shared_ptr<Player::PlayerBase> base = player.lock();
        boost::shared_ptr<Player::Npc::Npc> npc =
            boost::dynamic_pointer_cast<Player::Npc::Npc>(base);
        int index = Min(npc->GetMeetCount(), 2);
        if (row->changeNpc[index] < 0) {
            return;
        }

        int messageId = row->changeNpc[index];
        int branch = fn_801FAAC4(npc->GetMissionType());
        Player::Npc::EntryMessage(messageId, branch);
    }
}

void CallMessageShowNpc(const boost::weak_ptr<Player::PlayerBase> &player) {
    if (!player.expired()) {
        const StageMessageRow *row = &s_rows[g_gameState.currentStage.stageIndex];
        if (row->showNpc >= 0) {
            boost::shared_ptr<Player::PlayerBase> base = player.lock();
            boost::shared_ptr<Player::Npc::Npc> npc =
                boost::dynamic_pointer_cast<Player::Npc::Npc>(base);
            int messageId = row->showNpc;
            int branch = fn_801FAAC4(npc->GetMissionType());
            Player::Npc::EntryMessage(messageId, branch);
        }
    }
}

void CallMessageWaitTalking(float chance) {
    int branch = fn_801FAAC4(MISSION_NORMAL);
    int messageId;
    if (fn_8040EE90() <= chance) {
        messageId = 441;
    } else {
        int index = fn_8040EA90(g_gameState.currentStage.isBoss ? 2 : 4);
        const StageMessageRow *row = &s_rows[g_gameState.currentStage.stageIndex];
        messageId = row->waitTalking[index];
    }

    Player::Npc::EntryMessage(messageId, branch);
}

void CallMessageWaitTalkingNpc(const boost::weak_ptr<Player::PlayerBase> &player, float chance) {
    if (!player.expired()) {
        boost::shared_ptr<Player::PlayerBase> base = player.lock();
        boost::shared_ptr<Player::Npc::Npc> npc =
            boost::dynamic_pointer_cast<Player::Npc::Npc>(base);
        int branch = fn_801FAAC4(npc->GetMissionType());
        int messageId;
        if (fn_8040EE90() <= chance) {
            messageId = 441;
        } else {
            int index = fn_8040EA90(4);
            const StageMessageRow *row = &s_rows[g_gameState.currentStage.stageIndex];
            messageId = row->waitTalking[index];
        }

        Player::Npc::EntryMessage(messageId, branch);
    }
}

void CallMessageEnemyDeadByPlayer(const boost::shared_ptr<Player::Npc::Npc> &npc, EnemyGroup group,
                                  int count) {
    int step = count - 1;
    if (step % 3 == 0) {
        int index = step / 3 % 3;
        UnkCharacterId character = npc->m_character;
        if (character == CHARACTER_MARIA) {
            switch (group) {
            case ENEMY_GROUP_GUN:
                if (g_gameState.currentStage.stageId == 504) {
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
                                      fn_801FAAC4(npc->GetMissionType()));
        }
    }
}
