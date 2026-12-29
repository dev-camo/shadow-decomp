#ifndef GAME_TARGETMANAGETASK_H
#define GAME_TARGETMANAGETASK_H

#include "Game/CharInfo.h"
#include "Game/Singleton.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <list>
#include <vector>
#include "layout_check.h"

/* TargetManageTask (class name from RTTI, with Task as its only base): the task that
 * stageInitialize creates (call at USA 0x80178238) to draw the registered targets. Its constructor
 * stores "TargetManager" in m_name. */
class TargetManageTask : public Task {
  public:
    TargetManageTask(Task *parent) : Task(parent) {
        m_name = "TargetManager";
    }
    virtual ~TargetManageTask();
    /* Draws a sphere at every registered target while the manager's m_debugDraw is set; the
     * targets must be live (each one is locked and used without a null test). */
    virtual void Update(float dt);

  private:
    /* Copying is disabled in this reconstructed interface: a memberwise copy would duplicate
     * Task's tree links. Declared and not defined. */
    TargetManageTask(const TargetManageTask &);
    TargetManageTask &operator=(const TargetManageTask &);
};
CHECK_SIZEOF(TargetManageTask, 0x28);

/* TargetList (class name from RTTI, no bases): the list of weak pointers to every registered
 * target. */
class TargetList {
  public:
    TargetList();
    virtual ~TargetList();

    /* 0x04 */ std::list<boost::weak_ptr<Target> > m_targets;
};
CHECK_SIZEOF(TargetList, 0x10);

/* TargetSearchList (class name from RTTI, no bases): a vector of pointers to the weak pointers of
 * a TargetList that the filter members below narrow down. The filters move the entries they keep
 * to the front and store the new end in m_end. Entries past that point may include duplicates
 * of kept targets. The filter names are inferred from what they do.
 * The entries are the addresses of the weak pointers inside the source list's nodes, and a copy
 * copies those addresses, so the source list and the nodes it had must outlive every use of a
 * search list made from it (erasing a node leaves its entry dangling). Every filter except
 * ExcludeTarget dereferences the target that an entry locks to without a null test, so the entries
 * must lock to live targets. */
class TargetSearchList {
  public:
    typedef std::vector<const boost::weak_ptr<Target> *> Entries;

    /* Takes every target of list; m_end is the vector's end. */
    TargetSearchList(const TargetList &list);
    /* Copies the kept entries of other (begin() up to other.m_end); m_end is the new vector's end. */
    TargetSearchList(const TargetSearchList &other);
    virtual ~TargetSearchList();

    /* Removes the targets whose character info is info (nothing when info has expired). */
    void ExcludeCharacter(const boost::weak_ptr<CharInfo> &info);
    /* Removes the entries that lock to the same Target as target. */
    void ExcludeTarget(const boost::weak_ptr<Target> &target);
    /* Removes the targets for which the dot product of the normalised direction from position
     * to the target's point (see fn_801E8DE0) with direction is not greater than limit. */
    void KeepInCone(const Vector3 &position, const Vector3 &direction, float limit);
    /* Removes the targets whose character info has expired or is of another category. */
    void KeepCategory(CharInfo::Category category);
    /* Removes the targets with none of the bits of mask set in m_flags. */
    void KeepFlags(u32 mask);
    /* Removes the targets with any bit of mask set in m_flags. */
    void ExcludeFlags(u32 mask);
    /* Removes the targets that have bit 1 of m_flags set and fail the direction test at
     * 0x801E9014; targets without bit 1 are kept. */
    void KeepFacing(const Vector3 &position);
    /* Stores each kept target's squared distance to position in its field_0x4, then removes the
     * targets with field_0x4 greater than range * range. */
    void KeepInRange(const Vector3 &position, float range);
    /* Returns the kept target nearest to position (an empty weak pointer when none is kept). When
     * the first kept entry has expired it starts from the squared distance 999999.9f and replaces
     * that entry only with a live target strictly nearer than that, so it returns the expired first
     * entry when no later target is nearer. */
    boost::weak_ptr<Target> FindNearest(const Vector3 &position);

    /* Returns m_entries.begin() (name inferred). The original has an out-of-line copy (USA
     * 0x801E8878) that the copy constructor calls for other's entries. */
    Entries::const_iterator Begin() const {
        return m_entries.begin();
    }

    /* 0x04 */ Entries m_entries;
    /* 0x10 */ Entries::iterator m_end;

  private:
    TargetSearchList &operator=(const TargetSearchList &);
};
CHECK_SIZEOF(TargetSearchList, 0x14);

/* The target manager (placeholder class name: it has no RTTI), whose one instance Instance()
 * constructs on the first call. */
class UnkTargetManager_80060058 : public Sonicteam::System::Singleton<UnkTargetManager_80060058> {
  public:
    UnkTargetManager_80060058();
    ~UnkTargetManager_80060058();

    /* The E3 2005 prototype (G9SJ8P) calls this from the target debug screen for the
     * registration count and the selector. Its body at 0x8024E3E0 reads the list size at
     * manager + 8. Retail keeps the size helpers here and drops the getter. Name inferred. */
    int GetTargetCount() const;

    /* Returns a new TargetSearchList of the registered targets whose bit 0 of m_flags is set. The
     * new list is used without a null test, so the allocation must succeed, and every registered
     * target must be live (the flag test locks each one without a null test). */
    TargetSearchList *CreateSearchList();

    /* Adds target to the list and marks it as added with the bit 0x800000 of its flags; does
     * nothing when it has the mark. This and RemoveExpiredTargets are members in the North American
     * Xbox release (0x61D00, 0x61450); the names are inferred. */
    void AddTarget(boost::shared_ptr<Target> target);
    /* Removes the targets that no longer exist from the list. */
    void RemoveExpiredTargets();

    /* 0x00 */ bool m_debugDraw; /* TargetManageTask::Update draws the targets while set */
    /* 0x04 */ TargetList m_list;

  private:
    UnkTargetManager_80060058(const UnkTargetManager_80060058 &);
    UnkTargetManager_80060058 &operator=(const UnkTargetManager_80060058 &);
};
CHECK_SIZEOF(UnkTargetManager_80060058, 0x14);

extern "C" {
/* Creates the task under parent (behaviour from its body). */
TargetManageTask *fn_801E769C(Task *parent);
}

#endif
