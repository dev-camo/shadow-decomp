#include "Game/UnkTable_8040E61C.h"

#include <cstdint>
#include <cstring>

/* Matching workaround: this inferred macro decodes the same 32-bit word format in the
 * header, name list and relocation loop. This unit has no separate converter. An inline
 * function changes register allocation in the constructor. Revisit if its original
 * definition is found. Pass a local because the swap reads its argument four times. */
#define TABLE_WORD(value, nativeOrder)                                                             \
    ((nativeOrder) ? (value)                                                                       \
                   : ((((value) & 0xFF) << 24) | (((value) & 0xFF00) << 8) |                       \
                      (((value) & 0xFF0000) >> 8) | (((value) & 0xFF000000) >> 24)))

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

} // namespace

/* Each tag encodes a distance in words from the previous relocation. Tags with
 * both high bits clear are padding. The other tags occupy one, two or four bytes.
 * The stream must end on a complete tag and all target words must lie in the payload.
 * Relocated addresses must fit the file's four-byte slots, including on wider hosts. */
extern "C" void fn_8040E818(void *data, const unsigned char *stream, unsigned int size,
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
                                              TABLE_WORD(value, nativeOrder));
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

    unsigned int raw = header->dataSize;
    dataSize = TABLE_WORD(raw, nativeOrder);
    raw = header->relocationSize;
    relocationSize = TABLE_WORD(raw, nativeOrder);
    raw = header->nameCount;
    nameCount = TABLE_WORD(raw, nativeOrder);
    raw = header->field_0x10;
    field_0x10 = TABLE_WORD(raw, nativeOrder);

    // The original computes the section boundaries from the file words again.
    raw = header->nameCount;
    unsigned int nameBytes = TABLE_WORD(raw, nativeOrder) * 8;
    raw = header->field_0x10;
    unsigned int otherBytes = TABLE_WORD(raw, nativeOrder) * 8;
    unsigned char *cursor = reinterpret_cast<unsigned char *>(header + 1);
    field_0x14 = cursor;
    raw = header->dataSize;
    cursor += TABLE_WORD(raw, nativeOrder);
    relocations = cursor;
    raw = header->relocationSize;
    cursor += TABLE_WORD(raw, nativeOrder);
    names = reinterpret_cast<UnkTableName_8040E61C *>(cursor);
    cursor += nameBytes;
    field_0x20 = cursor;
    cursor += otherBytes;
    strings = reinterpret_cast<char *>(cursor);
    raw = header->relocationSize;
    fn_8040E818(field_0x14, relocations, TABLE_WORD(raw, nativeOrder), nativeOrder);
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

void *fn_8040E4BC(UnkTable_8040E61C *table, const char *name) {
    bool nativeOrder;
    const char *strings;
    const UnkTableName_8040E61C *entry;
    unsigned int remaining;

    entry = table->names;
    remaining = table->nameCount;
    strings = table->strings;
    nativeOrder = table->nativeOrder;
    while (remaining) {
        unsigned int nameOffset = entry->nameOffset;
        if (std::strcmp(name, strings + TABLE_WORD(nameOffset, nativeOrder)) == 0) {
            unsigned int dataOffset = entry->dataOffset;
            return static_cast<unsigned char *>(table->field_0x14) +
                   TABLE_WORD(dataOffset, table->nativeOrder);
        }
        --remaining;
        ++entry;
    }
    return NULL;
}
