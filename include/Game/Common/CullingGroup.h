#ifndef GAME_COMMON_CULLINGGROUP_H
#define GAME_COMMON_CULLINGGROUP_H

/* The groups of the collision objects. CharaColliManager keeps one list of objects for each group,
 * and an object or a query of one group meets only the groups that the table in
 * CullingGroup.cpp allows.
 *
 * "Culling group" is the original's word: the North American Xbox release prints
 * "GadgetModelInfo::EnableCollisionSetting : illegal culling group". The enumeration and its names
 * are inferred from the objects that get each group, in the code and in the gadgets' data files,
 * and from the queries that pass it. A group whose purpose is not known has its number as its
 * name. */
enum CullingGroup {
    /* Meets every group but the last. A few gadgets, and the queries that look for anything. */
    CULLING_GROUP_ALL,
    /* Meets what PLAYER meets except PLAYER and PLAYER_ATTACK. The birds, and the queries of moving
     * vehicles, thrown bombs and dropped weapons. */
    CULLING_GROUP_1,
    /* The players and the vehicles. */
    CULLING_GROUP_PLAYER,
    CULLING_GROUP_PLAYER_ATTACK,
    /* The bosses and the flying enemies. Meets neither gadgets nor enemies. */
    CULLING_GROUP_BOSS,
    CULLING_GROUP_ENEMY,
    CULLING_GROUP_ENEMY_ATTACK,
    /* Most gadgets. They do not meet each other. */
    CULLING_GROUP_GADGET,
    /* Gadgets that meet each other and GADGET, but neither PLAYER_ATTACK nor ENEMY_ATTACK. Also
     * what gadgets pass to look for the ground or for something in their way. */
    CULLING_GROUP_8,
    /* Not used. The E3 2005 prototype (G9SJ8P) does not have it: there the next six groups are 9 to
     * 14. */
    CULLING_GROUP_9,
    /* What a player touches or walks through: rings, dash panels, hints, doors, fire. */
    CULLING_GROUP_TRIGGER,
    CULLING_GROUP_11, /* not used */
    /* Only for queries: the search for the ground below a player, an enemy or a boss. */
    CULLING_GROUP_GROUND_SEARCH,
    /* Only for queries: what stands between a camera and its target. */
    CULLING_GROUP_CAMERA,
    /* Areas that are tested one by one (CharaColliManager::IsHit): the cameras' and the rain's. */
    CULLING_GROUP_AREA,
    CULLING_GROUP_EXPLOSION,
    /* The areas in which SetSeLoop and SetSeOneShot play their sounds. */
    CULLING_GROUP_SOUND,
    CULLING_GROUP_17, /* not used; meets no group */
    CULLING_GROUP_COUNT
};

/* Gives the CharaColliManager one list per culling group and the table of the groups that meet.
 * CharaColliManageTask's constructor calls it when a stage starts (name inferred). */
void SetupCullingGroups();

#endif
