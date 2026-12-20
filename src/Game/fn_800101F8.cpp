/* The camera data file code (placeholder file name after its first function): converting the
 * file's words and pointers once loaded, reading its camera motions and lights at a time, and
 * converting their keys. */
#include "Game/UnkManager_80009548.h"
#include "Game/CameraModeUser.h"
#include <cstring>

/* The record of an 'L' chunk of the camera data file (placeholder names; layout from
 * fn_800106B4, which converts its words, and fn_80010EE0, which stores a light sample in it).
 * Words 6 to 8 hold integers for chunk type 1 and floats for type 2. */
union UnkCameraLight_800106B4 {
    u32 words[17];
    struct {
        /* 0x00 */ u32 flags;
        /* 0x04 */ float field_0x4;
        /* 0x08 */ float field_0x8;
        /* 0x0C */ float field_0xC;
        /* 0x10 */ u32 field_0x10;
        /* 0x14 */ float field_0x14;
        /* 0x18 */ union {
            s32 i[3];
            float f[4];
        } field_0x18;
    } values;
};

/* An 'L' chunk of the camera data file (placeholder names): a type and its record, whose word
 * count depends on the type. */
struct UnkCameraLightChunk_800106B4 {
    /* 0x0 */ u32 type;
    /* 0x4 */ UnkCameraLight_800106B4 *light;
};

/* A motion chunk of the camera data file and its tracks (placeholder names; layout from
 * fn_80011244). */
struct UnkCameraTrack_80011244 {
    /* 0x00 */ u32 type;    /* the low byte selects how the keys are converted */
    /* 0x04 */ u32 keyKind; /* the low half selects the key size */
    /* 0x08 */ u32 field_0x8[0x1C / 4 - 2];
    /* 0x1C */ s32 keyCount;
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ u32 *keys;
};
struct UnkCameraMotion_80011244 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ s32 trackCount;
    /* 0x10 */ UnkCameraTrack_80011244 *tracks;
};

extern "C" {
void fn_800106B4(struct UnkCameraLightChunk_800106B4 *chunk);
void fn_80011244(struct UnkCameraMotion_80011244 *motion);
void fn_8001102C(u32 *key);
void fn_800110B0(u32 *key);
void fn_800110F4(u32 *key);
void fn_80011178(u32 *key);
void fn_800111DC(u32 *key);
void fn_80011220(u32 *key);
}

/* Not matching: the original adds the member offset (0x14) into a saved register and copies it to
 * r3, where this build adds it straight into r3 (two rows). */
Fn8040Vector3 *fn_800101F8(UnkManager_80009548 *manager, int index) {
    return &fn_8000D0F0(manager, index)->field_0x8.m_end;
}

/* Not matching: as fn_800101F8, with offset 0x8 (two rows). */
Fn8040Vector3 *fn_80010244(UnkManager_80009548 *manager, int index) {
    return &fn_8000D0F0(manager, index)->field_0x8.m_start;
}

/* The camera data file (placeholder names; layout from fn_80010290). Its words are stored
 * little-endian until fn_80010290 converts them. */
struct UnkCameraFileHeader_80010290 {
    /* 0x00 */ char magic[4]; /* "NSIF" before the conversion, "RSIF" after it */
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 dataOffset; /* from the start of the file to the first chunk */
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u32 relocOffset; /* from the start of the file to the relocation table */
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ u32 field_0x1C;
};
struct UnkCameraRelocTable_80010290 {
    /* 0x00 */ char magic[4];
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 count;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ u32 entries[1]; /* count offsets, from the first chunk, of pointers to relocate */
};
struct UnkCameraFileChunk_80010290 {
    /* 0x00 */ char id[4];     /* id[1] 'S' with id[2] 'C', 'L' or 'M' names a chunk to read */
    /* 0x04 */ u32 size;       /* of the chunk after this word and the next */
    /* 0x08 */ u32 dataOffset; /* from the chunk to its contents */
    /* 0x0C */ u32 field_0xC;
};

