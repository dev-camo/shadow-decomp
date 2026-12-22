#ifndef GAME_UNKMOTIONSYSTEM_800151EC_H
#define GAME_UNKMOTIONSYSTEM_800151EC_H

#include "Game/Singleton.h"

/* Initializes and tears down the motion/pack allocator hooks, the MatrixStack and the name/motion
 * playback subsystems (placeholder name after its constructor; the class has no RTTI).
 * Note: during construction, MatrixStack(100) allocates its backing matrix array without a null
 * check and immediately initializes the first entry, so allocation failure is unchecked there.
 * On teardown, delete lbl_805F13A8 calls MatrixStack::~MatrixStack(), which checks for null. */
class UnkMotionSystem_800151EC : public Sonicteam::System::Singleton<UnkMotionSystem_800151EC> {
  public:
    UnkMotionSystem_800151EC();
    ~UnkMotionSystem_800151EC();
    void fn_800150FC(int kind);
};

#endif
