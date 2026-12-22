#ifndef GAME_TPERFOMANCE_H
#define GAME_TPERFOMANCE_H

/* GameSystem stores the measured frame time in seconds, or the fixed time when set,
 * without applying the limits used for task updates. This is the only access in the
 * GameCube releases. The name is inferred. */
extern float g_unclampedFrameTime;

#endif