/* Reverses the byte order of the halfword at half. */
static inline void SwapHalf(void *half) {
    u8 *bytes = static_cast<u8 *>(half);
    u8 first = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = first;
}

/* Reverses the byte order of the word at word. */
static inline void SwapWord(void *word) {
    u8 *bytes = static_cast<u8 *>(word);
    u8 first = bytes[0];
    u8 third = bytes[2];
    bytes[0] = bytes[3];
    bytes[3] = first;
    bytes[2] = bytes[1];
    bytes[1] = third;
}

/* Not matching: the calls for the chunk types are laid out in another order (the original's
 * first is fn_80011244), so 8 rows differ in branch targets and call positions. */
extern "C" bool fn_80010290(UnkCameraFileHeader_80010290 *file) {
    if (strncmp(file->magic, "RSIF", 4) == 0) {
        return true;
    }
    if (strncmp(file->magic, "NSIF", 4) != 0) {
        return false;
    }
    SwapWord(&file->field_0x4);
    SwapWord(&file->field_0x8);
    SwapWord(&file->dataOffset);
    SwapWord(&file->field_0x10);
    SwapWord(&file->relocOffset);
    SwapWord(&file->field_0x18);
    SwapWord(&file->field_0x1C);
    UnkCameraRelocTable_80010290 *table = reinterpret_cast<UnkCameraRelocTable_80010290 *>(
        reinterpret_cast<u8 *>(file) + file->relocOffset);
    SwapWord(&table->field_0x4);
    SwapWord(&table->count);
    SwapWord(&table->field_0xC);
    u8 *data = reinterpret_cast<u8 *>(file) + file->dataOffset;
    u32 *entry = table->entries;
    for (u32 i = 0; i < table->count; i++) {
        SwapWord(entry);
        u32 *pointer = reinterpret_cast<u32 *>(data + (*entry++ & ~3));
        SwapWord(pointer);
        /* The file holds 32-bit pointers: they are offsets until the base is added. */
        *pointer += reinterpret_cast<u32>(data);
    }
    UnkCameraFileChunk_80010290 *chunk = reinterpret_cast<UnkCameraFileChunk_80010290 *>(data);
    const char *name = &chunk->id[1];
    while (strncmp(name, "END", 3) != 0 && strncmp(name, "OF0", 3) != 0) {
        SwapWord(&chunk->size);
        SwapWord(&chunk->dataOffset);
        SwapWord(&chunk->field_0xC);
        if (chunk->id[1] == 'S') {
            void *contents = reinterpret_cast<u8 *>(chunk) + chunk->dataOffset;
            switch (chunk->id[2]) {
            case 'C':
                fn_8000F8B4(static_cast<UnkCameraChunk_8000F8B4 *>(contents));
                break;
            case 'L':
                fn_800106B4(static_cast<UnkCameraLightChunk_800106B4 *>(contents));
                break;
            case 'M':
                fn_80011244(static_cast<UnkCameraMotion_80011244 *>(contents));
                break;
            }
        }
        /* size counts the bytes that follow the id and the size word. */
        chunk = reinterpret_cast<UnkCameraFileChunk_80010290 *>(
            reinterpret_cast<u8 *>(&chunk->dataOffset) + chunk->size);
        name = &chunk->id[1];
    }
    //! @bug strcpy writes "RSIF" and its terminator, five bytes, into the four-byte magic, so the
    //! terminator lands on the first byte of field_0x4. Builds without SHADOW_MATCHING copy only
    //! the four characters.
#ifdef SHADOW_MATCHING
    strcpy(file->magic, "RSIF");
#else
    memcpy(file->magic, "RSIF", sizeof(file->magic));
#endif
    return true;
}

/* Returns the first chunk from chunk on whose name, after its first character, starts with the
 * three characters of name after its first; null at the end chunk (behaviour from its body).
 * Not matching: r29 and r31 are swapped (the original keeps the chunk in r31). */
