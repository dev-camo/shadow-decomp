#ifndef GAME_STAGE_STAGEEFFECTID_H
#define GAME_STAGE_STAGEEFFECTID_H

/* The effects of the stages' files (stgNNNN/stgNNNN_fx.one) that the gadgets ask for by number
 * (PlayStageEffect). Each file has its own numbers, so a number counts only in the stages named
 * above it. Those are the stages in whose set files the gadget stands; the BK_TANK is in no set
 * file, but only the file of stage 202 has its effects. The numbers and names are those of the
 * records in the file's .EFD entry, and the names are formed like those in CommonEffectId.h. That
 * they were an enumeration is inferred. */
enum StageEffectId {
    /* Stage 100 */
    STAGE_EFFECT_CHAOS_EMERALD = 0xC,

    /* Stage 202. BARIIAR and BARRIAR stand for "barrier". */
    STAGE_EFFECT_BK_TANK_ALWAYS_FX = 0x11,
    STAGE_EFFECT_BARIIAR = 0x12,
    STAGE_EFFECT_TANK_BARRIAR_BRK_BIG = 0x13,
    STAGE_EFFECT_BARIIAR_RED = 0x63,
    STAGE_EFFECT_TANK_BARRIAR_BRK_RED = 0x64,
    STAGE_EFFECT_HOVER = 0x6F,
    STAGE_EFFECT_QUICK_MOVE = 0x70,
    STAGE_EFFECT_TANK_BARRIAR_BRK = 0x71,
    STAGE_EFFECT_BREAK_EFFECT_1 = 0x7F,

    /* Stage 300 */
    STAGE_EFFECT_BLUE_FIRE_MIDIUM = 0x19,
    STAGE_EFFECT_BLUE_FIRE_LARGE = 0x1E,

    /* Stages 300 and 310 */
    STAGE_EFFECT_GHOST_EXP = 0xE,

    /* Stages 301 and 404 */
    STAGE_EFFECT_FIREBALL_EXP = 0x1A,

    /* Stage 301 */
    STAGE_EFFECT_SPORE_SERV_ONESHOT = 0x33,

    /* Stage 302 */
    STAGE_EFFECT_BALLOON_RED = 0x13,
    STAGE_EFFECT_BALLOON_YELLOW = 0x19,
    STAGE_EFFECT_BALLOON_PURPLE = 0x1F,

    /* Stage 503 */
    STAGE_EFFECT_GRAVITY_HIT = 0xE,

    /* Stages 503 and 603 */
    STAGE_EFFECT_CITY_LASER_PRE = 0x27,

    /* Stage 600 */
    STAGE_EFFECT_TARGET_1 = 0x6A,
    STAGE_EFFECT_TARGET_2 = 0x6F,

    /* Stages 200, 403, 501, 600, 602 and 604 */
    STAGE_EFFECT_LASEER_FX = 0x4D
};

#endif
