#ifndef GAME_PJSEVENTPLAYERLIST_H
#define GAME_PJSEVENTPLAYERLIST_H

#include <dolphin/types.h>
#include "Game/TPjsEventActionModelMotion.h"
#include "Game/WorldIndex.h"
#include "layout_check.h"

class TOneFile;
class TPjsEventActionScene;

/* The event model that an actor belongs to, an index into lbl_804C39E0 (names inferred). The PS2
 * release (SLUS-21261) reads and returns it as a signed byte (0x3008B4, 0x300F04), its compiler's
 * type for an enumeration with a negative enumerator. */
enum UnkEventModelId_80172E24 { EVENT_MODEL_NONE = -1, EVENT_MODEL_COUNT = 0x38 };

/* The part of a face that an actor is, an index into lbl_8052BA58 (names inferred from the tags
 * there). The PS2 release reads and returns it as an unsigned byte (0x3008C4, 0x300DE4). */
enum UnkFacePart_80172D90 {
    FACE_PART_NONE,
    FACE_PART_CHEEK,
    FACE_PART_EYEL,
    FACE_PART_HEAD,
    FACE_PART_COUNT
};

/* A record of the first kind of actor table (placeholder name). */
struct UnkSceneActorA_80170C58 {
    /* The actor's name; empty for a free record (fn_801726A0). */
    /* 0x00 */ char field_0x0[0x2C];
    /* The first model of lbl_804C39E0 whose name the actor's name contains. */
    /* 0x2C */ UnkEventModelId_80172E24 field_0x2C;
    /* The face part whose tag the actor's name contains; parts update after the other actors
     * (fn_80172560). */
    /* 0x30 */ UnkFacePart_80172D90 field_0x30;
    /* The record's actor, or null. */
    /* 0x34 */ TPjsEventActionModelMotion *field_0x34;
};
CHECK_SIZEOF(UnkSceneActorA_80170C58, 0x38);

/* The scene's first kind of actor table (placeholder name): 64 records and the scene that owns the
 * table, which the actors receive as their owner. */
struct UnkSceneTableA_80170C58 {
    /* Empties the records and zeroes the times; the scene sets the owner. */
    UnkSceneTableA_80170C58();
    ~UnkSceneTableA_80170C58();

    /* 0x000 */ UnkSceneActorA_80170C58 field_0x0[64];
    /* The previous and the current time of the actors' update. */
    /* 0xE00 */ float field_0xE00;
    /* 0xE04 */ float field_0xE04;
    /* 0xE08 */ TPjsEventActionScene *field_0xE08;

    /* Whether any actor is still loading (IsLoading). */
    bool fn_80172C30();
    /* Destroys the actor of record index and empties its name, if it has one.
     *
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * fn_80172C98, the loop over the records, stays a call in the destructor (USA (GUPE8P)
     * 0x80172D20), which the compiler does only to a function that contains a call that could be
     * expanded as well. The North American Xbox release expands this one too, but begins it with a
     * check of the index against 64 (0x22CB50). Inside the loop that check is pointless, so it is
     * that of a function that takes the index. Revisit when a release with a copy turns up. */
    void ReleaseActor(int index) {
        if (field_0x0[index].field_0x0[0] != 0) {
            delete field_0x0[index].field_0x34;
            field_0x0[index].field_0x34 = 0;
            field_0x0[index].field_0x0[0] = '\0';
        }
    }
    /* Destroys the actors of the named records and empties the names. */
    void fn_80172C98();
    void fn_80172560(float time);
    void fn_8017262C(bool visible);
    /* Gives archive entry index to the actor its name belongs to: .DFF as its model, with the world
     * index and opacity of its event model (LoadClump), .MTN as the motion of the clone after
     * "CLONE" for the cut after "_CT" (LoadMotion), .BON (LoadBone), .DMA (LoadDMorph). Returns
     * false for other kinds. */
    bool fn_801729F0(TOneFile *archive, int index);
    /* Returns the record of the actor that fileName belongs to, creating the actor in the first
     * free record when none has its name; null when the table is full. */
    UnkSceneActorA_80170C58 *fn_801726A0(const char *fileName);
    /* The first face part whose tag name contains (also without its pack prefix), or
     * FACE_PART_NONE. */
    UnkFacePart_80172D90 fn_80172D90(const char *name);
    /* The two-digit number after "CLONE" in name up to its first '.', or 0 without the tag. */
    int fn_80172868(const char *name);
    /* The actor of a record other than record with record's event model that is not a face part, or
     * null (name inferred). The North American Xbox release has it as a function of its own
     * (0x22CAB0), which fn_80172930 calls there too (0x22CB1C). */
    TPjsEventActionModelMotion *FindModelActor(const UnkSceneActorA_80170C58 *record) {
        for (int i = 0; i < 64; i++) {
            if (field_0x0[i].field_0x0[0] != 0 && &field_0x0[i] != record &&
                record->field_0x2C == field_0x0[i].field_0x2C &&
                field_0x0[i].field_0x30 == FACE_PART_NONE) {
                return field_0x0[i].field_0x34;
            }
        }
        return 0;
    }
    /* Attaches each named actor to node 0x1E of the actor of another record with the same event
     * model that is not a face part (AttachTo). */
    void fn_80172930();
};
CHECK_SIZEOF(UnkSceneTableA_80170C58, 0xE0C);

/* The event models that belong to the main actor table (placeholder name): a name that a file
 * name contains, the actor's world and its opacity (fn_801729F0). */
struct UnkEventModel_804C39E0 {
    /* 0x0 */ const char *name;
    /* 0x4 */ WorldIndex worldIndex;
    /* 0x8 */ float opacity;
};
CHECK_SIZEOF(UnkEventModel_804C39E0, 0xC);
extern const UnkEventModel_804C39E0 lbl_804C39E0[EVENT_MODEL_COUNT];

/* The face part tags of actor names: none, "CHEEK", "EYEL" and "HEAD". */
extern const char *lbl_8052BA58[FACE_PART_COUNT];

/* The first model of lbl_804C39E0 whose name name contains (also without its pack prefix), or
 * EVENT_MODEL_NONE. */
UnkEventModelId_80172E24 fn_80172E24(const char *name);
/* Whether name belongs to a model of lbl_804C39E0. */
bool fn_80172EB8(const char *name);

/* Two angles in degrees (58 and 44) that the camera track converts and passes to its camera mode
 * (fn_80171BA0); defined in Game/fn_80172560.cpp, the file of its .sdata position. */
extern float lbl_805E6838[2];
/* The "CLONE" tag of actor file names, whose two digits are the number of the clone (fn_80172868),
 * and a null pointer (defined in Game/fn_80172560.cpp). */
extern const char *lbl_805E6830[2];

#endif