extern "C" UnkCameraFileChunk_80010290 *fn_800105C8(UnkCameraFileChunk_80010290 *chunk,
                                                    const char *name) {
    const char *chunkName = &chunk->id[1];
    const char *target = name + 1;
    while (strncmp(chunkName, "END", 3) != 0) {
        if (strncmp(chunkName, target, 3) == 0) {
            return chunk;
        }
        /* size counts the bytes that follow the id and the size word. */
        chunk = reinterpret_cast<UnkCameraFileChunk_80010290 *>(
            reinterpret_cast<u8 *>(&chunk->dataOffset) + chunk->size);
        chunkName = &chunk->id[1];
    }
    return 0;
}

/* Returns whether file is a converted camera data file, converting it first when it is still in
 * its stored byte order; false for anything else (behaviour from its body). */
extern "C" bool fn_80010648(UnkCameraFileHeader_80010290 *file) {
    if (strncmp(file->magic, "RSIF", 4) == 0) {
        return true;
    }
    if (strncmp(file->magic, "NSIF", 4) != 0) {
        return false;
    }
    return fn_80010290(file);
}

extern "C" void fn_800106B4(UnkCameraLightChunk_800106B4 *chunk) {
    SwapWord(&chunk->type);
    SwapWord(&chunk->light->words[0]);
    SwapWord(&chunk->light->words[1]);
    SwapWord(&chunk->light->words[2]);
    SwapWord(&chunk->light->words[3]);
    SwapWord(&chunk->light->words[4]);
    SwapWord(&chunk->light->words[5]);
    switch (chunk->type) {
    case 1: {
        UnkCameraLight_800106B4 *light = chunk->light;
        SwapWord(&light->words[6]);
        SwapWord(&light->words[7]);
        SwapWord(&light->words[8]);
        break;
    }
    case 2: {
        UnkCameraLight_800106B4 *light = chunk->light;
        SwapWord(&light->words[6]);
        SwapWord(&light->words[7]);
        SwapWord(&light->words[8]);
        SwapWord(&light->words[9]);
        SwapWord(&light->words[10]);
        break;
    }
    case 4: {
        UnkCameraLight_800106B4 *light = chunk->light;
        SwapWord(&light->words[6]);
        SwapWord(&light->words[7]);
        SwapWord(&light->words[8]);
        SwapWord(&light->words[9]);
        SwapWord(&light->words[10]);
        SwapWord(&light->words[11]);
        SwapWord(&light->words[12]);
        SwapWord(&light->words[13]);
        SwapWord(&light->words[14]);
        SwapWord(&light->words[15]);
        break;
    }
    case 8: {
        UnkCameraLight_800106B4 *light = chunk->light;
        SwapWord(&light->words[6]);
        SwapWord(&light->words[7]);
        SwapWord(&light->words[8]);
        SwapWord(&light->words[9]);
        SwapWord(&light->words[10]);
        SwapWord(&light->words[11]);
        SwapWord(&light->words[12]);
        SwapWord(&light->words[13]);
        SwapWord(&light->words[14]);
        SwapWord(&light->words[15]);
        SwapWord(&light->words[16]);
        break;
    }
    case 16: {
        UnkCameraLight_800106B4 *light = chunk->light;
        /* The word at 0x14 is converted a second time. */
        SwapWord(&light->words[5]);
        SwapWord(&light->words[6]);
        SwapWord(&light->words[7]);
        break;
    }
    }
}

/* The values of a light motion at one time (placeholder names; layout from fn_80010BF8): a
 * value's bit of the flags is set when its track's reader returns nonzero. */
struct UnkCameraLightSample_80010BF8 {
    /* 0x00 */ u32 m_flags;
    /* 0x04 */ float field_0x4;  /* flag 0x1 */
    /* 0x08 */ float field_0x8;  /* flag 0x2 */
    /* 0x0C */ float field_0xC;  /* flag 0x4 */
    /* 0x10 */ float field_0x10; /* flag 0x8 */
    /* 0x14 */ float field_0x14; /* flag 0x10 */
    /* 0x18 */ float field_0x18; /* flag 0x20 */
    /* 0x1C */ float field_0x1C; /* flag 0x40 */
    /* 0x20 */ s32 field_0x20;   /* flag 0x80 */
    /* 0x24 */ s32 field_0x24;   /* flag 0x100 */
    /* 0x28 */ s32 field_0x28;   /* flag 0x200 */
    /* 0x2C */ float field_0x2C; /* flag 0x400 */
    /* 0x30 */ float field_0x30; /* flag 0x800 */
};

