/* TextureUVAnimManagerTask (class name from RTTI) and the functions of the registry that
 * fn_8010A458 returns (UnkRegistry_8010A458), with the std::map copies they use. The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * NonMatching in USA (GUPE8P) at 0x801EB480-0x801EC2B4, Japan (GUPJ8P) and PAL (GUPP8P).
 * Of the original's 52 functions, 50 have identical instructions and all 51 paired bodies
 * retain their relative order. The original allocator::construct (USA 0x801EC188) calls the
 * pair copy constructor (0x801EC1B8). The call expands here, leaving no separate copy
 * constructor. The build emits 61 functions. The ten extra weak copies are std::less::operator(),
 * the string destructor, tree advance, unlink, insertion fix-up, the parent accessor, two colour
 * operations and two rotations. The original calls the first five at USA 0x801AC308,
 * 0x80014EC0, 0x80012E90, 0x80013398 and 0x8000CD64 respectively. In .rodata the build
 * puts "tree::insert length error\n" before "Memory allocation failure" and the original reverses
 * them. The data sections are smaller than the original's split sections by trailing alignment
 * padding only (.rodata 0x52 against 0x58, .data 0x1C against 0x20, .sdata 0x16 against 0x18,
 * .sdata2 0xC against 0x10); apart from that padding and the .rodata order, their bytes and
 * relocation targets are identical.
 * The build's .sdata2 is marked writable and the original's split section is read-only. */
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
