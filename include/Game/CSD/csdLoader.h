#ifndef GAME_CSD_CSDLOADER_H
#define GAME_CSD_CSDLOADER_H

#include <dolphin/types.h>
#include "Game/CSD/csdAccess.h"

/* The functions of csdLoader.cpp, which reads the project file and its container. Names are
 * inferred from that code. */
namespace Chao {
namespace CSD {

/* Splits the contents of a project file into its two parts, each in a new buffer from the
 * library's allocator (the second is null, with size 0, when the file has only one part).
 * Files starting with the signature "CPAF" or its byte-reversed form "FAPC" have a size word
 * before each part, byte-reversed in the second form; any other file is the first part as is.
 * Requires a readable four-byte tag and, for tagged files, both four-byte lengths and their
 * complete payloads. The caller supplies valid data; the lengths are not bounds-checked. */
void ExtractFileParts(void **part1, u32 *size1, void **part2, u32 *size2, void *file, u32 fileSize);

/* Resolves the pointers of a project file's contents and stores the project data in *project, which
 * is left null when the file is not a project file (names are inferred). */
void ResolveProject(Project **project, void *file);

/* ResolveProject, then NormalizeProject on the result. */
void LoadProject(Project **project, void *file);

/* Completes the flags of the elements of a project's scenes. */
void NormalizeProject(Project *project);

} // namespace CSD
} // namespace Chao

#endif