/* Reads every track of motion at time into sample, as fn_8000F9E8 does for a camera motion
 * (behaviour from its body). Not matching: the switch's case bodies are laid out in another
 * order (the original's start with the flag 0x1 track, this build's with flag 0x80), so 27 rows
 * differ in branch targets and block order. */
extern "C" void fn_80010BF8(UnkCameraLightSample_80010BF8 *sample,
                            const UnkCameraMotion_80012510 *motion, float time) {
    const UnkCameraTrack_8000F9E8 *track = motion->field_0x10;

    sample->m_flags = 0;
    for (s32 i = 0; i < motion->field_0xC; i++, track++) {
        switch (track->field_0x0 & ~0xFF) {
        case 0x100:
            if (fn_80011A34(&sample->field_0x14, track, time)) {
                sample->m_flags |= 0x10;
            }
            break;
        case 0x200:
            if (fn_80011A34(&sample->field_0x18, track, time)) {
                sample->m_flags |= 0x20;
            }
            break;
        case 0x400:
            if (fn_80011A34(&sample->field_0x1C, track, time)) {
                sample->m_flags |= 0x40;
            }
            break;
        case 0x800:
            if (fn_8001188C(&sample->field_0x20, track, time)) {
                sample->m_flags |= 0x80;
            }
            break;
        case 0x1000:
            if (fn_8001188C(&sample->field_0x24, track, time)) {
                sample->m_flags |= 0x100;
            }
            break;
        case 0x2000:
            if (fn_8001188C(&sample->field_0x28, track, time)) {
                sample->m_flags |= 0x200;
            }
            break;
        case 0x200000:
            if (fn_80011A34(&sample->field_0x4, track, time)) {
                sample->m_flags |= 0x1;
            }
            break;
        case 0x400000:
            if (fn_80011A34(&sample->field_0x8, track, time)) {
                sample->m_flags |= 0x2;
            }
            break;
        case 0x800000:
            if (fn_80011A34(&sample->field_0xC, track, time)) {
                sample->m_flags |= 0x4;
            }
            break;
        case 0x2000000:
            if (fn_80011A34(&sample->field_0x10, track, time)) {
                sample->m_flags |= 0x8;
            }
            break;
        case 0x4000000:
            if (fn_80011A34(&sample->field_0x2C, track, time)) {
                sample->m_flags |= 0x400;
            }
            break;
        case 0x8000000:
            if (fn_80011A34(&sample->field_0x30, track, time)) {
                sample->m_flags |= 0x800;
            }
            break;
        }
    }
}

/* Convert one key of a track: the words of keys of 1 to 4 words (behaviour from their bodies). */
extern "C" void fn_8001102C(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
    SwapWord(&key[2]);
    SwapWord(&key[3]);
}

extern "C" void fn_800110B0(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
}

extern "C" void fn_800110F4(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
    SwapWord(&key[2]);
    SwapWord(&key[3]);
}

/* The keys of fn_80011178 and fn_80011220 start with two halfwords. */
extern "C" void fn_80011178(u32 *key) {
    SwapHalf(&key[0]);
    SwapHalf(reinterpret_cast<u8 *>(&key[0]) + 2);
    SwapWord(&key[1]);
    SwapWord(&key[2]);
}

extern "C" void fn_800111DC(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
}

extern "C" void fn_80011220(u32 *key) {
    SwapHalf(&key[0]);
    SwapHalf(reinterpret_cast<u8 *>(&key[0]) + 2);
}

/* Not matching: at six places the counter and pointer increments are scheduled in the other order
 * (12 rows). */
