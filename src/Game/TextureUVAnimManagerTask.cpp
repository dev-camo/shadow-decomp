/* TextureUVAnimManagerTask (class name from RTTI) and the functions of the registry that
 * fn_8010A458 returns (UnkRegistry_8010A458), with the std::map copies they use. The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/TextureUVAnimManagerTask.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/fn_80038E84.h"

UnkRegistry_8010A458::UnkRegistry_8010A458() {
    field_0x0.clear();
}

UnkRegistry_8010A458::~UnkRegistry_8010A458() {
    field_0x0.clear();
}

void UnkRegistry_8010A458::fn_801EB764(float dt) {
    /* Assigned rather than initialised: the original calls the iterator's assignment
     * (0x801EB7F0) to store begin(). */
    EntryMap::iterator it;
    for (it = field_0x0.begin(); it != field_0x0.end(); ++it) {
        fn_80039B94(static_cast<RpClump *>(it->second.m_resource), dt, -1.0f);
    }
}

int UnkRegistry_8010A458::fn_801EB660(const std::string &name, void *resource) {
    EntryMap::iterator it = field_0x0.find(name);
    if (it != field_0x0.end()) {
        it->second.m_count++;
        return 0;
    }
    UnkRegistryEntry_8010A458 entry;
    entry.m_resource = resource;
    entry.m_count = 1;
    field_0x0.insert(EntryMap::value_type(name, entry));
    return 1;
}

void UnkRegistry_8010A458::fn_801EB550(const std::string &name) {
    EntryMap::iterator it = field_0x0.find(name);
    if (it != field_0x0.end()) {
        it->second.m_count--;
        if (it->second.m_count <= 0) {
            field_0x0.erase(name);
        }
    }
}

const char *TextureUVAnimManagerTask::s_name = "TextureUVAnimManagerTask";

TextureUVAnimManagerTask::TextureUVAnimManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
}

TextureUVAnimManagerTask::~TextureUVAnimManagerTask() {}

void TextureUVAnimManagerTask::Update(float dt) {
    fn_8010A458()->fn_801EB764(dt);
}
