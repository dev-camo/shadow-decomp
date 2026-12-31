/* The resource manager and its task, USA (GUPE8P) 0x800122A0-0x800139C0. File name inferred from
 * the task's class name (RTTI). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Resource/ResourceManagerTask.h"
#include "Game/Resource/Resource.h"
#include "Game/Resource/ResourceManager.h"

typedef std::map<int, Resource *> ResourceMap;

ResourceManager::ResourceManager() {
    m_resources.clear();
    m_loadingCount = 0;
    m_firstFreeKey = 0;
}

ResourceManager::~ResourceManager() {
    m_resources.clear();
    m_loadingCount = 0;
    m_firstFreeKey = 0;
}

void ResourceManager::Update(float dt) {
    ResourceMap::iterator it;

    m_loadingCount = 0;
    for (it = m_resources.begin(); it != m_resources.end(); ++it) {
        if (it->second->GetLoadState() != Resource::LOAD_FINISHED) {
            it->second->Read();
            m_loadingCount++;
        }
    }
}

bool ResourceManager::Register(int key, Resource *resource) {
    if (m_resources.find(key) != m_resources.end()) {
        return false;
    }
    m_resources.insert(ResourceMap::value_type(key, resource));
    m_loadingCount++;
    return true;
}

int ResourceManager::Register(Resource *resource) {
    int first = m_firstFreeKey;

    for (int i = 0; i < 100; i++) {
        if (m_resources.find(first + i) == m_resources.end()) {
            m_resources.insert(ResourceMap::value_type(first + i, resource));
            m_loadingCount++;
            return first + i;
        }
    }
    return -1;
}

void ResourceManager::Remove(int key) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        it->second->Release();
        delete it->second;
        m_resources.erase(key);
    }
}

void *ResourceManager::GetData(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetData(index);
    }
    return 0;
}

void *ResourceManager::GetData(int key, const char *name) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetData(name);
    }
    return 0;
}

unsigned int ResourceManager::GetBoneId(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetBoneId(index);
    }
    return 0;
}

unsigned int ResourceManager::GetMotionId(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetMotionId(index);
    }
    return 0;
}

unsigned int ResourceManager::GetMotionId(int key, const char *name) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetMotionId(name);
    }
    return 0;
}

KeyFrameMotion *ResourceManager::GetCameraMotion(int key, int index) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetCameraMotion(index);
    }
    return 0;
}

Resource::LoadState ResourceManager::GetLoadState(int key) {
    ResourceMap::iterator it = m_resources.find(key);
    if (it != m_resources.end()) {
        return it->second->GetLoadState();
    }
    return Resource::LOAD_FAILED;
}

const char *ResourceManagerTask::s_name = "ResourceManagerTask";

ResourceManagerTask::ResourceManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

ResourceManagerTask::~ResourceManagerTask() {}

void ResourceManagerTask::Update(float dt) {
    ResourceManager::Instance()->Update(dt);
}