extern "C" void fn_80011244(UnkCameraMotion_80011244 *motion) {
    SwapWord(&motion->field_0x0);
    SwapWord(&motion->field_0x4);
    SwapWord(&motion->field_0x8);
    SwapWord(&motion->trackCount);
    UnkCameraTrack_80011244 *track = motion->tracks;
    for (int i = 0; i < motion->trackCount; i++, track++) {
        SwapWord(&track->type);
        SwapWord(&track->keyKind);
        SwapWord(&track->field_0x8[0]);
        SwapWord(&track->field_0x8[1]);
        SwapWord(&track->field_0x8[2]);
        SwapWord(&track->field_0x8[3]);
        SwapWord(&track->field_0x8[4]);
        SwapWord(&track->keyCount);
        SwapWord(&track->field_0x20);
        switch (track->type & 0xFF) {
        case 1:
            switch (track->keyKind & 0xFFFF) {
            case 2:
            case 4: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++, key += 2) {
                    fn_800110B0(key);
                }
                break;
            }
            case 0x20: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++, key += 4) {
                    fn_8001102C(key);
                }
                break;
            }
            }
            break;
        case 8:
            switch (track->keyKind & 0xFFFF) {
            case 2:
            case 4: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++, key += 2) {
                    fn_800111DC(key);
                }
                break;
            }
            case 0x20: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++, key += 4) {
                    fn_800110F4(key);
                }
                break;
            }
            }
            break;
        case 16:
        case 18:
            switch (track->keyKind & 0xFFFF) {
            case 2:
            case 4: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++, key += 1) {
                    fn_80011220(key);
                }
                break;
            }
            case 0x20: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++, key += 3) {
                    fn_80011178(key);
                }
                break;
            }
            }
            break;
        }
    }
}

/* Stores the values of the light motion at time in chunk's record when the motion's key kind
 * (the low half of its first word) is 4 (behaviour from its body). The value of flag 0x800
 * overwrites that of flag 0x400 in the same word, as in the original. */
extern "C" void fn_80010EE0(UnkCameraLightChunk_800106B4 *chunk,
                            const UnkCameraMotion_80012510 *motion, float time) {
    if ((motion->field_0x0 & 0xFFFF) != 4) {
        return;
    }
    UnkCameraLight_800106B4 *light = chunk->light;
    UnkCameraLightSample_80010BF8 sample;
    sample.m_flags = 0;
#ifndef SHADOW_MATCHING
    sample.field_0x20 = 0;
    sample.field_0x24 = 0;
    sample.field_0x28 = 0;
#endif
    fn_80010BF8(&sample, motion, time);
    light->values.flags = sample.m_flags;
    if (sample.m_flags & 0x1) {
        light->values.field_0x4 = sample.field_0x4;
    }
    if (sample.m_flags & 0x2) {
        light->values.field_0x8 = sample.field_0x8;
    }
    if (sample.m_flags & 0x4) {
        light->values.field_0xC = sample.field_0xC;
    }
    if (sample.m_flags & 0x8) {
        light->values.field_0x14 = sample.field_0x10;
    }
    switch (chunk->type & 0xFF) {
    case 1:
        //! @bug The three integers are copied without testing flags 0x80, 0x100 and 0x200, so a
        //! motion without those tracks copies uninitialised stack words. Builds without
        //! SHADOW_MATCHING clear them before sampling.
        light = chunk->light;
        light->values.field_0x18.i[0] = sample.field_0x20;
        light->values.field_0x18.i[1] = sample.field_0x24;
        light->values.field_0x18.i[2] = sample.field_0x28;
        break;
    case 2:
        light = chunk->light;
        if (sample.m_flags & 0x10) {
            light->values.field_0x18.f[0] = sample.field_0x14;
        }
        if (sample.m_flags & 0x20) {
            light->values.field_0x18.f[1] = sample.field_0x18;
        }
        if (sample.m_flags & 0x40) {
            light->values.field_0x18.f[2] = sample.field_0x1C;
        }
        if (sample.m_flags & 0x400) {
            light->values.field_0x18.f[3] = sample.field_0x2C;
        }
        if (sample.m_flags & 0x800) {
            light->values.field_0x18.f[3] = sample.field_0x30;
        }
        break;
    }
}
