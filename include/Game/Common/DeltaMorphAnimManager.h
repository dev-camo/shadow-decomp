#ifndef GAME_COMMON_DELTAMORPHANIMMANAGER_H
#define GAME_COMMON_DELTAMORPHANIMMANAGER_H

#include "rw/rpworld.h"
#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include <string>
#include <map>
#include "layout_check.h"

/* A registered clump and the number of its users (names inferred from Register, which adds a clump
 * with one user, and Unregister, which erases the entry when the count reaches 0). The manager
 * neither copies nor frees the clump: the first registration under a name stores its pointer, and
 * later registrations under that name only add to the count and keep that pointer. Update passes
 * the stored pointer to AddClumpDMorphTime on every update, without testing it, until Unregister
 * erases the entry at the name's last release, so a registered clump must stay valid until then
 * (requirement inferred from these functions). */
struct DeltaMorphAnimEntry {
    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ int m_count;
};
CHECK_SIZEOF(DeltaMorphAnimEntry, 0x8);

/* Plays the morph animations of the clumps that are registered with it: a map from a name to the
 * clump registered under it and its number of users. The class has no RTTI; its name is inferred
 * from DeltaMorphAnimManagerTask, the task that passes it the frame time and in whose file its
 * functions are. The name of the member is inferred, too. */
class DeltaMorphAnimManager {
  public:
    DeltaMorphAnimManager();
    ~DeltaMorphAnimManager();

    /* The next three are members in the North American Xbox release (0x54630, 0x54840, 0x53D40),
     * which passes the strings by value. Their names are inferred.
     *
     * Registers the clump under name, or counts another user of it when the name is known. Returns
     * true when it adds a new entry, false when the name is already registered. */
    bool Register(std::string name, RpClump *clump);
    /* Releases one user of the entry under name; the entry goes with the last one. */
    void Unregister(std::string name);
    /* Passes dt to AddClumpDMorphTime with every registered clump. */
    void Update(float dt);

    /* 0x00 */ std::map<std::string, DeltaMorphAnimEntry> m_clumps;
};
CHECK_SIZEOF(DeltaMorphAnimManager, 0x10);

/* Inferred from the cached pointer, local instance and destructor registration at USA (GUPE8P)
 * 0x80130B2C. */
typedef Sonicteam::System::Singleton<DeltaMorphAnimManager,
                                     Sonicteam::System::CreateStatic<DeltaMorphAnimManager> >
    DeltaMorphAnimManagerSingleton;

#endif
