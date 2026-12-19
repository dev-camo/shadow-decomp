#ifndef GAME_UNKMOTIONSYSTEM_800151EC_H
#define GAME_UNKMOTIONSYSTEM_800151EC_H

/* Original name unknown; initializes and tears down the motion/pack allocator hooks, MatrixStack
 * singleton, and name/motion playback subsystems (the sole recovered caller fn_80170234 constructs
 * it lazily as a function-local static registered with __register_global_object).
 * Note: during construction, MatrixStack(100) allocates its backing matrix array without a null
 * check and immediately initializes the first entry, so allocation failure is unchecked there.
 * On teardown, delete lbl_805F13A8 calls MatrixStack::~MatrixStack(), which checks for null. */
class UnkMotionSystem_800151EC {
  public:
    UnkMotionSystem_800151EC();
    ~UnkMotionSystem_800151EC();
    void fn_800150FC(int kind);
};

/* The pointer fn_80170234 caches (placeholder name; defined with the data of an earlier file, USA
 * (GUPE8P) 0x805EDFF8). */
extern UnkMotionSystem_800151EC *lbl_805EDFF8;

/* Returns the motion system, which CreateStatic<UnkMotionSystem_800151EC>::Create (Game/Singleton.h)
 * constructs on the first call. */
extern "C" UnkMotionSystem_800151EC *fn_80170234(void);

#endif
