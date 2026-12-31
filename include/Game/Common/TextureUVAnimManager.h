#ifndef GAME_COMMON_TEXTUREUVANIMMANAGER_H
#define GAME_COMMON_TEXTUREUVANIMMANAGER_H

#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include <string>
#include <map>
#include "layout_check.h"

/* The value that TextureUVAnimManager keeps for each name (names inferred): the resource that the
 * first user registered and the number of users. The manager passes the resource to
 * UpdateClumpUVAnim as a clump, and HintRing and EffectObjectPJS register their clumps; Register
 * keeps the untyped parameter that its callers' objects reference. The manager never frees the
 * resource: the first registration under a name stores its pointer (even a null one), and later
 * registrations under that name only add to the count and keep the first pointer, even when they
 * pass a different one. The first-registered resource must therefore stay valid until the last
 * release of the name erases the entry, because Update passes it to UpdateClumpUVAnim every Update
 * until then (requirement inferred from the code). */
struct TextureUVAnimEntry {
    /* 0x0 */ void *m_resource;
    /* 0x4 */ int m_count;
};
CHECK_SIZEOF(TextureUVAnimEntry, 0x8);

/* Moves the texture coordinates of the clumps that are registered with it: a map from a name to the
 * resource registered under it and its number of users. The class has no RTTI; its name is inferred
 * from TextureUVAnimManagerTask, the task that passes it its Update argument and in whose file its
 * functions are. The names of the members are inferred, too. */
class TextureUVAnimManager : public Sonicteam::System::Singleton<TextureUVAnimManager> {
  public:
    typedef std::map<std::string, TextureUVAnimEntry> EntryMap;

    /* Both clear the map. */
    TextureUVAnimManager();
    ~TextureUVAnimManager();
    /* Releases one reference to the named entry and erases it after its last user. The by-value
     * string parameter is confirmed by the North American Xbox release (0x62F40). */
    void Unregister(std::string name);
    /* Adds one reference to the named entry, or creates the entry for resource with one reference
     * when there is none; returns true when it created the entry and false otherwise. The by-value
     * string parameter and bool return are confirmed by the North American Xbox release
     * (0x62D30). */
    bool Register(std::string name, void *resource);
    /* Calls UpdateClumpUVAnim for each entry's resource with dt and -1.0f, in key order. */
    void Update(float dt);

    /* 0x00 */ EntryMap m_entries;

  private:
    /* Copying the manager has not been recovered. */
    TextureUVAnimManager(const TextureUVAnimManager &);
    TextureUVAnimManager &operator=(const TextureUVAnimManager &);
};
CHECK_SIZEOF(TextureUVAnimManager, 0x10);

#endif
