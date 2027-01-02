/* The key frame files with the motions of cameras and lights: converting a loaded file and finding
 * a chunk in it. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) 0x80010290-0x800106B4. The file name
 * is inferred, as those of KeyFrameCamera, KeyFrameLight and KeyFrameMotion are: the four files
 * follow each other in alphabetical order here and in the North American Xbox release
 * (0x237D0-0x24A90). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Motion/KeyFrameFile.h"
#include "Game/Motion/KeyFrameCamera.h"
#include "Game/Motion/KeyFrameLight.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Motion/KeyFrameSwap.h"
#include <cstring>

int PrepareKeyFrameFile(KeyFrameFile *file) {
    if (strncmp(file->magic, "RSIF", 4) == 0) {
        return 1;
    }
    if (strncmp(file->magic, "NSIF", 4) != 0) {
        return 0;
    }
#ifdef PLATFORM_PS2
    /* The words have the PS2's byte order already. Only the pointers, which are offsets from the
     * first chunk until now, get its address. */
    KeyFrameFileRelocations *relocations = reinterpret_cast<KeyFrameFileRelocations *>(
        reinterpret_cast<u8 *>(file) + file->relocationOffset);
    u8 *data = reinterpret_cast<u8 *>(file) + file->dataOffset;
    u32 *offset = relocations->offsets;
    for (u32 i = 0; i < relocations->count; i++) {
        u32 *pointer = reinterpret_cast<u32 *>(data) + (*offset++ >> 2);
        *pointer += reinterpret_cast<u32>(data);
    }
    //! @bug strcpy writes five bytes into the four-byte magic (see ConvertKeyFrameFile).
    strcpy(file->magic, "RSIF");
    return 1;
#else
    return ConvertKeyFrameFile(file);
#endif
}

KeyFrameFileChunk *FindKeyFrameFileChunk(KeyFrameFileChunk *chunk, const char *tag) {
    KeyFrameFileChunk *current = chunk;
    const char *name = tag + 1;
    const char *currentName = &current->tag[1];
    while (strncmp(currentName, "END", 3) != 0) {
        if (strncmp(currentName, name, 3) == 0) {
            return current;
        }
        /* The size counts from behind itself. */
        current = reinterpret_cast<KeyFrameFileChunk *>(
            reinterpret_cast<u8 *>(&current->dataOffset) + current->size);
        currentName = &current->tag[1];
    }
    return NULL;
}

#ifndef PLATFORM_PS2
int ConvertKeyFrameFile(KeyFrameFile *file) {
    if (strncmp(file->magic, "RSIF", 4) == 0) {
        return 1;
    }
    if (strncmp(file->magic, "NSIF", 4) != 0) {
        return 0;
    }
    SwapWord(&file->size);
    SwapWord(&file->chunkCount);
    SwapWord(&file->dataOffset);
    SwapWord(&file->dataSize);
    SwapWord(&file->relocationOffset);
    SwapWord(&file->relocationSize);
    SwapWord(&file->version);

    KeyFrameFileRelocations *relocations = reinterpret_cast<KeyFrameFileRelocations *>(
        reinterpret_cast<u8 *>(file) + file->relocationOffset);
    SwapWord(&relocations->size);
    SwapWord(&relocations->count);
    SwapWord(&relocations->padding);
    u8 *data = reinterpret_cast<u8 *>(file) + file->dataOffset;
    u32 *offset = relocations->offsets;
    for (u32 i = 0; i < relocations->count; i++) {
        SwapWord(offset);
        u32 *pointer = reinterpret_cast<u32 *>(data + (*offset++ & ~3));
        SwapWord(pointer);
        /* The file holds 32-bit pointers: they are offsets until the base is added. */
        *pointer += reinterpret_cast<u32>(data);
    }

    KeyFrameFileChunk *chunk = reinterpret_cast<KeyFrameFileChunk *>(data);
    const char *name = &chunk->tag[1];
    while (strncmp(name, "END", 3) != 0 && strncmp(name, "OF0", 3) != 0) {
        SwapWord(&chunk->size);
        SwapWord(&chunk->dataOffset);
        SwapWord(&chunk->version);
        if (chunk->tag[1] == 'S') {
            void *record = reinterpret_cast<u8 *>(chunk) + chunk->dataOffset;
            switch (chunk->tag[2]) {
            case 'M':
                SwapKeyFrameMotion(static_cast<KeyFrameMotion *>(record));
                break;
            case 'C':
                SwapKeyFrameCamera(static_cast<KeyFrameCamera *>(record));
                break;
            case 'L':
                SwapKeyFrameLight(static_cast<KeyFrameLight *>(record));
                break;
            }
        }
        /* The size counts from behind itself. */
        chunk = reinterpret_cast<KeyFrameFileChunk *>(reinterpret_cast<u8 *>(&chunk->dataOffset) +
                                                      chunk->size);
        name = &chunk->tag[1];
    }
    //! @bug strcpy writes "RSIF" and its terminator, five bytes, into the four-byte magic, so the
    //! terminator lands on the first byte of the size. Builds without SHADOW_MATCHING copy only
    //! the four characters.
#ifdef SHADOW_MATCHING
    strcpy(file->magic, "RSIF");
#else
    memcpy(file->magic, "RSIF", sizeof(file->magic));
#endif
    return 1;
}
#endif
