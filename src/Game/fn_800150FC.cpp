/* Motion/pack allocator-hook and MatrixStack lifecycle unit (behaviour inferred; original class
 * name unknown). Definitions are in reverse address order (deferred inlining emits last-defined
 * first). */
#include "Game/UnkFileManager_800371D8.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_8041116C_matrix_stack.h"
#include "Game/fn_8042_name_registry.h"

extern "C" {
/* Zero-initialized allocation from the game's kind-tagged allocator (freed via fn_80049B34). */
void *fn_80049B60(unsigned long count, unsigned long size, int kind);

static void *fn_80015320(unsigned long size) {
    return fn_80049B90(size, 1);
}

static void *fn_800152FC(unsigned long count, unsigned long size) {
    return fn_80049B60(count, size, 1);
}

static void *fn_800152D8(unsigned long size) {
    return fn_80049B90(size, 2);
}

static void *fn_800152B4(unsigned long count, unsigned long size) {
    return fn_80049B60(count, size, 2);
}

static void fn_80015294(void *block) {
    fn_80049B34(block);
}
}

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

UnkMotionSystem_800151EC::UnkMotionSystem_800151EC() {
    fn_804110EC(fn_80015320, fn_800152FC, fn_80015294);
    fn_804116F8(new MatrixStack(100));
    fn_80420C50();
    fn_804107C0(0x80, 0xA00, 0x100, 0x1400);
    fn_804110EC(fn_800152D8, fn_800152B4, fn_80015294);
    fn_804211D4(1);
}

UnkMotionSystem_800151EC::~UnkMotionSystem_800151EC() {
    fn_804110EC(fn_80015320, fn_800152FC, fn_80015294);
    fn_80410774();
    fn_80420C30();
    delete lbl_805F13A8;
    fn_804116F8(0);
    fn_804110EC(0, 0, 0);
}

void UnkMotionSystem_800151EC::fn_800150FC(int kind) {
    switch (kind) {
    case 1:
        fn_804110EC(fn_80015320, fn_800152FC, fn_80015294);
        break;
    default:
        fn_804110EC(fn_800152D8, fn_800152B4, fn_80015294);
        break;
    }
}
