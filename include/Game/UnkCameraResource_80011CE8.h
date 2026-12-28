#ifndef GAME_UNKCAMERARESOURCE_80011CE8_H
#define GAME_UNKCAMERARESOURCE_80011CE8_H

#include <dolphin/types.h>
#include "layout_check.h"

/* Chunked resource files as fn_80011CE8 reads them for the camera motions and the light of the
 * event scenes: a header that gives the offset of a chunk list, and the chunks it holds
 * (placeholder names). */

/* A chunk of a camera resource file (placeholder name): a four-character tag, the size of the data
 * that follows the 8-byte header, and, in the chunks that fn_80011CE8 reads, the offset of their
 * data from the chunk. Only those words are mapped. */
struct UnkCameraResourceChunk_800105C8 {
    /* 0x0 */ char m_tag[4];
    /* 0x4 */ u32 m_size;
    /* 0x8 */ s32 field_0x8;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCameraResourceChunk_800105C8, 0xC);

/* A camera resource file (placeholder name): only the offset of its chunk list at 0xC is mapped.
 */
struct UnkCameraResource_80011CE8 {
    /* 0x0 */ u8 field_0x0[0xC];
    /* 0xC */ s32 field_0xC;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCameraResource_80011CE8, 0x10);

extern "C" {
/* Returns the first chunk from chunks on whose tag's last three characters equal tag's, or null at
 * the chunk tagged "END" (behaviour from its body). It steps by each chunk's size plus the 8-byte
 * header (USA (GUPE8P) 0x80010608 to 0x8001062C) without a bound, so the chunks must contain a
 * match or an END chunk. The result points into the chunks' storage. */
UnkCameraResourceChunk_800105C8 *fn_800105C8(UnkCameraResourceChunk_800105C8 *chunks,
                                             const char *tag);
/* Returns the data of the resource's "NSMC" chunk for kind 2 (the camera motion that
 * ResourceManager::GetCameraMotion returns) or of its "NSML" chunk for kind 4, and null
 * for other kinds or when the chunk is missing (behaviour from its body). The resource must be
 * valid for every kind: the chunk list offset is read before the kind is tested (USA (GUPE8P)
 * 0x80011CFC). The offsets must stay inside the file, and the result points into the resource's
 * storage. */
void *fn_80011CE8(UnkCameraResource_80011CE8 *resource, int kind);
/* Makes a loaded .SNB or .SNN file (data) usable, in place: converts its byte order and turns its
 * offsets into pointers, unless that has been done (Game/fn_80010290.cpp). Returns 0 when data is
 * not such a file. PjsEventCamera and PjsEventLight test the result; ResourceOneFile does not. */
int fn_80010648(void *data);
}

#endif
