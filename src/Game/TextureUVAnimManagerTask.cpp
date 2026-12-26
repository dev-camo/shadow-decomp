/* TextureUVAnimManagerTask (class name from RTTI) and the functions of UnkRegistry_8010A458, with
 * the std::map copies they use. The file name is inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/TextureUVAnimManagerTask.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UpdateClumpUVAnim.h"

UnkRegistry_8010A458::UnkRegistry_8010A458() {
    m_entries.clear();
}

UnkRegistry_8010A458::~UnkRegistry_8010A458() {
    m_entries.clear();
}

void UnkRegistry_8010A458::Update(float dt) {
    /* Assigned rather than initialised: the original calls the iterator's assignment
     * (0x801EB7F0) to store begin(). */
    EntryMap::iterator it;
    for (it = m_entries.begin(); it != m_entries.end(); ++it) {
        UpdateClumpUVAnim(static_cast<RpClump *>(it->second.m_resource), dt, -1.0f);
    }
}

bool UnkRegistry_8010A458::Register(std::string name, void *resource) {
    EntryMap::iterator it = m_entries.find(name);
    if (it != m_entries.end()) {
        it->second.m_count++;
        return false;
    }
    UnkRegistryEntry_8010A458 entry;
    entry.m_resource = resource;
    entry.m_count = 1;
    m_entries.insert(EntryMap::value_type(name, entry));
    return true;
}

void UnkRegistry_8010A458::Unregister(std::string name) {
    EntryMap::iterator it = m_entries.find(name);
    if (it != m_entries.end()) {
        it->second.m_count--;
        if (it->second.m_count <= 0) {
            m_entries.erase(name);
        }
    }
}

const char *TextureUVAnimManagerTask::s_name = "TextureUVAnimManagerTask";

TextureUVAnimManagerTask::TextureUVAnimManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
}

TextureUVAnimManagerTask::~TextureUVAnimManagerTask() {}

void TextureUVAnimManagerTask::Update(float dt) {
    UnkRegistry_8010A458::Instance()->Update(dt);
}
