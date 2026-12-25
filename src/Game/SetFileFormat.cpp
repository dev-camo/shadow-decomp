/* The byte order of the set files and of setid.bin, and the set files' tag (USA (GUPE8P)
 * 0x800CB304-0x800CB3AC). File name inferred; the original name is unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The tag, the pointer to it and the format of SwapSetFileHeader follow each other in .sdata2
 * (0x805F30D0-0x805F30E3). The tag stands on an 8-byte boundary, where a new file starts, and not
 * directly behind the zero that the constructor of SetAdapterRecord loads (0x805F30C8).
 * That the two functions for setid.bin belong here and not to the paths is inferred from what they
 * do. */
#include "Game/SetFileFormat.h"
#include "Game/fn_80043C58.h"

const char *const g_setFileMagic = "sky2";

extern "C" {

void SwapSetFileHeader(SetFileHeader *header) {
    static const char *s_format = "ccccii";
    fn_80043C58(header, s_format, 1);
}

void SwapSetIdHeader(SetIdHeader *header) {
    fn_80043D0C(&header->count, sizeof(header->count));
}

void SwapSetIdEntry(SetIdEntry *entry) {
    fn_80043D0C(&entry->kind, sizeof(entry->kind));
    fn_80043D0C(entry->stageMask, sizeof(entry->stageMask));
}

} // extern "C"
