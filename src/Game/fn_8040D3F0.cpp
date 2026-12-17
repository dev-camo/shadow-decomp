/* Keyboard manager and its two records (file name and member roles inferred). The
 * constructor assigns the index and owner after both records have been constructed. */
#include "Game/fn_8040D608.h"
#include "Game/PeripheralManagerImp.h"

Fn8040D608Object::Fn8040D608Object()
    : field_0x0(0), field_0x2(0), field_0x4(0xFFFF), field_0x8(0), field_0xC(4), field_0x10(30),
      field_0x14(0), field_0x18(0) {}

Fn8040D594Object::Fn8040D594Object() {
    for (int i = 0; i < 2; ++i) {
        field_0x0[i].field_0x1 = i;
        field_0x0[i].field_0x2C = this;
    }
}

Fn8040D608Object::~Fn8040D608Object() {}

Fn8040D594Object::~Fn8040D594Object() {}

Fn8040D608Object *Fn8040D594Object::fn_8040D4AC(unsigned int index) {
    return &field_0x0[index];
}

void Fn8040D594Object::fn_8040D3F0(
    std::auto_ptr<Sonicteam::System::Peripheral::IKeyboardManagerImp> manager) {
    field_0x60 = manager;
}
