#ifndef GAME_CSDONESHOT_H
#define GAME_CSDONESHOT_H

/* CsdOneShot (class name from RTTI, base Task, 0x138 bytes): task that asynchronously loads a
 * CSD project file, plays one named scene/motion to completion, and marks itself dead
 * (Task::m_flags |= 1). Defined in src/Game/CsdOneShot.cpp; callers only construct instances
 * through CreateCsdOneShot. */
class CsdOneShot;

/* Resolves file via TCsdSystem::Instance()->fn_800423B8(file, 0) and checks
 * FileManager::Instance()->m_exists(path); if present, allocates and constructs a 0x138-byte
 * CsdOneShot under task group 3 (TaskManager::Instance()->GetTaskRoot(3)) and returns it (null on
 * allocation failure or when the file check fails). Name inferred; confirmed cdecl (free or static
 * member function) in the North American Xbox release at 0x28AD90. Requires file, scene, and
 * motion to be non-null NUL-terminated strings shorter than 0x20 bytes each, and requires the
 * file/CSD/render/task managers to be live.
 *
 * Returning non-null only means the file check and allocation succeeded; it does not establish that
 * LoadAsync accepted the async load request (StartLoad ignores the queue return value, leaving the
 * task in state 2 and still registering it with InitManager). The shared file-scope FileRequest
 * must remain undisturbed while LoadAsync copies it into its queue, the completion callback must
 * dispatch only after StartLoad finishes and while the task is live, and the draw callback must
 * neither run before construction finishes nor after teardown starts. */
CsdOneShot *CreateCsdOneShot(const char *file, const char *scene, const char *motion);

#endif
