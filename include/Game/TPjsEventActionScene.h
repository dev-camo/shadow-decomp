#ifndef GAME_TPJSEVENTACTIONSCENE_H
#define GAME_TPJSEVENTACTIONSCENE_H

#include <dolphin/types.h>
#include "Game/fn_804157E8_motion_control.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80013BC4.h"
#include "layout_check.h"

struct RpAtomic;
struct RpClump;
typedef struct RwMatrixTag RwMatrix;
struct RwFrame;
struct RpDMorphAnimation;
class Unk80015A7C;
class UnkFile_8004CFB0;
struct PackEntry;

/* A frame result of UnkActor_80170A9C::fn_8016F67C (placeholder name). Matching workaround:
 * a one-word struct; the function clears it with memset and returns it in r3, and its callers
 * store it to the stack, which a plain RwFrame pointer does not reproduce. Revisit when the
 * original type is found. */
struct UnkFrameRef_8016F67C {
    /* 0x0 */ RwFrame *frame;
};

/* One model part of an event actor (placeholder name): 20 of them follow the actor's header.
 * Only the members the scene code uses are mapped. */
struct UnkActorPart_80170A9C {
    /* The actor that owns the part, and the part's index in it (fn_80170540). */
    /* 0x00 */ class UnkActor_80170A9C *field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* The part's clump. */
    /* 0x08 */ RpClump *field_0x8;
    /* The part's load state: 2 once no slot is loading (meaning inferred). */
    /* 0x0C */ s32 field_0xC;
    /* The motion path fn_8016FAAC registers the slot's motion data under. */
    /* 0x10 */ char field_0x10[0x2C];
    /* 0x3C */ _stMtnPlayWork *field_0x3C;
    /* 0x40 */ Unk80015A7C *field_0x40;
    /* Motion data per event slot, released to fn_80412BFC once registered. */
    /* 0x44 */ void *field_0x44[12];
    /* The load state of each slot's motion data (0 none, 1 loading; meanings inferred). */
    /* 0x74 */ s32 field_0x74[12];
    /* The registered motion id, or -1. */
    /* 0xA4 */ s32 field_0xA4;
    /* The event slot whose motion is playing; -1 from the actor's constructor. */
    /* 0xA8 */ s32 field_0xA8;
};
CHECK_SIZEOF(UnkActorPart_80170A9C, 0xAC);

/* The morph block at 0xC of an event actor (placeholder name). */
struct UnkActorMorph_80170A9C {
    /* The animation started on the main clump's atomics. */
    /* 0x00 */ RpDMorphAnimation *field_0x0;
    /* The morph's load state (1 while loading; meaning inferred). */
    /* 0x04 */ s32 field_0x4;
    /* The atomic fn_80038FEC finds in the main clump. */
    /* 0x08 */ RpAtomic *field_0x8;
    /* Set once the morph has been started (fn_8017000C). */
    /* 0x0C */ bool field_0xC;
    /* 0x10 */ u8 field_0x10[0x4];
};
CHECK_SIZEOF(UnkActorMorph_80170A9C, 0x14);

/* A deferred call of an event actor (placeholder name): function(arg0, arg1). */
struct UnkActorCall_80170A9C {
    /* 0x0 */ void *field_0x0;
    /* 0x4 */ void *field_0x4;
    /* 0x8 */ void (*field_0x8)(void *arg0, void *arg1);
};
CHECK_SIZEOF(UnkActorCall_80170A9C, 0xC);

/* The 0x84-byte block at 0x20 of an event actor (placeholder name), cleared as one object by the
 * actor's constructor. */
struct UnkActorMotion_80170A9C {
    /* The actor's motion control. */
    /* 0x00 */ _stMtnPlayWork *field_0x0;
    /* 0x04 */ Unk80015A7C *field_0x4;
    /* The motion's load state: 1 while loading, 2 when done (meanings inferred). */
    /* 0x08 */ s32 field_0x8;
    /* The clump fn_8016F7F4 takes out of its world (meaning unknown). */
    /* 0x0C */ RpClump *field_0xC;
    /* The loaded motion file, which fn_80170298 registers with the pack list. */
    /* 0x10 */ PackEntry *field_0x10;
    /* The motion id fn_8041B908 creates the control from (the pack list id). */
    /* 0x14 */ u32 field_0x14;
    /* The motion's load state: 2 once loaded (meaning inferred). */
    /* 0x18 */ s32 field_0x18;
    /* Motion data and load state per event slot, as in UnkActorPart_80170A9C. */
    /* 0x1C */ void *field_0x1C[12];
    /* 0x4C */ s32 field_0x4C[12];
    /* The registered motion id, or -1. */
    /* 0x7C */ s32 field_0x7C;
    /* The event slot whose motion is playing; -1 after the actor's constructor. */
    /* 0x80 */ s32 field_0x80;
};
CHECK_SIZEOF(UnkActorMotion_80170A9C, 0x84);

