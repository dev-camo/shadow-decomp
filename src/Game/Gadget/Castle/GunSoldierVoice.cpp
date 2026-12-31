/* Stage voice requests for GUN soldiers. The compiler emits the functions in reverse order. */
#include "Game/Gadget/Castle/GunSoldierVoice.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"

namespace GunSoldier {

namespace {

struct MessageChoice {
    /* 0x0 */ int count;
    /* 0x4 */ const int *ids;
};
CHECK_SIZEOF(MessageChoice, 0x8);

} // namespace

/* Westopolis has no entry for 0x7F0 in any of the six languages in the three GameCube
 * releases. Selecting it still sets the radio contact bit. */
static const int s_city1RadioIds[2] = {0x7F0, 0x79E};
static const int s_city1AttackIds[2] = {0x74F, 0x79F};
static const int s_canyon1RadioIds[2] = {0x76D, 0x7A8};
static const int s_canyon1AttackIds[2] = {0x74E, 0x7A9};
static const int s_highwayRadioIds[2] = {0x76D, 0x7B2};
static const int s_highwayAttackIds[2] = {0x74E, 0x7B3};
static const int s_city2RadioIds[2] = {0x76C, 0x7BC};
static const int s_city2AttackIds[2] = {0x74F, 0x7BD};
static const int s_arkPast1RadioIds[2] = {0x76D, 0x7C6};
static const int s_arkPast1AttackIds[2] = {0x750, 0x7C7};
static const int s_ruinsRadioIds[2] = {0x76D, 0x7D0};
static const int s_ruinsAttackIds[2] = {0x74E, 0x7D1};
static const int s_skyRadioIds[2] = {0x76C, 0x7DA};
static const int s_skyAttackIds[2] = {0x74F, 0x7DB};
static const int s_arkPast2RadioIds[2] = {0x76C, 0x7E4};
static const int s_arkPast2AttackIds[2] = {0x74F, 0x7E5};
static const int s_gunsBaseRadioIds[2] = {0x76D, 0x7EE};
static const int s_gunsBaseAttackIds[2] = {0x74E, 0x7EF};
static const int s_recoveredIds[1] = {0x762};
static const int s_hinshiIds[1] = {0x758};
static const int s_targetEnteredIds[1] = {0x744};

/* In Voice::Slot order. Only the two wait types have stage-specific choices. */
static const MessageChoice s_city1Messages[Voice::SLOT_COUNT] = {
    {2, s_city1RadioIds}, {2, s_city1AttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},     {1, s_recoveredIds},
};

static const MessageChoice s_canyon1Messages[Voice::SLOT_COUNT] = {
    {2, s_canyon1RadioIds}, {2, s_canyon1AttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},       {1, s_recoveredIds},
};

static const MessageChoice s_highwayMessages[Voice::SLOT_COUNT] = {
    {2, s_highwayRadioIds}, {2, s_highwayAttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},       {1, s_recoveredIds},
};

static const MessageChoice s_city2Messages[Voice::SLOT_COUNT] = {
    {2, s_city2RadioIds}, {2, s_city2AttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},     {1, s_recoveredIds},
};

static const MessageChoice s_arkPast1Messages[Voice::SLOT_COUNT] = {
    {2, s_arkPast1RadioIds}, {2, s_arkPast1AttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},        {1, s_recoveredIds},
};

static const MessageChoice s_ruinsMessages[Voice::SLOT_COUNT] = {
    {2, s_ruinsRadioIds}, {2, s_ruinsAttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},     {1, s_recoveredIds},
};

static const MessageChoice s_skyMessages[Voice::SLOT_COUNT] = {
    {2, s_skyRadioIds}, {2, s_skyAttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},   {1, s_recoveredIds},
};

static const MessageChoice s_arkPast2Messages[Voice::SLOT_COUNT] = {
    {2, s_arkPast2RadioIds}, {2, s_arkPast2AttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},        {1, s_recoveredIds},
};

static const MessageChoice s_gunsBaseMessages[Voice::SLOT_COUNT] = {
    {2, s_gunsBaseRadioIds}, {2, s_gunsBaseAttackIds}, {1, s_targetEnteredIds},
    {1, s_hinshiIds},        {1, s_recoveredIds},
};

static const MessageChoice *GetStageMessageChoice(Voice::Slot slot) {
    switch (g_gameState.currentStage.GetStage()) {
    case Stage::City1:
        return &s_city1Messages[slot];
    case Stage::Canyon1:
        return &s_canyon1Messages[slot];
    case Stage::Highway:
        return &s_highwayMessages[slot];
    case Stage::City2:
        return &s_city2Messages[slot];
    case Stage::ARKPast1:
        return &s_arkPast1Messages[slot];
    case Stage::Ruins:
        return &s_ruinsMessages[slot];
    case Stage::Sky:
        return &s_skyMessages[slot];
    case Stage::ARKPast2:
        return &s_arkPast2Messages[slot];
    case Stage::GunsBase:
        return &s_gunsBaseMessages[slot];
    }
    return 0;
}

/* The original's RandomInt can return count when its random float rounds to 1.0f before
 * multiplication (frsp at 0x8040EC74 in USA), reading the word past the array. For s_city1RadioIds
 * that word is the first id of s_city1AttackIds, 0x74F. */
static void RequestStageMessage(Voice::Slot slot) {
    const MessageChoice *choice = GetStageMessageChoice(slot);
    if (choice) {
        int i = 0;
        if (choice->count > 1) {
            i = RandomInt(choice->count);
        }
        MessageManager::Instance()->EntryMessageRandom(choice->ids[i], 1);
    }
}

Voice::Voice() : m_requested(0) {}

Voice::~Voice() {}

void Voice::RequestOnce(Slot slot) {
    if (!(m_requested & (1u << slot))) {
        RequestStageMessage(slot);
        m_requested |= 1u << slot;
    }
}

} // namespace GunSoldier
