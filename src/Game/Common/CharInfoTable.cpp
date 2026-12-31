/* CharInfoTable: the table of the character infos that other objects look up by their id. The class
 * has no RTTI; its name is inferred, and the file's name follows from it. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */

#include "Game/Common/CharInfoTable.h"

#include <cstring>

CharInfoNode::CharInfoNode() : next(0), prev(0) {}

CharInfoTable::CharInfoTable() {
    std::memset(m_nodes, 0, sizeof(m_nodes));
    std::memset(m_categoryLists, 0, sizeof(m_categoryLists));
    for (int i = 0; i < 8; ++i) {
        m_categoryLists[i].prev = &m_categoryLists[i];
    }
}

CharInfoNode::~CharInfoNode() {}

CharInfoTable::~CharInfoTable() {}

bool CharInfoTable::Add(boost::shared_ptr<CharInfo> charInfo) {
    CharInfoFreeNode freeNode = FindFreeNode(m_nodes, 256);
    if (freeNode.node) {
        freeNode.node->charInfo = charInfo;
        charInfo->m_nodeIndex = freeNode.index;
        CharInfoNode *head = &m_categoryLists[charInfo->GetCategory()];
        CharInfoNode *tail = head->prev;
        tail->next = freeNode.node;
        freeNode.node->prev = tail;
        freeNode.node->next = 0;
        head->prev = freeNode.node;
        return true;
    }
    return false;
}

inline void CharInfoNode::Clear() {
    charInfo.reset();
}

void CharInfoTable::Remove(boost::shared_ptr<CharInfo> charInfo) {
    CharInfoNode *node = &m_nodes[charInfo->m_nodeIndex];
    if (node->next) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    } else {
        node->prev->next = 0;
        CharInfoNode *head = &m_categoryLists[charInfo->GetCategory()];
        head->prev = node->prev;
    }
    node->Clear();
}

void CharInfoTable::ClearFound() {
    for (int i = 0; i < 256; ++i) {
        m_foundNodes[i].charInfo.reset();
    }
}

CharInfoFreeNode CharInfoTable::FindFreeNode(CharInfoNode *nodes, int count) {
    CharInfoFreeNode result = {0, 0};
    for (int i = 0; i < count; ++i, ++nodes) {
        if (nodes->IsFree()) {
            result.node = nodes;
            result.index = i;
            return result;
        }
    }
    return result;
}

CharInfoNode *CharInfoTable::Find(CharInfo::Id id) {
    CharInfoNode *node = m_nodes;
    int count = 0;
    for (int i = 0; i < 256; ++i, ++node) {
        if (!node->IsFree()) {
            boost::shared_ptr<CharInfo> info = node->charInfo.lock();
            if (id == info->GetId()) {
                if (count > 0) {
                    m_foundNodes[count].charInfo = node->charInfo;
                    m_foundNodes[count].prev = &m_foundNodes[count - 1];
                    m_foundNodes[count].next = 0;
                    m_foundNodes[count - 1].next = &m_foundNodes[count];
                } else {
                    m_foundNodes[count].charInfo = node->charInfo;
                    m_foundNodes[count].prev = 0;
                    m_foundNodes[count].next = 0;
                }
                count++;
            }
        }
    }
    if (count > 0) {
        return &m_foundNodes[0];
    }
    return 0;
}

bool CharInfoNode::IsFree() const {
    return charInfo.expired();
}
