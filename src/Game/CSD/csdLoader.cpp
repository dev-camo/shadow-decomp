/* csdLoader.cpp (the name in the library's allocation calls): reads a project's file data.
 * Function, variable and helper names are inferred. Definitions are in reverse address order
 * (deferred inlining emits the last definition first). The allocations pass the original's line
 * numbers (see csdBase.h). */
#include "Game/CSD/csdLoader.h"
#include "Game/CSD/csdByteOrder.h"
#include "Game/CSD/csdPlatform.h"
#include "Game/CSD/csdBase.h"
#include "Game/CSD/csdChunkTags.h"
#include "layout_check.h"
#include <cstdint>
#include <cstring>

namespace Chao {
namespace CSD {

/* Functions that are used above their definition. */
static void NormalizeFolder(SceneFolder *folder);
static void NormalizeScene(Scene *scene);
static void NormalizeLayer(LayerData *layer);
static void NormalizeNode(Node *node);

void NormalizeProject(Project *project) {
    NormalizeFolder(project->root);
}

static void NormalizeFolder(SceneFolder *folder) {
    for (int i = 0; i < folder->sceneCount; i++) {
        NormalizeScene(folder->scenes[i]);
    }
    for (int i = 0; i < folder->folderCount; i++) {
        NormalizeFolder(&folder->folders[i]);
    }
}

static void NormalizeScene(Scene *scene) {
    for (int i = 0; i < scene->layerCount; i++) {
        NormalizeLayer(&scene->layers[i]);
    }
}

/* Matching workaround: NormalizeNode is an inferred function (name inferred), of which no copy is
 * known. It is why NormalizeScene calls this small function (USA (GUPE8P) 0x8035F74C) and does not
 * expand it: the compiler leaves such a call only where the called function contains a call that
 * could be expanded as well. Revisit when a release with a copy turns up. */
static void NormalizeLayer(LayerData *layer) {
    for (int i = 0; i < layer->elementCount; i++) {
        NormalizeNode(layer->elements[i]);
    }
}

static void NormalizeNode(Node *node) {
    if (!(node->flags & 0xD000)) {
        if (node->flags & 0x1) {
            node->flags |= ELEMENT_TRANSLATE_MASK;
        }
        if (node->flags & 0x4) {
            node->flags |= ELEMENT_SCALE_MASK;
        }
    }
}

void LoadProject(Project **project, void *file) {
    ResolveProject(project, file);
    NormalizeProject(*project);
}

/* A project file has SEGA's NN format (csdChunkTags.h): the chunk "NGIF" with the header, one data
 * chunk "nCPJ" with the project, the chunk "NOF0" with the places of the pointers, and "NEND". So
 * do the 74 project files that the USA (GUPE8P) disc has outside its archives. The records below
 * are the parts that ResolveProject reads. Their member names are inferred. */
struct FileHeader {
    /* 0x00 */ std::uint32_t tag;
    /* 0x04 */ std::uint32_t size; /* of the header behind this word */
    /* 0x08 */ std::int32_t chunkCount;
    /* 0x0C */ std::uint32_t dataOffset; /* of the first chunk */
    /* 0x10 */ std::uint32_t dataSize;
    /* 0x14 */ std::uint32_t pointerTableOffset;
};
/* Checks only the mapped prefix. */
CHECK_SIZEOF(FileHeader, 0x18);

struct FileChunk {
    /* 0x00 */ std::uint32_t tag;
    /* 0x04 */ std::uint32_t size;          /* of the chunk behind this word */
    /* 0x08 */ std::uint32_t projectOffset; /* from the first chunk, in an "nCPJ" chunk */
};
CHECK_SIZEOF(FileChunk, 0xC);

/* The chunk "NOF0". The offsets of the table follow it. */
struct PointerTable {
    /* 0x00 */ std::uint32_t tag;
    /* 0x04 */ std::uint32_t size;
    /* 0x08 */ std::int32_t count;
    /* 0x0C */ std::uint32_t padding; /* 0 */
};
CHECK_SIZEOF(PointerTable, 0x10);

/* Turns the offsets in data into pointers. Each entry of table is the offset of a word that holds
 * another offset from the start of data. The pointer is stored in the same word, so this requires
 * 32-bit pointers. The Xbox version has it as a function of its own (name inferred). */
static inline void ResolvePointers(std::uint32_t *data, const PointerTable *table) {
    int count = table->count;
    const std::uint32_t *offset = reinterpret_cast<const std::uint32_t *>(table + 1);

    for (int i = 0; i < count; i++) {
        data[*offset / sizeof(*data)] += reinterpret_cast<std::uintptr_t>(data);
        offset++;
    }
}

void ResolveProject(Project **project, void *file) {
    if (project == NULL) {
        return;
    }
    /* This test and the one in the loop are redundant, but the original has both branches. */
    if (project != NULL) {
        *project = NULL;
    }

    const FileHeader *header = static_cast<const FileHeader *>(file);
    if (header->tag != g_csdFileHeaderTag) {
        return;
    }

    int chunkCount = header->chunkCount;
    u8 *data;
    u8 *position;
    data = position = static_cast<u8 *>(file) + header->dataOffset;
    ResolvePointers(reinterpret_cast<std::uint32_t *>(position),
                    reinterpret_cast<const PointerTable *>(static_cast<u8 *>(file) +
                                                           header->pointerTableOffset));

    for (int i = 0; i < chunkCount; i++) {
        const FileChunk *chunk = reinterpret_cast<const FileChunk *>(position);

        if (chunk->tag == 'nCPJ') {
            if (project != NULL) {
                *project = reinterpret_cast<Project *>(data + chunk->projectOffset);
            }
        } else if (chunk->tag == g_csdEndChunkTag) {
            return;
        }

        /* The chunk sizes are little-endian. */
        std::uint32_t size;
        if (GetPlatform()->IsBigEndian()) {
            size = SwapU32(chunk->size);
        } else {
            size = chunk->size;
        }
        position += size;
        position += 2 * sizeof(std::uint32_t); /* the tag and the size */
    }
}

/* File words are four bytes even where the SDK's u32 is wider. The second length can
 * be unaligned. MWCC emits the original word loads, while hosts copy the bytes. */
static inline void ReadFileWord(const void *data, std::uint32_t &word) {
#ifdef __MWERKS__
    word = *static_cast<const std::uint32_t *>(data);
#else
    memcpy(&word, data, sizeof(word));
#endif
}

void ExtractFileParts(void **part1, u32 *size1, void **part2, u32 *size2, void *file,
                      u32 fileSize) {
    std::uint32_t tag;
    ReadFileWord(file, tag);
    if (tag == 'CPAF') {
        const u8 *data = static_cast<const u8 *>(file) + 4;
        std::uint32_t length;
        ReadFileWord(data, length);
        data += 4;
        *part1 = Alloc(length, __FILE__, 471);
        *size1 = length;
        memcpy(*part1, data, length);
        data += length;

        ReadFileWord(data, length);
        data += 4;
        *part2 = Alloc(length, __FILE__, 480);
        *size2 = length;
        memcpy(*part2, data, length);
    } else if (tag == 'FAPC') {
        /* The byte-reversed tag: the lengths are byte-reversed too. */
        const u8 *data = static_cast<const u8 *>(file) + 4;
        std::uint32_t length;
        ReadFileWord(data, length);
        data += 4;
        SwapBytes(&length, 4);
        *part1 = Alloc(length, __FILE__, 494);
        *size1 = length;
        memcpy(*part1, data, length);
        data += length;

        ReadFileWord(data, length);
        data += 4;
        SwapBytes(&length, 4);
        *part2 = Alloc(length, __FILE__, 504);
        *size2 = length;
        memcpy(*part2, data, length);
    } else {
        *part2 = NULL;
        *part1 = Alloc(fileSize, __FILE__, 512);
        *size1 = fileSize;
        *size2 = 0;
        memcpy(*part1, file, fileSize);
    }
}

} // namespace CSD
} // namespace Chao
