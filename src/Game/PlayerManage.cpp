/* Player list management. The filename is inferred from Player::PlayerManageUnit's RTTI;
 * the original filename is unknown. */
#include "Game/PlayerManage.h"
#include "Game/Player.h"
#include <vector>
#include "layout_check.h"

s32 lbl_805EE588;

namespace Player {

/* Class name from the counted-pointer RTTI. Each list entry owns one player's shared pointer. */
class PlayerManageUnit {
  public:
    explicit PlayerManageUnit(const boost::shared_ptr<Player> &player);
    ~PlayerManageUnit();

    /* 0x0 */ boost::shared_ptr<Player> field_0x0;
};
CHECK_SIZEOF(PlayerManageUnit, 0x8);

} // namespace Player

/* The manager returned by fn_80074194 (placeholder name). Its constructor reserves four list
 * entries. The list holds PlayerManageUnit objects through shared pointers. */
class UnkManager_80074194 {
  public:
    typedef std::vector<boost::shared_ptr<Player::PlayerManageUnit> > UnitList;

    UnkManager_80074194();
    ~UnkManager_80074194();

    /* 0x0 */ UnitList field_0x0;
};
CHECK_SIZEOF(UnkManager_80074194, 0xC);

namespace Player {

PlayerManageUnit::PlayerManageUnit(const boost::shared_ptr<Player> &player) : field_0x0(player) {}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
PlayerManageUnit::~PlayerManageUnit() {
    fn_80078B54(field_0x0.get());
}
#pragma auto_inline reset

} // namespace Player

UnkManager_80074194::UnkManager_80074194() {
    field_0x0.reserve(4);
}

UnkManager_80074194::~UnkManager_80074194() {}

void fn_800A8F08(UnkManager_80074194 *manager, const boost::shared_ptr<Player::Player> &player) {
    int id = -1;
    bool found;
    do {
        found = false;
        ++id;
        for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
             it != manager->field_0x0.end(); ++it) {
            boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
            if (unit->field_0x0->field_0x298 == id) {
                found = true;
                break;
            }
        }
    } while (found);

    fn_80077294(player.get(), id);
    manager->field_0x0.push_back(
        boost::shared_ptr<Player::PlayerManageUnit>(new Player::PlayerManageUnit(player)));
}

void fn_800A8E5C(UnkManager_80074194 *manager, const boost::shared_ptr<Player::Player> &player) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (unit->field_0x0 == player) {
            manager->field_0x0.erase(it);
            return;
        }
    }
}

void fn_800A8DFC(UnkManager_80074194 *manager) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        (*it)->field_0x0->fn_80073AA8();
    }
}

void fn_800A8D9C(UnkManager_80074194 *manager) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        (*it)->field_0x0->fn_80073A80();
    }
}

void fn_800A8D48(UnkManager_80074194 *manager) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        fn_800794C8((*it)->field_0x0.get());
    }
}

void fn_800A8CF4(UnkManager_80074194 *manager) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        fn_80079404((*it)->field_0x0.get());
    }
}

boost::weak_ptr<CharInfo> fn_800A8C54(UnkManager_80074194 *manager, s32 id) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (unit->field_0x0->field_0x54 == id) {
            return unit->field_0x0;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

boost::weak_ptr<CharInfo> fn_800A8B74(UnkManager_80074194 *manager, s32 id) {
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (unit->field_0x0->field_0x298 == id) {
            return unit->field_0x0;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

boost::weak_ptr<CharInfo> fn_800A8A7C(UnkManager_80074194 *manager, const Fn8040Vector3 *position) {
    boost::shared_ptr<CharInfo> nearest;
    float nearest_distance;
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (nearest.get() != 0) {
            float distance = fn_8040D180(position, &unit->field_0x0->m_position);
            if (nearest_distance > distance) {
                nearest = unit->field_0x0;
                nearest_distance = distance;
            }
        } else {
            nearest = unit->field_0x0;
            nearest_distance = fn_8040D180(position, &unit->field_0x0->m_position);
        }
    }
    return nearest;
}

boost::weak_ptr<CharInfo> fn_800A8810(UnkManager_80074194 *manager,
                                      const UnkSegment_80020A20 &segment) {
    boost::shared_ptr<CharInfo> nearest;
    float nearest_distance;
    for (UnkManager_80074194::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (nearest.get() != 0) {
            float distance = fn_8003C660(&unit->field_0x0->m_position, &segment, 0);
            if (nearest_distance > distance) {
                nearest = unit->field_0x0;
                nearest_distance = distance;
            }
        } else {
            nearest = unit->field_0x0;
            nearest_distance = fn_8003C660(&unit->field_0x0->m_position, &segment, 0);
        }
    }
    return nearest;
}

s32 lbl_805E4968 = 1;
