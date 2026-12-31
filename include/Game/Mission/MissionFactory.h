#ifndef GAME_MISSION_MISSIONFACTORY_H
#define GAME_MISSION_MISSIONFACTORY_H

#include "Game/Mission/Mission.h"
#include "boost/shared_ptr.hpp"
#include <map>
#include "layout_check.h"

/* What MissionFactory knows of a mission (struct and member names inferred, Info after
 * RegistInfo). */
struct MissionInfo {
    /* RegistInfo stores the four words in place; the PS2 release (SLUS-21261) has a copy of the
     * constructor (0x4292D0), which it calls. */
    MissionInfo(int kind, int group) : kind(kind), group(group), maxCount(1), failureCount(0) {}

    /* 0x0 */ int kind;  /* a Mission::Kind; an int, since the PS2 release stores a word */
    /* 0x4 */ int group; /* the EnemyGroup of an EnemyMission, 0 for the other kinds */
    /* The numbers of TGameDefaultParam's MISSIONCOUNT keys, or 1 and 0. The first is the number
     * that completes the mission, or the time limit in seconds for Kind::Timer and Kind::TimerGoal.
     * The second is the number of failures that ends a mission of Kind::Count, and the time limit
     * for Kind::TimerCount. */
    /* 0x8 */ int maxCount;
    /* 0xC */ int failureCount;
};
CHECK_SIZEOF(MissionInfo, 0x10);

/* MissionFactory: what is known of each mission, and the function that creates it. MissionManager
 * holds one. The class has no type record; its name and that of RegistInfo come from the North
 * American Xbox release, whose RegistInfo (0x22F530) has the message "MissionFactory::RegistInfo()
 * MissionId:[%d] is already registed. So, overwrited." (0x46F0A0) and is called by the constructor
 * (0x22F5C0) with the same 41 ids. The text does not tell whether the class stands in the namespace
 * Mission. The other names are inferred. */
class MissionFactory {
  public:
    /* Registers the missions 0 to 40. */
    MissionFactory();
    ~MissionFactory();
    /* Adds MissionInfo(kind, group) for id unless id has an entry: insert keeps the old one,
     * whatever the message says. */
    void RegistInfo(int id, int kind, int group);
    /* Creates the mission with id: an object of the class for its kind, or null when the id is not
     * registered (StageInfo uses -1 for a mission that a stage does not have), when the kind is
     * unknown or when the allocation fails. If allocating the shared pointer's count fails, the
     * count's constructor deletes the mission and passes std::bad_alloc to
     * boost::throw_exception. */
    boost::shared_ptr<Mission::Mission> CreateMission(int id, Mission::Type::Id type) const;
    /* The entry of id, or null when it has none. */
    const MissionInfo *GetInfo(int id) const;
    /* Replaces the entry of id when it has one. */
    void SetInfo(int id, const MissionInfo &info);

  private:
    /* 0x0 */ std::map<int, MissionInfo> m_infos;

    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. */
    MissionFactory(const MissionFactory &);
    MissionFactory &operator=(const MissionFactory &);
};
CHECK_SIZEOF(MissionFactory, 0x10);

#endif
