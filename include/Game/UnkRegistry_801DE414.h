#ifndef GAME_UNKREGISTRY_801DE414_H
#define GAME_UNKREGISTRY_801DE414_H

#include "rw/rpworld.h"
#include "Game/Singleton.h"
#include "Game/UnkString_8004F888.h"
#include <dolphin/types.h>
#include <map>
#include "layout_check.h"

/* A registered clump and the number of its users (placeholder name; member names inferred from
 * fn_801DE0EC, which registers a clump with one user, and fn_801DDFDC, which erases the entry when
 * the count reaches 0). The registry neither copies nor frees the clump: the first registration
 * under a name stores its pointer, and later registrations under that name only add to the count
 * and keep that pointer. fn_801DE1F0 passes the stored pointer to AddClumpDMorphTime on every
 * update, without testing it, until fn_801DDFDC erases the entry at the name's last release, so a
 * registered clump must stay valid until then (requirement inferred from these functions). */
struct UnkClumpEntry_801DE0EC {
    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ int m_count;
};
CHECK_SIZEOF(UnkClumpEntry_801DE0EC, 0x8);

/* The registry of named clumps (placeholder name). The constructor is
 * fn_801DE414 and the destructor fn_801DE2E8, both in Game/DeltaMorphAnimManagerTask.cpp. Each
 * name maps to its clump and the number of users that registered it; DeltaMorphAnimManagerTask
 * passes the frame time to every clump (fn_801DE1F0). The member name is inferred. */
class UnkRegistry_801DE414 {
  public:
    UnkRegistry_801DE414();
    ~UnkRegistry_801DE414();

    /* 0x00 */ std::map<std::string, UnkClumpEntry_801DE0EC> m_clumps;
};
CHECK_SIZEOF(UnkRegistry_801DE414, 0x10);

extern "C" {
/* Registers the clump under name, or counts another user of it when the name is known (behaviour
 * inferred from the body). Returns true when it adds a new entry, false when the name is already
 * registered. */
bool fn_801DE0EC(UnkRegistry_801DE414 *registry, const std::string &name, RpClump *clump);
/* Releases one user of the entry under name; the entry goes with the last one (behaviour inferred
 * from the body). */
void fn_801DDFDC(UnkRegistry_801DE414 *registry, const std::string &name);
/* Passes dt to AddClumpDMorphTime with every registered clump (behaviour from its body). */
void fn_801DE1F0(UnkRegistry_801DE414 *registry, float dt);
}

/* Inferred from the cached pointer, local instance and destructor registration at
 * USA (GUPE8P) 0x80130B2C. */
typedef Sonicteam::System::Singleton<UnkRegistry_801DE414,
                                     Sonicteam::System::CreateStatic<UnkRegistry_801DE414> >
    UnkRegistry_801DE414Singleton;

#endif
