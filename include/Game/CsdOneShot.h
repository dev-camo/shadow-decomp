#ifndef GAME_CSDONESHOT_H
#define GAME_CSDONESHOT_H

/* CsdOneShot (class name from RTTI, base Task, 0x138 bytes): task that asynchronously loads a
 * CSD project file, plays one named scene/motion to completion, and marks itself dead
 * (Task::m_flags |= 1). Defined in src/Game/CsdOneShot.cpp; callers only construct instances
 * through fn_8035367C. */
class CsdOneShot;

extern "C" {
/* Resolves file via TCsdSystem::Instance()->fn_800423B8(file, 0) and checks
 * UnkFileManager_800371D8::Instance()->m_exists(path); if present, allocates and constructs a
 * 0x138-byte CsdOneShot under task group 3 (UnkTaskManager_8001C4F8::Instance()->GetLayer(3)) and
 * returns it (null on allocation failure or when the file check fails). Requires file, scene, and
 * motion to be non-null NUL-terminated strings shorter than 0x20 bytes each, and requires the
 * file/CSD/render/task managers to be live.
 *
 * Returning non-null only means the file check and allocation succeeded; it does not establish
 * that LoadAsync accepted the async load request (StartLoad ignores the queue return value,
 * leaving the task in state 2 and still registering it with the 0x80014B90 manager). The shared
 * file-scope UnkFileRequest_80045044 must remain undisturbed while LoadAsync copies it into its
 * queue, the completion callback must dispatch only after StartLoad finishes and while the task
 * is live, and the draw callback must neither run before construction finishes nor after teardown
 * starts. */
CsdOneShot *fn_8035367C(const char *file, const char *scene, const char *motion);
}

#endif
