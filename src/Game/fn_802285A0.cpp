/* The character tables and their lookups (placeholder file name; see Game/fn_802285A0.h).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/fn_802285A0.h"
#include "Game/UnkGlobal_8057D6A0.h"

/* The character names, indexed like lbl_804F1834 (name inferred from the strings and from the
 * SET_CHARACTOR gadget, which shows them as its "Characotr" choices). */
static const char *s_characterNames[20] = {
    "---",      "Sonic",      "Tails",     "Knuckles",       "Amy",
    "Rouge",    "Omega",      "Vector",    "Espio",          "Maria",
    "Charmy",   "EggMonitor", "DoomsEye",  "BossSonic",      "Shadow",
    "2PYellow", "2PGunPink",  "2PGunBlue", "2PCannonOrange", "2PCannonGreen",
};

const UnkCharacterRecord_804F1834 lbl_804F1834[20] = {
    {-1, 0.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 255, 255, 255},   /* --- */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 537, 538, 0, 90, 170},     /* Sonic */
    {2, 0.9f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 531, 532, 255, 166, 25},   /* Tails */
    {2, 1.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 533, 534, 237, 25, 58},    /* Knuckles */
    {2, 0.6f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 535, 536, 244, 154, 193},  /* Amy */
    {2, 0.9f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 541, 542, 241, 114, 172},  /* Rouge */
    {2, 0.8f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 543, 544, 192, 0, 0},      /* Omega */
    {2, 0.8f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 545, 546, 0, 128, 0},      /* Vector */
    {2, 1.0f, 0, 1, 1, 0, 0.0f, 0.0f, 0.0f, 547, 548, 0, 128, 128},    /* Espio */
    {2, 0.4f, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 35, 36, 255, 255, 255},    /* Maria */
    {2, 0.0f, 0, 0, 0, 0, 25.0f, 10.0f, 15.0f, 35, 36, 255, 255, 255}, /* Charmy */
    {0, 0.0f, 0, 0, 0, 0, 50.0f, 10.0f, 80.0f, 35, 36, 255, 255, 255}, /* EggMonitor */
    {0, 0.0f, 0, 0, 0, 0, 50.0f, 10.0f, 80.0f, 35, 36, 255, 255, 255}, /* DoomsEye */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 537, 538, 0, 90, 170},     /* BossSonic */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* Shadow */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PYellow */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PGunPink */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PGunBlue */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PCannonOrange */
    {2, 1.0f, 1, 1, 1, 0, 0.0f, 0.0f, 0.0f, 35, 36, 127, 64, 0},       /* 2PCannonGreen */
};

const char *fn_802285D4(int index) {
    return s_characterNames[index];
}

int fn_802285A0(int character) {
    int id = lbl_804F1834[character].field_0x0;

    /* The EggMonitor gets id 2 while lbl_8057D6A0.field_0xA8.field_0x0 is 402, the
     * value NpcEggMonitor's constructor also tests (meaning unknown). */
    if (character == CHARACTER_EGG_MONITOR && lbl_8057D6A0.field_0xA8.field_0x0 == 402) {
        id = 2;
    }
    return id;
}
