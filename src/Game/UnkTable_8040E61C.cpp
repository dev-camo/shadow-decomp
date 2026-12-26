#include "Game/UnkTable_8040E61C.h"

#include <cstdint>
#include <cstring>

namespace {

/* Inferred from the header reads and the start of the payload. */
struct TableHeader {
    unsigned int field_0x0;
    unsigned int dataSize;
    unsigned int relocationSize;
    unsigned int nameCount;
    unsigned int field_0x10;
    unsigned char field_0x14[3];
    signed char byteOrder;
    unsigned char field_0x18[8];
};
CHECK_SIZEOF(TableHeader, 0x20);

/* Returns a 32-bit word of the file in the machine's byte order (name inferred).
 *
 * Matching workaround: no known build has a copy of this function; the North American Xbox release
 * expands it at the same twelve places. With a macro in its place, nine words of the constructor
 * differ in all three regions. The function would also explain why the constructor calls
 * ApplyRelocations, which GC/2.7 expands automatically unless its body has a call that can be
 * expanded, but the file matches without automatic inlining too, so the call alone does not prove
 * it. Revisit if a build that keeps the function turns up. */
inline unsigned int ConvertWord(unsigned int value, bool nativeOrder) {
    if (nativeOrder) {
        return value;
    }
    return ((value & 0xFF) << 24) | ((value & 0xFF00) << 8) | ((value & 0xFF0000) >> 8) |
           ((value & 0xFF000000) >> 24);
}

} // namespace

/* Each tag encodes a distance in words from the previous relocation. Tags with
 * both high bits clear are padding. The other tags occupy one, two or four bytes.
 * The stream must end on a complete tag and all target words must lie in the payload.
 * Relocated addresses must fit the file's four-byte slots, including on wider hosts.
 * Name inferred; confirmed free function in the North American Xbox release at 0x30E7E0. */
void ApplyRelocations(void *data, const unsigned char *stream, unsigned int size,
                      bool nativeOrder) {
    const unsigned char *cursor = stream;
    unsigned int offset = 0;
    while (size != 0) {
        unsigned char a, b, c, d;
        std::memcpy(&a, cursor, 1);
        ++cursor;
        --size;
        unsigned int delta;
        switch (a & 0xC0) {
        case 0:
            continue;
        case 0x40:
            delta = a & 0x3F;
            break;
        case 0x80:
            std::memcpy(&b, cursor, 1);
            ++cursor;
            --size;
            delta = ((a & 0x3F) << 8) | b;
            break;
        case 0xC0:
            std::memcpy(&b, cursor, 1);
            std::memcpy(&c, cursor + 1, 1);
            std::memcpy(&d, cursor + 2, 1);
            cursor += 3;
            size -= 3;
            delta = ((a & 0x3F) << 24) | (b << 16) | (c << 8) | d;
            break;
        default:
            continue;
        }
        offset += delta * 4;
        unsigned int *word =
            reinterpret_cast<unsigned int *>(static_cast<unsigned char *>(data) + offset);
        unsigned int value = *word;
        if (value) {
            *word = static_cast<unsigned int>(reinterpret_cast<std::uintptr_t>(data) +
                                              ConvertWord(value, nativeOrder));
        }
    }
}

UnkTable_8040E61C::UnkTable_8040E61C(void *data) {
    TableHeader *header = static_cast<TableHeader *>(data);
    field_0x0 = 0;
#if defined(__MWERKS__)
    nativeOrder = header->byteOrder == 'B';
#else
    const unsigned int one = 1;
    const bool bigEndian = *reinterpret_cast<const unsigned char *>(&one) == 0;
    nativeOrder = (header->byteOrder == 'B') == bigEndian;
#endif

    dataSize = ConvertWord(header->dataSize, nativeOrder);
    relocationSize = ConvertWord(header->relocationSize, nativeOrder);
    nameCount = ConvertWord(header->nameCount, nativeOrder);
    field_0x10 = ConvertWord(header->field_0x10, nativeOrder);

    // The original computes the section boundaries from the file words again.
    unsigned int nameBytes =
        ConvertWord(header->nameCount, nativeOrder) * sizeof(UnkTableName_8040E61C);
    unsigned int otherBytes = ConvertWord(header->field_0x10, nativeOrder) * 8;
    unsigned char *cursor = reinterpret_cast<unsigned char *>(header + 1);
    field_0x14 = cursor;
    cursor += ConvertWord(header->dataSize, nativeOrder);
    relocations = cursor;
    cursor += ConvertWord(header->relocationSize, nativeOrder);
    names = reinterpret_cast<UnkTableName_8040E61C *>(cursor);
    cursor += nameBytes;
    field_0x20 = cursor;
    cursor += otherBytes;
    strings = reinterpret_cast<char *>(cursor);
    ApplyRelocations(field_0x14, relocations, ConvertWord(header->relocationSize, nativeOrder),
                     nativeOrder);
}

UnkTable_8040E61C::~UnkTable_8040E61C() {
    if (field_0x0) {
        if (field_0x14) {
            delete[] static_cast<unsigned char *>(field_0x14);
        }
        if (relocations) {
            delete[] relocations;
        }
        if (names) {
            delete[] names;
        }
        if (field_0x20) {
            delete[] field_0x20;
        }
        if (strings) {
            delete[] strings;
        }
    }
}

void *UnkTable_8040E61C::Find(const char *name) const {
    const UnkTableName_8040E61C *entry = names;
    for (unsigned int i = nameCount; i > 0; --i, ++entry) {
        if (std::strcmp(name, strings + ConvertWord(entry->nameOffset, nativeOrder)) == 0) {
            return static_cast<unsigned char *>(field_0x14) +
                   ConvertWord(entry->dataOffset, nativeOrder);
        }
    }
    return NULL;
}
