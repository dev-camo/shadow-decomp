#include "Game/System/RelocatableFile.h"

#include <cstdint>
#include <cstring>

namespace {

/* The start of a file; the data follows it (type and member names inferred). The words have the
 * byte order of the file. The remarks about every file are about those of the USA (GUPE8P) disc. */
struct FileHeader {
    unsigned int fileSize; /* not read by the game */
    unsigned int dataSize;
    unsigned int relocationSize; /* in bytes */
    unsigned int nameCount;
    unsigned int field_0x10;     /* the number of entries of the second list, 0 in every file */
    unsigned char field_0x14[2]; /* 0 in every file */
    char version;                /* '1' in every file; not read by the game */
    char byteOrder;              /* 'B' when the words are big endian */
    unsigned char field_0x18[8]; /* 0 in every file */
};
CHECK_SIZEOF(FileHeader, 0x20);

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

RelocatableFile::RelocatableFile(void *data) {
    FileHeader *header = static_cast<FileHeader *>(data);
    m_ownsArrays = false;
#if defined(__MWERKS__)
    m_nativeOrder = header->byteOrder == 'B';
#else
    const unsigned int one = 1;
    const bool bigEndian = *reinterpret_cast<const unsigned char *>(&one) == 0;
    m_nativeOrder = (header->byteOrder == 'B') == bigEndian;
#endif

    m_dataSize = ConvertWord(header->dataSize, m_nativeOrder);
    m_relocationSize = ConvertWord(header->relocationSize, m_nativeOrder);
    m_nameCount = ConvertWord(header->nameCount, m_nativeOrder);
    field_0x10 = ConvertWord(header->field_0x10, m_nativeOrder);

    // The original computes the section boundaries from the file words again.
    unsigned int nameBytes = ConvertWord(header->nameCount, m_nativeOrder) * sizeof(Name);
    unsigned int otherBytes = ConvertWord(header->field_0x10, m_nativeOrder) * 8;
    unsigned char *cursor = reinterpret_cast<unsigned char *>(header + 1);
    m_data = cursor;
    cursor += ConvertWord(header->dataSize, m_nativeOrder);
    m_relocations = cursor;
    cursor += ConvertWord(header->relocationSize, m_nativeOrder);
    m_names = reinterpret_cast<Name *>(cursor);
    cursor += nameBytes;
    field_0x20 = cursor;
    cursor += otherBytes;
    m_strings = reinterpret_cast<char *>(cursor);
    ApplyRelocations(m_data, m_relocations, ConvertWord(header->relocationSize, m_nativeOrder),
                     m_nativeOrder);
}

RelocatableFile::~RelocatableFile() {
    if (m_ownsArrays) {
        if (m_data) {
            delete[] static_cast<unsigned char *>(m_data);
        }
        if (m_relocations) {
            delete[] m_relocations;
        }
        if (m_names) {
            delete[] m_names;
        }
        if (field_0x20) {
            delete[] field_0x20;
        }
        if (m_strings) {
            delete[] m_strings;
        }
    }
}

void *RelocatableFile::Find(const char *name) const {
    const Name *entry = m_names;
    for (unsigned int i = m_nameCount; i > 0; --i, ++entry) {
        if (std::strcmp(name, m_strings + ConvertWord(entry->nameOffset, m_nativeOrder)) == 0) {
            return static_cast<unsigned char *>(m_data) +
                   ConvertWord(entry->dataOffset, m_nativeOrder);
        }
    }
    return NULL;
}
