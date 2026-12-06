/* TextureUVAnimManagerTask (class name from RTTI) and the functions of the registry that
 * fn_8010A458 returns (UnkRegistry_8010A458), with the std::map copies they use. The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * NonMatching (USA 0x801EB480-0x801EC2B4): the original has 52 function bodies and the build 51
 * (two of the original's helpers are expanded into their callers and one std::less copy is
 * added); 47 of the original's 52 are identical. The rest are in the map copies at the end of the
 * code. The original emits __tree::__destroy and the
 * four helpers that follow it (0x801EBB88-0x801EBCDC) after the tree's comparison copies; here
 * they follow the tree destructor (0x801EB908), with the same code except allocator::destroy
 * (below). The original emits erase(const Key &) before find (0x801EBA04); here it follows
 * clear. The original's erase(iterator) (0x801EBFC4) calls an out-of-line copy of the
 * iterator's increment (0x801EC284), allocator::destroy (0x801EBCB0) calls the pair's destructor
 * and allocator::construct (0x801EC188) calls an out-of-line copy of the pair's copy constructor
 * (0x801EC1B8); here all three are expanded. .rodata holds "tree::insert length error\n" before
 * "Memory allocation failure"; the original has them the other way round. The data sections are
 * smaller than the original's split sections by trailing alignment padding only (.rodata 0x52
 * against 0x58, .data 0x1C against 0x20, .sdata 0x16 against 0x18, .sdata2 0xC against 0x10);
 * apart from that padding and the .rodata order, their bytes and relocation targets are identical.
 * The build's .sdata2 is marked writable, the original's split section read-only. The build also
 * emits its own copy of std::less's operator() (with operator< expanded), which the original unit
 * does not contain: the original calls the copy at 0x801AC308 in an earlier file. */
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

int UnkRegistry_8010A458::fn_801EB660(const UnkString_8004F888 &name, void *resource) {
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

void UnkRegistry_8010A458::fn_801EB550(const UnkString_8004F888 &name) {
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
