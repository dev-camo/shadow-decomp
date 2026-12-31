#ifndef GAME_PLAYER_WAITACTTYPES_H
#define GAME_PLAYER_WAITACTTYPES_H

/* Moving in the PS2 release (SLUS-21261) stores the index as a byte at 0x4A42D4 and
 * 0x4A42D8. The GameCube uses a word. The random point uses point 0's action settings.
 * Both enum names and their values are inferred from the placement labels and AI. */
enum WaitActPointIndex {
    WAIT_ACT_POS0 = 0,
    WAIT_ACT_POS1 = 1,
    WAIT_ACT_POS2 = 2,
    WAIT_ACT_RANDOM_POS = 3
};

/* GunRobot and EggPawn store the placement value as a word. Their PS2 getters read
 * a byte at 0x47FFC4 and 0x48EE64. */
enum WaitActMoveType {
    WAIT_ACT_MOVE_STAND = 0,
    WAIT_ACT_MOVE_LINEAR = 1,
    WAIT_ACT_MOVE_TRIANGLE = 2,
    WAIT_ACT_MOVE_RANDOM = 3
};

#endif
