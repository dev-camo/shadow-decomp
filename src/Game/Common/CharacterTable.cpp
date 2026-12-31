/* The character tables and their lookups (file name inferred from g_characterTable and
 * s_characterNames; see CharacterTable.h). Standalone translation unit: in the North American
 * Xbox release, GetCharacterName (0x91B30) and GetCharacterMission (0x91B60) sit at
 * 0x91B30-0x91B85 with .rdata (0x449D60-0x44A1AF) bracketed by 0.0001f constants at 0x449D58 and
 * 0x44A1B0 and s_characterNames in .data (0x4EE608-0x4EE657), separate from GrindGadget and
 * EffectLocusUSA; in the PS2 release (SLUS-21261), the character strings (0x83D020-0x83D107) and
 * table (0x83D110-0x83D47F) are followed by eight zero bytes and the "SetCloseWall" literal at
 * 0x83D488 (pointed to by 0x7CB4E0) while "EffectLocusUSA" is at 0x80782E. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharacterTable.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/GameState/GameState.h"

/* The character names, indexed like g_characterTable (name inferred from the strings and from the
 * SET_CHARACTOR gadget, which shows them as its "Characotr" choices). */
static const char *s_characterNames[20] = {
    "---",      "Sonic",      "Tails",     "Knuckles",       "Amy",
    "Rouge",    "Omega",      "Vector",    "Espio",          "Maria",
    "Charmy",   "EggMonitor", "DoomsEye",  "BossSonic",      "Shadow",
    "2PYellow", "2PGunPink",  "2PGunBlue", "2PCannonOrange", "2PCannonGreen",
};

const CharacterRecord g_characterTable[20] = {
    {Mission::Type::None, 0.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 255, 255, 255}, /* --- */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_S,
     COMMON_EFFECT_JUMP_BALL_B_S, 0, 90, 170}, /* Sonic */
    {Mission::Type::Hero, 0.9f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_T,
     COMMON_EFFECT_JUMP_BALL_B_T, 255, 166, 25}, /* Tails */
    {Mission::Type::Hero, 1.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_K,
     COMMON_EFFECT_JUMP_BALL_B_K, 237, 25, 58}, /* Knuckles */
    {Mission::Type::Hero, 0.6f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_A,
     COMMON_EFFECT_JUMP_BALL_B_A, 244, 154, 193}, /* Amy */
    {Mission::Type::Hero, 0.9f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_R,
     COMMON_EFFECT_JUMP_BALL_B_R, 241, 114, 172}, /* Rouge */
    {Mission::Type::Hero, 0.8f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_O,
     COMMON_EFFECT_JUMP_BALL_B_O, 192, 0, 0}, /* Omega */
    {Mission::Type::Hero, 0.8f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_V,
     COMMON_EFFECT_JUMP_BALL_B_V, 0, 128, 0}, /* Vector */
    {Mission::Type::Hero, 1.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_E,
     COMMON_EFFECT_JUMP_BALL_B_E, 0, 128, 128}, /* Espio */
    {Mission::Type::Hero, 0.4f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 255, 255, 255}, /* Maria */
    {Mission::Type::Hero, 0.0f, 0, 0, 0, 0, 25.0f, 10.0f, 15.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 255, 255, 255}, /* Charmy */
    {Mission::Type::Dark, 0.0f, 0, 0, 0, 0, 50.0f, 10.0f, 80.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 255, 255, 255}, /* EggMonitor */
    {Mission::Type::Dark, 0.0f, 0, 0, 0, 0, 50.0f, 10.0f, 80.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 255, 255, 255}, /* DoomsEye */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A_S,
     COMMON_EFFECT_JUMP_BALL_B_S, 0, 90, 170}, /* BossSonic */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 127, 64, 0}, /* Shadow */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 127, 64, 0}, /* 2PYellow */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 127, 64, 0}, /* 2PGunPink */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 127, 64, 0}, /* 2PGunBlue */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 127, 64, 0}, /* 2PCannonOrange */
    {Mission::Type::Hero, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, COMMON_EFFECT_JUMP_BALL_A,
     COMMON_EFFECT_JUMP_BALL_B, 127, 64, 0}, /* 2PCannonGreen */
};

const char *GetCharacterName(int kind) {
    return s_characterNames[kind];
}

Mission::Type::Id GetCharacterMission(int character) {
    Mission::Type::Id mission = g_characterTable[character].mission;

    /* The EggMonitor belongs to the hero mission while g_gameState.currentStage.stageNumber is 402,
     * the value NpcEggMonitor's constructor also tests (meaning unknown). */
    if (character == CHARACTER_EGG_MONITOR && g_gameState.currentStage.stageNumber == 402) {
        mission = Mission::Type::Hero;
    }
    return mission;
}
