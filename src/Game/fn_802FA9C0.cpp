/* Unk802FA9C0 (placeholder name; class described in Game/fn_802FA9C0.h) and the stage message
 * table it requests messages from. The original file name is unknown. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/fn_802FA9C0.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/Random.h"
#include "Game/UnkManager_80109D64.h"

/* An entry of the message table (placeholder name): count message ids, of which one is
 * requested. */
struct UnkMessageChoice_802FAAB8 {
    /* 0x0 */ int count;
    /* 0x4 */ const int *ids;
};
CHECK_SIZEOF(UnkMessageChoice_802FAAB8, 0x8);

static const int s_ids0[2] = {0x7F0, 0x79E};
static const int s_ids1[2] = {0x74F, 0x79F};
static const int s_ids2[2] = {0x76D, 0x7A8};
static const int s_ids3[2] = {0x74E, 0x7A9};
static const int s_ids4[2] = {0x76D, 0x7B2};
static const int s_ids5[2] = {0x74E, 0x7B3};
static const int s_ids6[2] = {0x76C, 0x7BC};
static const int s_ids7[2] = {0x74F, 0x7BD};
static const int s_ids8[2] = {0x76D, 0x7C6};
static const int s_ids9[2] = {0x750, 0x7C7};
static const int s_ids10[2] = {0x76D, 0x7D0};
static const int s_ids11[2] = {0x74E, 0x7D1};
static const int s_ids12[2] = {0x76C, 0x7DA};
static const int s_ids13[2] = {0x74F, 0x7DB};
static const int s_ids14[2] = {0x76C, 0x7E4};
static const int s_ids15[2] = {0x74F, 0x7E5};
static const int s_ids16[2] = {0x76D, 0x7EE};
static const int s_ids17[2] = {0x74E, 0x7EF};
static const int s_idsC[1] = {0x762};
static const int s_idsB[1] = {0x758};
static const int s_idsA[1] = {0x744};

/* The messages of the five slots, one table for each stage that has them (names inferred). */
static const UnkMessageChoice_802FAAB8 s_city1Messages[5] = {
    {2, s_ids0}, {2, s_ids1}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_canyon1Messages[5] = {
    {2, s_ids2}, {2, s_ids3}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_highwayMessages[5] = {
    {2, s_ids4}, {2, s_ids5}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_city2Messages[5] = {
    {2, s_ids6}, {2, s_ids7}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_arkPast1Messages[5] = {
    {2, s_ids8}, {2, s_ids9}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_ruinsMessages[5] = {
    {2, s_ids10}, {2, s_ids11}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_skyMessages[5] = {
    {2, s_ids12}, {2, s_ids13}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_arkPast2Messages[5] = {
    {2, s_ids14}, {2, s_ids15}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};
static const UnkMessageChoice_802FAAB8 s_gunsBaseMessages[5] = {
    {2, s_ids16}, {2, s_ids17}, {1, s_idsA}, {1, s_idsB}, {1, s_idsC}};

/* The message choice of slot index for the current stage, or null for a stage without messages
 * (name inferred). */
static const UnkMessageChoice_802FAAB8 *GetStageMessageChoice(int index) {
    switch (g_gameState.currentStage.GetStage()) {
    case Stage::City1:
        return &s_city1Messages[index];
    case Stage::Canyon1:
        return &s_canyon1Messages[index];
    case Stage::Highway:
        return &s_highwayMessages[index];
    case Stage::City2:
        return &s_city2Messages[index];
    case Stage::ARKPast1:
        return &s_arkPast1Messages[index];
    case Stage::Ruins:
        return &s_ruinsMessages[index];
    case Stage::Sky:
        return &s_skyMessages[index];
    case Stage::ARKPast2:
        return &s_arkPast2Messages[index];
    case Stage::GunsBase:
        return &s_gunsBaseMessages[index];
    }
    return 0;
}

/* Passes an id of slot index's choice and 1 to UnkManager_80109D64::EntryMessageRandom, ignoring
 * its result; nothing happens for a stage without messages (name inferred). With more than one id
 * the index is RandomInt(count), which is count itself when the random float it scales rounds to
 * 1.0f (the frsp at 0x8040EC74, USA). The id is read without a bounds check, as in the original, so
 * that index reads the word after the array: for s_ids0 the 0x74F at the start of s_ids1. */
static void RequestStageMessage(int index) {
    const UnkMessageChoice_802FAAB8 *choice = GetStageMessageChoice(index);
    if (choice != 0) {
        int i = 0;
        if (choice->count > 1) {
            i = RandomInt(choice->count);
        }
        UnkManager_80109D64::Instance()->EntryMessageRandom(choice->ids[i], 1);
    }
}

Unk802FA9C0::Unk802FA9C0() : m_requested(0) {}

Unk802FA9C0::~Unk802FA9C0() {}

void Unk802FA9C0::RequestOnce(int index) {
    if (!(m_requested & (1 << index))) {
        RequestStageMessage(index);
        m_requested |= 1 << index;
    }
}
