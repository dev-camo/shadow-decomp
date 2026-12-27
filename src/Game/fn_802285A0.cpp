/* The character tables and their lookups (placeholder file name; see Game/fn_802285A0.h).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/fn_802285A0.h"
#include "Game/GameState.h"
#include "Game/MissionType.h"

/* The character names, indexed like g_characterTable (name inferred from the strings and from the
 * SET_CHARACTOR gadget, which shows them as its "Characotr" choices). */
static const char *s_characterNames[20] = {
    "---",      "Sonic",      "Tails",     "Knuckles",       "Amy",
    "Rouge",    "Omega",      "Vector",    "Espio",          "Maria",
    "Charmy",   "EggMonitor", "DoomsEye",  "BossSonic",      "Shadow",
    "2PYellow", "2PGunPink",  "2PGunBlue", "2PCannonOrange", "2PCannonGreen",
};

const CharacterRecord g_characterTable[20] = {
    {-1, 0.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 255, 255, 255},              /* --- */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 537, 538, 0, 90, 170},     /* Sonic */
    {MISSION_HERO, 0.9f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 531, 532, 255, 166, 25},   /* Tails */
    {MISSION_HERO, 1.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 533, 534, 237, 25, 58},    /* Knuckles */
    {MISSION_HERO, 0.6f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 535, 536, 244, 154, 193},  /* Amy */
    {MISSION_HERO, 0.9f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 541, 542, 241, 114, 172},  /* Rouge */
    {MISSION_HERO, 0.8f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 543, 544, 192, 0, 0},      /* Omega */
    {MISSION_HERO, 0.8f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 545, 546, 0, 128, 0},      /* Vector */
    {MISSION_HERO, 1.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 547, 548, 0, 128, 128},    /* Espio */
    {MISSION_HERO, 0.4f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 35, 36, 255, 255, 255},    /* Maria */
    {MISSION_HERO, 0.0f, 0, 0, 0, 0, 25.0f, 10.0f, 15.0f, 35, 36, 255, 255, 255}, /* Charmy */
    {MISSION_DARK, 0.0f, 0, 0, 0, 0, 50.0f, 10.0f, 80.0f, 35, 36, 255, 255, 255}, /* EggMonitor */
    {MISSION_DARK, 0.0f, 0, 0, 0, 0, 50.0f, 10.0f, 80.0f, 35, 36, 255, 255, 255}, /* DoomsEye */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 537, 538, 0, 90, 170},     /* BossSonic */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* Shadow */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PYellow */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PGunPink */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PGunBlue */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0}, /* 2PCannonOrange */
    {MISSION_HERO, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0}, /* 2PCannonGreen */
};

const char *GetCharacterName(int kind) {
    return s_characterNames[kind];
}

int GetCharacterMission(int character) {
    int mission = g_characterTable[character].mission;

    /* The EggMonitor belongs to the hero mission while g_gameState.currentStage.stageNumber is 402,
     * the value NpcEggMonitor's constructor also tests (meaning unknown). */
    if (character == CHARACTER_EGG_MONITOR && g_gameState.currentStage.stageNumber == 402) {
        mission = MISSION_HERO;
    }
    return mission;
}
