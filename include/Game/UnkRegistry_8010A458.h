#ifndef GAME_UNKREGISTRY_8010A458_H
#define GAME_UNKREGISTRY_8010A458_H

#include "Game/Singleton.h"
#include "Game/UnkString_8004F888.h"
#include <dolphin/types.h>
#include <map>
#include "layout_check.h"

/* The value that UnkRegistry_8010A458 keeps for each name (placeholder name; member names
 * inferred): the resource that the first user registered and the number of users. The registry
 * passes the resource to UpdateClumpUVAnim as a clump, and HintRing and EffectObjectPJS register
 * their clumps; Register keeps the untyped parameter that its callers' objects reference. The
 * registry never frees the resource: the first registration under a name stores its pointer (even a
 * null one), and later registrations under that name only add to the count and keep the first
 * pointer, even when they pass a different one. The first-registered resource must therefore stay
 * valid until the last release of the name erases the entry, because Update passes it to
 * UpdateClumpUVAnim every Update until then (requirement inferred from the code). */
struct UnkRegistryEntry_8010A458 {
    /* 0x0 */ void *m_resource;
    /* 0x4 */ int m_count;
};
CHECK_SIZEOF(UnkRegistryEntry_8010A458, 0x8);

/* A map from a name to the resource registered under it and its number of users (placeholder name
 * after its accessor, USA (GUPE8P) 0x8010A458; the class has no RTTI; method and member names
 * inferred). Its functions are in Game/TextureUVAnimManagerTask.cpp, whose task passes it its
 * Update argument. */
class UnkRegistry_8010A458 : public Sonicteam::System::Singleton<UnkRegistry_8010A458> {
  public:
    typedef std::map<std::string, UnkRegistryEntry_8010A458> EntryMap;

    /* Both clear the map. */
    UnkRegistry_8010A458();
    ~UnkRegistry_8010A458();
    /* Releases one reference to the named entry and erases it after its last user. The
     * by-value string parameter is confirmed by the North American Xbox release (0x62F40). */
    void Unregister(std::string name);
    /* Adds one reference to the named entry, or creates the entry for resource with one reference
     * when there is none; returns true when it created the entry and false otherwise. The
     * by-value string parameter and bool return are confirmed by the North American Xbox release
     * (0x62D30). */
    bool Register(std::string name, void *resource);
    /* Calls UpdateClumpUVAnim for each entry's resource with dt and -1.0f, in key order. */
    void Update(float dt);

    /* 0x00 */ EntryMap m_entries;

  private:
    /* Registry copying has not been recovered. */
    UnkRegistry_8010A458(const UnkRegistry_8010A458 &);
    UnkRegistry_8010A458 &operator=(const UnkRegistry_8010A458 &);
};
CHECK_SIZEOF(UnkRegistry_8010A458, 0x10);

#endif
