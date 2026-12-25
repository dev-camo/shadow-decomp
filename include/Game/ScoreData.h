#ifndef GAME_SCOREDATA_H
#define GAME_SCOREDATA_H

#include "boost/shared_ptr.hpp"

class CharInfo;

/* What gives a character points: the numbers of the rows in common/ScoreData.bin. The names are
 * those of the rows' labels in that file (two labels are misspelt there, "ParkBonusBallon" and
 * "BkGiantHanmer"); the name of the type and the spelling of the enumerators are inferred. The type
 * is an enumeration because the PS2 release (SLUS-21261) passes and stores the number as one byte
 * (0x4D2E54, 0x54F5E4) and the GameCube releases as a word. */
enum ScoreId {
    SCORE_RING = 0x00,
    SCORE_RING_GHOST = 0x01,
    SCORE_SCATTERING_RING = 0x02,
    SCORE_BONUS_RING = 0x03,
    SCORE_ITEM_BOX_RING_5 = 0x04,
    SCORE_ITEM_BOX_RING_10 = 0x05,
    SCORE_ITEM_BOX_RING_20 = 0x06,
    SCORE_ITEM_BOX_BLANK = 0x07,
    SCORE_ITEM_BOX_OTHER = 0x08,
    SCORE_CONTAINER_GUN = 0x09,
    SCORE_CONTAINER_HARD_GUN = 0x0A,
    SCORE_CONTAINER_BK = 0x0B,
    SCORE_CONTAINER_HARD_BK = 0x0C,
    SCORE_CONTAINER_EGG = 0x0D,
    SCORE_CONTAINER_HARD_EGG = 0x0E,
    SCORE_CONTAINER_WEAPON = 0x0F,
    SCORE_CONTAINER_WEAPON_SPECIAL = 0x10,
    SCORE_BOMB = 0x11,
    SCORE_BATTERY_ARMY = 0x12,
    SCORE_BATTERY_BLACK_KILLER = 0x13,
    SCORE_BREAK_OBJ_GUN = 0x14,
    SCORE_BREAK_OBJ_BK = 0x15,
    SCORE_FRUIT = 0x16,
    SCORE_BLAST_OBJ = 0x17,
    SCORE_SECRET_KEY = 0x18,
    SCORE_ENERGY_CORE_DARK = 0x19,
    SCORE_ENERGY_CORE_HERO = 0x1A,
    SCORE_FIRE = 0x1B,
    SCORE_BK_GAS_TOUCH = 0x1C,
    SCORE_BK_GAS_BREATHE = 0x1D,
    SCORE_TECHNIC_COLLISION = 0x1E,
    SCORE_CAPTURE_CAGE = 0x1F,
    SCORE_HEALING_UNIT = 0x20,
    SCORE_CONTAINER_EGG_SPECIFIC = 0x21,
    SCORE_CONTAINER_HARD_EGG_SPECIFIC = 0x22,
    SCORE_STAGE_BREAK_OBJ = 0x23,
    SCORE_STAGE_BREAK_OBJ_HARD = 0x24,
    SCORE_STAGE_BREAK_OBJ_BK = 0x25,
    SCORE_STAGE_BREAK_OBJ_BK_HARD = 0x26,
    SCORE_UNKNOWN = 0x27,
    SCORE_MISSION_OBJ_HERO = 0x28,
    SCORE_MISSION_OBJ_DARK = 0x29,
    SCORE_PARK_BALLOON = 0x2A,
    SCORE_PARK_BONUS_BALLOON = 0x2B,
    SCORE_PARK_EGG_BALLOON = 0x2C,
    SCORE_PARK_GHOST = 0x2D,
    SCORE_PARK_CREAM = 0x2E,
    SCORE_PARK_CHAO = 0x2F,
    SCORE_PARK_MONSTER = 0x30,
    SCORE_ELEC_GUN_SECURITY = 0x31,
    SCORE_ELEC_EGG_SECURITY = 0x32,
    SCORE_ELEC_GUN_SECURITY_SPECIFIC = 0x33,
    SCORE_ELEC_EGG_SECURITY_SPECIFIC = 0x34,
    SCORE_ELEC_BOMB = 0x35,
    SCORE_CITY_BIG_BOMB = 0x36,
    SCORE_CITY_SMALL_BOMB_1 = 0x37,
    SCORE_CITY_SMALL_BOMB_2 = 0x38,
    SCORE_CITY_HELICOPTER = 0x39,
    SCORE_CITY_TRACK = 0x3A,
    SCORE_CITY_BK_TANK = 0x3B,
    SCORE_CITY_GUN_STATION = 0x3C,
    SCORE_JUNGLE_EGG_BALLOON = 0x3D,
    SCORE_JUNGLE_VINE = 0x3E,
    SCORE_CANYON_TORNADO_OBJ = 0x3F,
    SCORE_CANYON_STONE_POLE = 0x40,
    SCORE_CANYON_STONE_STATUE = 0x41,
    SCORE_CANYON_POWER_DEVICE = 0x42,
    SCORE_CANYON_EGG_BATTLE_FLEET = 0x43,
    SCORE_CANYON_EGG_MOTHER_FLEET = 0x44,
    SCORE_BASE_ESCAPE_SHIP = 0x45,
    SCORE_BASE_BK_BATTLE_SHIP = 0x46,
    SCORE_ARK_DEFENSE_SYSTEM = 0x47,
    SCORE_ARK_DEFENSE_SHIELD = 0x48,
    SCORE_ARK_METEOR_SMALL = 0x49,
    SCORE_ARK_METEOR = 0x4A,
    SCORE_ARK_CANNON = 0x4B,
    SCORE_ARK_GLASS_MONITOR = 0x4C,
    SCORE_DOOM_BA_MINE = 0x4D,
    SCORE_DOOM_BA_GUN_SHIP = 0x4E,
    SCORE_GUN_SOLDIER = 0x4F,
    SCORE_GUN_SOLDIER_SHIELD = 0x50,
    SCORE_GUN_BEETLE = 0x51,
    SCORE_GUN_BEETLE_G = 0x52,
    SCORE_GUN_ROBOT_A = 0x53,
    SCORE_GUN_ROBOT_B = 0x54,
    SCORE_GUN_BIGFOOT_A = 0x55,
    SCORE_GUN_BIGFOOT_B = 0x56,
    SCORE_GUN_RECOVERY = 0x57,
    SCORE_BK_SOLDIER = 0x58,
    SCORE_BK_SOLDIER_SHIELD = 0x59,
    SCORE_BK_WING_SMALL = 0x5A,
    SCORE_BK_WING_LARGE = 0x5B,
    SCORE_BK_WORM = 0x5C,
    SCORE_BK_GIANT = 0x5D,
    SCORE_BK_GIANT_HAMMER = 0x5E,
    SCORE_BK_LARVA = 0x5F,
    SCORE_BK_NINJA = 0x60,
    SCORE_BK_CHAOS = 0x61,
    SCORE_BK_RECOVERY = 0x62,
    SCORE_EGG_PAWN = 0x63,
    SCORE_EGG_PAWN_SHIELD = 0x64,
    SCORE_EGG_PIERROT_BALL = 0x65,
    SCORE_EGG_PIERROT_BODY = 0x66,
    SCORE_EGG_SHADOW_ANDROID = 0x67,
    SCORE_EGG_RECOVERY = 0x68,
    SCORE_EGG_PAWN_SPECIFIC = 0x69,
    SCORE_EGG_PAWN_SHIELD_SPECIFIC = 0x6A,
    SCORE_EGG_PIERROT_BALL_SPECIFIC = 0x6B,
    SCORE_EGG_PIERROT_BODY_SPECIFIC = 0x6C,
    SCORE_EGG_SHADOW_ANDROID_SPECIFIC = 0x6D,
    SCORE_EGG_RECOVERY_SPECIFIC = 0x6E,
    SCORE_BOSS = 0x6F,
    SCORE_GUN_BOSS_DAMAGE = 0x70,
    SCORE_BK_BOSS_DAMAGE = 0x71,
    SCORE_EGG_BOSS_DAMAGE = 0x72
};

/* Loads common/ScoreData.bin, which a stage does when it starts (name inferred). When the file
 * cannot be loaded, the table of an earlier call stays in use. A second call without
 * UnloadScoreData leaks the first table and its file. */
void LoadScoreData();

/* Frees the table and the file (name inferred). The pointer to the rows is not cleared, so AddScore
 * must not be called with a row until the file has been loaded again. */
void UnloadScoreData();

/* Gives a character the points and the gauge energy of a row: sends it a ScoreCommand with the
 * row's five numbers. Returns false for SCORE_UNKNOWN, which does nothing, and true otherwise. The
 * return type follows the North American Xbox release, which sets only the low byte (0x5C4DC,
 * 0x5C4B9). charInfo must not be null; the name is inferred. */
bool AddScore(const boost::shared_ptr<CharInfo> &charInfo, ScoreId id);

#endif
