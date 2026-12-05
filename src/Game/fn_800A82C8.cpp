/* The player's 120-record history ring. The original filename and the ring's class name are
 * unknown. */
#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkGlobal_8057D6A0.h"

void UnkPlayerRecord_80078CEC::fn_800A849C(Player::PlayerBase *player) {
    field_0x0 = player->field_0xB8;
    field_0xC = player->m_position;
    field_0x18 = player->field_0x18;
    field_0x24 = player->field_0x24;
    field_0x30 = player->field_0x1C8;
    field_0x3C = fn_800796DC(player);
    field_0x48 = player->m_rotation;
    boost::shared_ptr<Player::Behavior::Behavior> behavior(fn_80074200(player->field_0x22C));
    field_0x54 = behavior.get() != 0 ? behavior->m_name : "";
    field_0x58.fn_80095364(player->field_0xA8);
    field_0x64 = player->field_0xA4;
    field_0x68 = lbl_8057D6A0.field_0x90;
    field_0x6C = *player->field_0x60;
}

UnkPlayerRecord_80078CEC::UnkPlayerRecord_80078CEC() : field_0x48(0.0f, 0.0f, 0.0f) {}

UnkPlayerHistory_800A83D0::UnkPlayerHistory_800A83D0(Player::PlayerBase *player)
    : field_0x0(player), field_0x8(0), field_0xC(0), field_0x10(0.0f), field_0x14(0),
      field_0x18(120) {
    field_0x4 = new UnkPlayerRecord_80078CEC[120];
    field_0x1C = 0;
}

UnkPlayerRecord_80078CEC::~UnkPlayerRecord_80078CEC() {}

UnkPlayerHistory_800A83D0::~UnkPlayerHistory_800A83D0() {
    delete[] field_0x4;
}

void UnkPlayerHistory_800A83D0::fn_800A82EC() {
    ++field_0x8;
    if (field_0x8 >= 120) {
        field_0x8 = 0;
    }
    field_0x4[field_0x8].fn_800A849C(field_0x0);
}

void UnkPlayerHistory_800A83D0::fn_800A82E8() {}

UnkPlayerRecord_80078CEC *UnkPlayerHistory_800A83D0::fn_800A82C8(int index) {
    index = field_0x8 - index;
    if (index < 0) {
        index += 120;
    }
    return &field_0x4[index];
}