/* An actor of an event scene (placeholder name; the scene code allocates 0xFBC bytes and
 * constructs it with fn_80170A9C). Members are mapped from the constructor and the scene code. */
class UnkActor_80170A9C {
  public:
    /* Clears the actor and stores its name and arg2 (behaviour from its body). */
    UnkActor_80170A9C(const char *name, TPjsEventActionScene *owner);
    /* Takes the clumps out of their worlds and releases the parts, the main motion, its data,
     * the morph animation and the main clump. */
    ~UnkActor_80170A9C();
    /* Clears field_0xE38 and takes field_0x20's clump and parts 1 to 19 out of their worlds;
     * returns true (behaviour from its body). */
    bool fn_8016F7F4();
    /* Attaches the actor to node nodeId of target when target is non-null. */
    void fn_8016F7D0(UnkActor_80170A9C *target, u32 nodeId);
    /* Copies the attachment node's matrix to matrix and returns true; returns false when the
     * actor is not attached or the node is missing (which also ends the attachment). */
    bool fn_8016F73C(RwMatrix *matrix);
    /* The attachment node's transform, or null; a missing node ends the attachment.
     * Matching workaround: inferred inline helper (name and form inferred). fn_8016F73C's
     * branches load null on each failed check before one shared test, which is how the compiler
     * expands an inline function's early returns; revisit when another caller or the original
     * name is found. */
    MotionTransform *GetAttachTransform() {
        if (!field_0xB0) {
            return 0;
        }
        if (field_0xA4->field_0x20.field_0x0 == 0) {
            return 0;
        }
        MotionTransform *transform = fn_80415E70(field_0xA4->field_0x20.field_0x0, field_0xA8);
        if (transform == 0) {
            field_0xB0 = false;
            return 0;
        }
        return transform;
    }
    /* Sets field_0xE38, puts the main clump and parts 1 to 19 in world field_0x0 and attaches the
     * frame effects to them; returns whether any clump was set (behaviour from its body). */
    bool fn_8016F88C();
    /* Whether the actor's calls are deferred (behaviour not yet recovered). */
    bool fn_8016FEC4();
    /* Switches the main motion and the motions of parts 1 to 19 to the current event slot's, whose
     * data it registers first (name inferred). The PS2 release (SLUS-21261) keeps it as a function
     * at 0x2FD0B0, which its version of fn_8016FAAC calls. */
    void SwitchMotions();
    /* Per-frame update from event time from to time to: runs one deferred call while
     * fn_8016FEC4 holds; otherwise switches motions to the current event slot, steps the morph,
     * places the clump and advances every motion to time to (behaviour from its body). */
    void fn_8016FAAC(float from, float to);
    /* Once the motions and the main clump are loaded, creates the motion helpers, starts the
     * morph and clones the main clump for each part with a motion (behaviour from its body). */
    void fn_8017000C();
    /* Creates the motion controls whose motions have loaded, then runs fn_8017000C. */
    void fn_8017014C();
    /* Starts loading archive entry index as the actor's motion; fn_80170298 receives it.
     * Returns 1. */
    int fn_801703EC(UnkFile_8004CFB0 *archive, int index);
    /* Starts loading archive entry index as the morph animation; fn_801705EC receives it.
     * Returns 1. */
    int fn_8017061C(UnkFile_8004CFB0 *archive, int index);
    /* Releases parts 1 to 19 (motion helper, control, motion id, loaded motion data and the
     * cloned clump) and clears them all (behaviour from its body). */
    void fn_8017079C();
    /* Releases the main motion as fn_8017079C does a part's: the helper, the control, the motion id
     * and the loaded motion data (name inferred). The PS2 release (SLUS-21261) keeps it as a
     * function at 0x2FDCF0, which the destructor calls. */
    void ReleaseMotion();
    /* The frame with id id under the main clump's frame (fn_80038E84), or null without a main
     * clump. */
    UnkFrameRef_8016F67C fn_8016F67C(int id);
    /* Starts loading archive entry index as the main clump (fn_8017066C receives it) and picks
     * the world from the entry's name. Returns 1. */
    int fn_80170730(UnkFile_8004CFB0 *archive, int index);
    /* Starts loading archive entry index as the motion of event slot slot of part part;
     * fn_80170440 receives it. Returns 1. */
    int fn_80170540(UnkFile_8004CFB0 *archive, int index, int part, int slot);

