#ifndef GAME_CSDONESHOT_H
#define GAME_CSDONESHOT_H

/* CsdOneShot (class name from RTTI, base Task, 0x138 bytes): task that asynchronously loads a
 * CSD project file, plays one named scene/motion to completion, and marks itself dead
 * (Task::m_flags |= 1). Defined in src/Game/CsdOneShot.cpp; callers only construct instances
 * through fn_8035367C. */
class CsdOneShot;

extern "C" {
/* Resolves file via fn_800423B8(fn_8003F8D4(), file, 0) and checks fn_800371D8()->field_0x4(path);
 * if present, allocates and constructs a 0x138-byte CsdOneShot under task group 3
 * (fn_801EB304(fn_8001C4F8(), 3)) and returns it (null on allocation failure or when the file
 * check fails). Requires file, scene, and motion to be non-null NUL-terminated strings shorter
 * than 0x20 bytes each, and requires the file/CSD/render/task managers to be live. Note that the
 * async load reuses a single file-scope UnkFileRequest_80045044 with raw `this` in userData. */
CsdOneShot *fn_8035367C(const char *file, const char *scene, const char *motion);
}

#endif
