/* The resources that all car kinds share (see Game/fn_801B982C.h). Original file name unknown:
 * the file has its own .rodata and .bss after Game/TVehicleCar.cpp's (the table starts at USA
 * (GUPE8P) 0x804CE270, eight-byte aligned after the car's last string). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/fn_801B982C.h"

#include "Game/ResourceManager.h"
#include "Game/ResourceRequest.h"

Unk801B8828::Unk801B8828() {
    m_loaded = false;
}

bool Unk801B8828::fn_801B98F0() {
    if (m_loaded) {
        return false;
    }

    RequestResourceByIndex(0x64, REQUEST_FILE);
    RequestResourceByIndex(0x5E, REQUEST_FILE);
    m_loaded = true;
    return true;
}

void Unk801B8828::fn_801B98E4() {
    m_loaded = false;
}

const UnkModelCommand_804CD558 *Unk801B8828::fn_801B982C(int index, int slot) {
    static const UnkModelCommand_804CD558 lbl_804CE270[4][6] = {
        {{14, 0, 7}, {15, 1, 8}, {16, 2, 9}, {17, 3, 10}, {18, 4, 11}, {19, 5, 12}},
        {{14, 0, 7}, {15, 1, 8}, {16, 2, 9}, {17, 3, 10}, {18, 4, 11}, {19, 5, 12}},
        {{14, 0, 7}, {15, 1, 8}, {16, 2, 9}, {17, 3, 10}, {18, 4, 11}, {19, 5, 12}},
        {{26, 3, 14}, {28, 4, 16}, {31, 7, 19}, {32, 8, 20}, {33, 9, 21}, {34, 10, 22}},
    };
    static UnkModelCommand_804CD558 s_motions;

    s_motions = lbl_804CE270[index][slot];

    u32 base;
    if (index == 3) {
        base = ResourceManager::Instance()->GetMotionId(RESOURCE_VEHICLE, 0x5E);
    } else {
        base = ResourceManager::Instance()->GetMotionId(RESOURCE_VEHICLE, 0x64);
    }

    s_motions.field_0x0 += base;
    s_motions.field_0x4 += base;
    s_motions.field_0x8 += base;
    return &s_motions;
}