    /* The index of the world the actor's clumps go in (the land manager's GetWorld); 4 from the
     * constructor. */
    /* 0x000 */ s32 field_0x0;
    /* The actor's main clump, which fn_8016F88C puts in the world. */
    /* 0x004 */ RpClump *field_0x4;
    /* The main clump's load state (1 while loading; meaning inferred). */
    /* 0x008 */ s32 field_0x8;
    /* 0x00C */ UnkActorMorph_80170A9C field_0xC;
    /* 0x020 */ UnkActorMotion_80170A9C field_0x20;
    /* The actor and node this actor is attached to (fn_8016F7D0); fn_8016F73C reads the node's
     * matrix while field_0xB0 is set (meanings inferred). */
    /* 0x0A4 */ UnkActor_80170A9C *field_0xA4;
    /* 0x0A8 */ u32 field_0xA8;
    /* 0x0AC */ s32 field_0xAC;
    /* 0x0B0 */ bool field_0xB0;
    /* 0x0B4 */ UnkActorPart_80170A9C field_0xB4[20];
    /* 0xE24 */ const char *field_0xE24;
    /* 0xE28 */ bool field_0xE28;
    /* 0xE2C */ s32 field_0xE2C;
    /* 0xE30 */ float field_0xE30;
    /* 0xE34 */ TPjsEventActionScene *field_0xE34;
    /* 0xE38 */ bool field_0xE38;
    /* Calls deferred while fn_8016FEC4 holds; fn_8016FAAC runs one per frame. */
    /* 0xE3C */ UnkActorCall_80170A9C field_0xE3C[32];
};
CHECK_SIZEOF(UnkActor_80170A9C, 0xFBC);

inline void UnkSceneTableA_80170C58::ReleaseActor(int index) {
    if (field_0x0[index].field_0x0[0] != 0) {
        delete field_0x0[index].field_0x34;
        field_0x0[index].field_0x34 = 0;
        field_0x0[index].field_0x0[0] = '\0';
    }
}

inline void UnkSceneTableB_80170C58::ReleaseActor(int index) {
    if (field_0x0[index].field_0x0[0] != 0) {
        delete field_0x0[index].field_0x2C;
        field_0x0[index].field_0x2C = 0;
        field_0x0[index].field_0x0[0] = '\0';
    }
}

/* The event models that belong to the main actor table (placeholder name): a name that a file
 * name contains, the actor's world index and its opacity (fn_801729F0). */
struct UnkEventModel_804C39E0 {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 worldIndex;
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
/* Finds the world a model named name belongs in (see the scene code). */
void fn_8016F9E0(s32 *world, const char *name);

/* The request fn_80170540 passes to its load callback (placeholder name; 8 bytes from
 * fn_80049B90, freed by the callback). */
struct UnkPartLoad_80170540 {
    /* 0x0 */ UnkActorPart_80170A9C *field_0x0;
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(UnkPartLoad_80170540, 0x8);

/* The fn_8004C358 callback of fn_80170540: stores a part's loaded motion (data) for the slot that
 * user (an UnkPartLoad_80170540) names. */
void fn_80170440(void *data, void *user);

/* The callbacks of fn_8017061C, fn_80170730 and fn_801703EC, which cast them to the archive's type.
 * Both parameters are typed because fn_8017066C has its arguments in the lowest saved registers,
 * r28 and r29 (USA (GUPE8P) 0x80170680-0x80170684), as parameters are; a local variable that a void
 * pointer is converted to gets a register above those of the owner. The types of the other two are
 * inferred from that. fn_801705EC stores the morph animation in the actor, fn_8017066C stores the
 * main clump and sets it up, and fn_80170298 stores the loaded motion, registers it and creates the
 * controls. */
void fn_801705EC(RpDMorphAnimation *animation, UnkActor_80170A9C *actor);
void fn_8017066C(RpClump *clump, UnkActor_80170A9C *actor);
void fn_80170298(PackEntry *motions, UnkActor_80170A9C *actor);

/* ".SNB" (placeholder name; defined in the camera track's file, which passes it to HasExtension
 * in fn_80171DEC; the scene tests names against it in fn_80170F2C). */
extern const char lbl_805F4C60[];
/* Two angles in degrees (58 and 44) that the camera track converts and passes to its camera mode
 * (fn_80171BA0); defined in Game/fn_80172560.cpp, the file of its .sdata position. */
extern float lbl_805E6838[2];
/* The "CLONE" tag of actor file names, whose two digits number the part (fn_80172868), and a
 * null pointer (defined in Game/fn_80172560.cpp). */
extern const char *lbl_805E6830[2];

/* The archive read callback of fn_801717BC: gives the scene (user) LOAD_STATE_LOAD_ONE_FINISH. */
void fn_801716E0(void *user);

/* The archive callback of the scene track (user): stores the .SNB file (data) and its camera
 * motion when the file is valid. */
void fn_80171B54(void *data, void *user);

/* Archive callbacks of the scene's loading (user is the scene): fn_80171580 stores the texture
 * dictionary (data) and sets its filter mode, fn_80171544 registers the effect data (data) and
 * stores the node. */
void fn_80171580(void *data, void *user);
void fn_80171544(void *data, void *user);

/* RpClumpForAllAtomics callbacks over a clump's atomics (see the scene code). */
RpAtomic *fn_8016F6D8(RpAtomic *atomic, void *data);
RpAtomic *fn_8016F70C(RpAtomic *atomic, void *data);

#endif
