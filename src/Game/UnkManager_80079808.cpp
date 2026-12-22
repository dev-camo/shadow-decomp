/* Stage checkpoints and player counters. The file name follows the placeholder class
 * name. These functions use a separate 0.0f from StageManager and follow its shared
 * pointer functions in all three releases. */
#include "Game/UnkManager_80079808.h"
#include "Game/SharedConstants.h"
#include "Game/UnkGlobal_8057D6A0.h"

UnkCheckpointEntry_8016F344::UnkCheckpointEntry_8016F344() {
    field_0xC.x = 0.0f;
    field_0xC.y = 0.0f;
    field_0xC.z = 0.0f;
}

UnkCheckpoints_80178D9C::UnkCheckpoints_80178D9C() {}

UnkManager_80079808::UnkManager_80079808() {
    fn_80178C54(this, true);
}

/* Stage start sets both counts. A restart decrements the first count if it is positive
 * and restores it to 5 otherwise. */
void fn_80178C54(UnkManager_80079808 *manager, bool resetCounts) {
    fn_8016F4E8(manager);
    fn_8016F1C8(&manager->field_0x70C, lbl_805F4BF0);
    fn_80335808(&manager->field_0x724);
    for (int i = 0; i < 2; i++) {
        UnkEntry_80178B5C *entry = manager->GetEntry(i);

        fn_8016EF10(entry);
        fn_8016EF74(&entry->field_0x1C, 0);
        fn_8016F2DC(&entry->field_0x28);
        fn_8016F62C(&entry->field_0x2C);
        fn_8016F674(&entry->field_0x44, 0.0f);
        if (resetCounts) {
            fn_8016EFE8(&entry->field_0x20);
        }
    }
    if (!resetCounts) {
        if (fn_8016EF84(&manager->field_0x728[0].field_0x20) > 0) {
            fn_8016EF8C(&manager->field_0x728[0].field_0x20, -1);
        } else {
            fn_8016EF8C(&manager->field_0x728[0].field_0x20,
                        -fn_8016EF84(&manager->field_0x728[0].field_0x20));
            fn_8016EF8C(&manager->field_0x728[0].field_0x20, 5);
        }
    }
}

void fn_80178B80(UnkManager_80079808 *manager) {
    fn_8016F1C8(&manager->field_0x70C, lbl_805F4BF0);
    lbl_8057D6A0.field_0x88.field_0x8 = manager->field_0x4;
    lbl_8057D6A0.field_0x88.field_0xC = manager->field_0x8;
    if (fn_8016EF84(&manager->field_0x728[0].field_0x20) > 0) {
        fn_8016EF8C(&manager->field_0x728[0].field_0x20, -1);
    }
    for (int i = 0; i < 2; i++) {
        UnkEntry_80178B5C *entry = manager->GetEntry(i);

        fn_8016EF10(entry);
        fn_8016EF74(&entry->field_0x1C, 0);
        fn_8016F2DC(&entry->field_0x28);
        fn_8016F62C(&entry->field_0x2C);
        fn_8016F674(&entry->field_0x44, 0.0f);
    }
}

UnkEntry_80178B5C *fn_80178B5C(UnkManager_80079808 *manager, int index) {
    return manager->GetEntry(index);
}

void fn_80178B20(UnkEntry_80178B5C *entry, s32 delta) {
    fn_8016EF8C(&entry->field_0x20, fn_8016F288(&entry->field_0x28, delta));
}
