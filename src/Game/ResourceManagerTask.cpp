/* The resource manager and its task, USA (GUPE8P) 0x800122A0-0x800139C0. File name inferred from
 * the task's class name (RTTI). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManagerTask.h"
#include "Game/UnkResource_80012700.h"

typedef std::map<int, Resource *> ResourceMap;

UnkResourceManager_800122D4::UnkResourceManager_800122D4() {
    m_resources.clear();
    m_loadingCount = 0;
    field_0x14 = 0;
}

UnkResourceManager_800122D4::~UnkResourceManager_800122D4() {
    m_resources.clear();
    m_loadingCount = 0;
    field_0x14 = 0;
}

void UnkResourceManager_800122D4::Update(float dt) {
    ResourceMap::iterator it;

    m_loadingCount = 0;
    for (it = m_resources.begin(); it != m_resources.end(); ++it) {
        if (it->second->UnkSlot3() != 3) {
            it->second->UnkSlot1();
            m_loadingCount++;
        }
    }
}

bool UnkResourceManager_800122D4::Register(int key, Resource *resource) {
    if (m_resources.find(key) != m_resources.end()) {
        return false;
    }
    m_resources.insert(ResourceMap::value_type(key, resource));
    m_loadingCount++;
    return true;
}

int UnkResourceManager_800122D4::Register(Resource *resource) {
    int first = field_0x14;

    for (int i = 0; i < 100; i++) {
        if (m_resources.find(first + i) == m_resources.end()) {
            m_resources.insert(ResourceMap::value_type(first + i, resource));
            m_loadingCount++;
            return first + i;
        }
    }
    return -1;
}

void UnkResourceManager_800122D4::Remove(int key) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        it->second->UnkSlot2();
        delete it->second;
        m_resources.erase(key);
    }
}

void *UnkResourceManager_800122D4::GetData(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot4(index);
    }
    return 0;
}

void *UnkResourceManager_800122D4::GetData(int key, const char *name) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot5(name);
    }
    return 0;
}

unsigned int UnkResourceManager_800122D4::GetPackId(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot6(index);
    }
    return 0;
}

unsigned int UnkResourceManager_800122D4::GetMotionId(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot8(index);
    }
    return 0;
}

unsigned int UnkResourceManager_800122D4::GetMotionId(int key, const char *name) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot9(name);
    }
    return 0;
}

void *UnkResourceManager_800122D4::GetChunk(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot10(index);
    }
    return 0;
}

int UnkResourceManager_800122D4::GetLoadState(int key) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->UnkSlot3();
    }
    return 4;
}

const char *ResourceManagerTask::s_name = "ResourceManagerTask";

ResourceManagerTask::ResourceManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    m_flags |= 0x100;
}

ResourceManagerTask::~ResourceManagerTask() {}

UnkResourceManager_800122D4 *UnkResourceManager_800122D4::Create() {
    static UnkResourceManager_800122D4 instance;
    return &instance;
}

UnkResourceManager_800122D4 *UnkResourceManager_800122D4::s_instance;

UnkResourceManager_800122D4 *UnkResourceManager_800122D4::Instance() {
    if (s_instance == 0) {
        s_instance = Create();
    }
    return s_instance;
}

void ResourceManagerTask::Update(float dt) {
    UnkResourceManager_800122D4::Instance()->Update(dt);
}

/* Matching workaround: enable automatic inlining for the deferred templates. The tree cleanup
 * at USA (GUPE8P) 0x80012EE4 expands one recursive level (240 bytes, 104 without it).
 * Revisit when the original MSL settings are known. */
#pragma auto_inline on
