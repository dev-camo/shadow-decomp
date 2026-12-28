#ifndef GAME_PJSEVENTOBJECTLIST_H
#define GAME_PJSEVENTOBJECTLIST_H

#include "Game/TPjsEventActionModelMotion.h"
#include "layout_check.h"

class TOneFile;
class TPjsEventActionScene;

/* A record of the second kind of actor table (placeholder name). */
struct UnkSceneActorB_80170C58 {
    /* The actor's name; empty for a free record (fn_801720D8). */
    /* 0x00 */ char field_0x0[0x2C];
    /* The record's actor, or null. */
    /* 0x2C */ TPjsEventActionModelMotion *field_0x2C;
};
CHECK_SIZEOF(UnkSceneActorB_80170C58, 0x30);

/* The scene's second kind of actor table (placeholder name): 32 records and the scene that owns the
 * table, which the actors receive as their owner. */
struct UnkSceneTableB_80170C58 {
    /* Empties the records and zeroes the times; the scene sets the owner. */
    UnkSceneTableB_80170C58();
    ~UnkSceneTableB_80170C58();

    /* 0x000 */ UnkSceneActorB_80170C58 field_0x0[32];
    /* The previous and the current time of the actors' update. */
    /* 0x600 */ float field_0x600;
    /* 0x604 */ float field_0x604;
    /* 0x608 */ TPjsEventActionScene *field_0x608;

    /* Whether any actor is still loading (IsLoading). */
    bool fn_80172400();
    /* As UnkSceneTableA_80170C58::ReleaseActor.
     *
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * fn_80172468 stays a call in the destructor (USA (GUPE8P) 0x801724F0), and the North American
     * Xbox release checks the index against 32 (0x22C610). Revisit when a release with a copy turns
     * up. */
    void ReleaseActor(int index) {
        if (field_0x0[index].field_0x0[0] != 0) {
            delete field_0x0[index].field_0x2C;
            field_0x0[index].field_0x2C = 0;
            field_0x0[index].field_0x0[0] = '\0';
        }
    }
    /* Destroys the actors of the named records and empties the names. */
    void fn_80172468();
    void fn_80171FE0(float time);
    void fn_80172064(bool visible);
    /* Gives archive entry index to the actor its name belongs to: .DFF as its model (LoadClump),
     * .MTN as a motion for the cut after "_CT" (LoadMotion), .BON (LoadBone). Returns false for
     * other kinds. */
    bool fn_80172248(TOneFile *archive, int index);
    /* Returns the record of the actor that fileName belongs to, creating the actor in the first
     * free record when none has its name; null when the table is full. */
    UnkSceneActorB_80170C58 *fn_801720D8(const char *fileName);
};
CHECK_SIZEOF(UnkSceneTableB_80170C58, 0x60C);

#endif
