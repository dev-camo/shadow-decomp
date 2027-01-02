#ifndef GAME_MOTION_KEYFRAMEFILE_H
#define GAME_MOTION_KEYFRAMEFILE_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The files with the motions of cameras (.SNB) and lights (.SNN), which hold the values of a motion
 * at key frames. Their format is that of NN, a graphics library of SEGA, in its form for the
 * PlayStation 2. What the members of the records mean is known from the library's own records
 * (docs/PROVENANCE.md has the sources); the names of the types and functions are inferred.
 *
 * The archives on a disc of the GameCube releases have 222 .SNB files. Each holds one camera motion
 * in a chunk "NSMC", the relocations "NOF0" and the end chunk "NEND". There is no .SNN file. */

/* The header of a key frame file. It is laid out like a chunk: a tag, and the size of what follows
 * the second word. */
struct KeyFrameFile {
    /* "NSIF" while the file is as it was stored, with little-endian words and with offsets from the
     * first chunk in place of its pointers; "RSIF" after ConvertKeyFrameFile. */
    /* 0x00 */ char magic[4];
    /* 0x04 */ u32 size;
    /* The number of chunks with a motion: 1 in every file. */
    /* 0x08 */ u32 chunkCount;
    /* The offset of the first chunk from the start of the file, and the size of the chunks up to
     * the relocations. */
    /* 0x0C */ u32 dataOffset;
    /* 0x10 */ u32 dataSize;
    /* The offset of the relocations from the start of the file, and the size of their chunk. */
    /* 0x14 */ u32 relocationOffset;
    /* 0x18 */ u32 relocationSize;
    /* 1 in every file. */
    /* 0x1C */ u32 version;
};
CHECK_SIZEOF(KeyFrameFile, 0x20);

/* A chunk of a key frame file. */
struct KeyFrameFileChunk {
    /* The second character is the platform, 'S' for the PlayStation 2, in the chunks with a record:
     * "NSMC" and "NSML" for the motion of a camera and of a light (KeyFrameMotion), "NSCA" for a
     * camera (KeyFrameCamera) and "NSLI" for a light (KeyFrameLight). The game compares the last
     * three characters, but ConvertKeyFrameFile only the second and the third. */
    /* 0x0 */ char tag[4];
    /* The number of bytes from the end of this word to the next chunk. */
    /* 0x4 */ u32 size;
    /* The offset of the record from the start of the chunk. */
    /* 0x8 */ u32 dataOffset;
    /* 0 in every file. */
    /* 0xC */ u32 version;
};
CHECK_SIZEOF(KeyFrameFileChunk, 0x10);

/* The chunk "NOF0": where the pointers of the file are, as offsets from the first chunk. */
struct KeyFrameFileRelocations {
    /* 0x00 */ char tag[4];
    /* 0x04 */ u32 size;
    /* 0x08 */ u32 count;
    /* 0 in every file. */
    /* 0x0C */ u32 padding;
    /* 0x10 */ u32 offsets[1]; /* count of them */
};
CHECK_SIZEOF(KeyFrameFileRelocations, 0x14);

/* Makes a loaded file usable, in place: converts it unless that has been done. Returns 1, or 0 when
 * it is not a key frame file. ResourceOneFile does not test the result. On the PS2 it only adds the
 * address of the first chunk to the pointers (SLUS-21261, 0x3CB460). */
int PrepareKeyFrameFile(KeyFrameFile *file);
/* Returns the first chunk from chunk on whose last three characters are those of tag, or null when
 * the end chunk comes first. There must be one or the other: the function steps from chunk to chunk
 * by their sizes and does not know the end of the file. */
KeyFrameFileChunk *FindKeyFrameFileChunk(KeyFrameFileChunk *chunk, const char *tag);
/* Reverses the byte order of the file's words and adds the address of the first chunk to its
 * pointers, unless that has been done. Returns what PrepareKeyFrameFile does. */
int ConvertKeyFrameFile(KeyFrameFile *file);

#endif
