/* Pad manager and entry lifetimes (file boundary inferred). */
#include "Game/fn_8040D8DC.h"
#include "Game/PeripheralManagerImp.h"

Fn8040DB6CEntry::Fn8040DB6CEntry() : field_0x28(1) {}

UnkEntryArray_8040DC5C::UnkEntryArray_8040DC5C() : field_0xB0(0) {}

Fn8040DB6CEntry::~Fn8040DB6CEntry() {}

UnkEntryArray_8040DC5C::~UnkEntryArray_8040DC5C() {}

unsigned int UnkEntryArray_8040DC5C::fn_8040DB78() const {
    return field_0xB0;
}

Fn8040DB6CEntry *UnkEntryArray_8040DC5C::fn_8040DB6C(unsigned int index) {
    return &m_entries[index];
}
