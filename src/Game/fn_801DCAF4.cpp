#include "Game/UnkCharInfoTable_800DDF20.h"

#include <cstring>

UnkCharInfoNode_801DCB14::UnkCharInfoNode_801DCB14() : next(0), prev(0) {}

UnkCharInfoTable_800DDF20::UnkCharInfoTable_800DDF20() {
    std::memset(field_0x0, 0, sizeof(field_0x0));
    std::memset(field_0x1000, 0, sizeof(field_0x1000));
    for (int i = 0; i < 8; ++i) {
        field_0x1000[i].prev = &field_0x1000[i];
    }
}

UnkCharInfoNode_801DCB14::~UnkCharInfoNode_801DCB14() {}

UnkCharInfoTable_800DDF20::~UnkCharInfoTable_800DDF20() {}

bool fn_801DCD8C(UnkCharInfoTable_800DDF20 *table, boost::shared_ptr<CharInfo> charInfo) {
    UnkCharInfoFreeSlot_801DCC28 slot = table->fn_801DCC28(table->field_0x0, 256);
    if (slot.node != 0) {
        slot.node->charInfo = charInfo;
        charInfo->m_nodeIndex = slot.index;
        UnkCharInfoNode_801DCB14 *head = &table->field_0x1000[charInfo->GetCategory()];
        UnkCharInfoNode_801DCB14 *tail = head->prev;
        tail->next = slot.node;
        slot.node->prev = tail;
        slot.node->next = 0;
        head->prev = slot.node;
        return true;
    }
    return false;
}

void UnkCharInfoNode_801DCB14::fn_801DCD6C() {
    charInfo.reset();
}

void fn_801DCCF4(UnkCharInfoTable_800DDF20 *table, boost::shared_ptr<CharInfo> charInfo) {
    UnkCharInfoNode_801DCB14 *node = &table->field_0x0[charInfo->m_nodeIndex];
    if (node->next != 0) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    } else {
        node->prev->next = 0;
        UnkCharInfoNode_801DCB14 *head = &table->field_0x1000[charInfo->GetCategory()];
        head->prev = node->prev;
    }
    node->fn_801DCD6C();
}

void fn_801DCCA8(UnkCharInfoTable_800DDF20 *table) {
    for (int i = 0; i < 256; ++i) {
        table->field_0x1080[i].charInfo.reset();
    }
}

UnkCharInfoFreeSlot_801DCC28 UnkCharInfoTable_800DDF20::fn_801DCC28(UnkCharInfoNode_801DCB14 *nodes,
                                                                    int count) {
    UnkCharInfoFreeSlot_801DCC28 result = {0, 0};
    for (int i = 0; i < count; ++i, ++nodes) {
        if (nodes->fn_801DCAF4()) {
            result.node = nodes;
            result.index = i;
            return result;
        }
    }
    return result;
}

UnkCharInfoNode_801DCB14 *fn_801DCB14(UnkCharInfoTable_800DDF20 *table, CharInfo::Id id) {
    UnkCharInfoNode_801DCB14 *node = table->field_0x0;
    int count = 0;
    for (int i = 0; i < 256; ++i, ++node) {
        if (!node->fn_801DCAF4()) {
            boost::shared_ptr<CharInfo> info = node->charInfo.lock();
            if (id == info->GetId()) {
                if (count > 0) {
                    table->field_0x1080[count].charInfo = node->charInfo;
                    table->field_0x1080[count].prev = &table->field_0x1080[count - 1];
                    table->field_0x1080[count].next = 0;
                    table->field_0x1080[count - 1].next = &table->field_0x1080[count];
                } else {
                    table->field_0x1080[count].charInfo = node->charInfo;
                    table->field_0x1080[count].prev = 0;
                    table->field_0x1080[count].next = 0;
                }
                count++;
            }
        }
    }
    if (count > 0) {
        return &table->field_0x1080[0];
    }
    return 0;
}

bool UnkCharInfoNode_801DCB14::fn_801DCAF4() const {
    return charInfo.expired();
}
