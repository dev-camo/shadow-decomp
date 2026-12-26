#ifndef GAME_TPJSEVENTACTIONSCENE_H
#define GAME_TPJSEVENTACTIONSCENE_H

#include <dolphin/types.h>
#include "Game/MotionControl.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TTextureChangeManager.h"
#include "Game/WorldIndex.h"
#include "layout_check.h"

struct RpAtomic;
struct RpClump;
typedef struct RwMatrixTag RwMatrix;
struct RwFrame;
struct RpDMorphAnimation;
class MotionBinding;
class TOneFile;
struct PackEntry;

/* A frame result of UnkActor_80170A9C::fn_8016F67C (placeholder name). Matching workaround:
 * a one-word struct; the function clears it with memset and returns it in r3, and its callers
 * store it to the stack, which a plain RwFrame pointer does not reproduce. Revisit when the
 * original type is found. */
struct UnkFrameRef_8016F67C {
    /* 0x0 */ RwFrame *frame;
};

/* One clone of an event actor's model (placeholder name); the actor has room for 20. Number 0 is
 * the actor's own model, whose motions go to the actor's block at 0x20 (fn_80170440). Only the
 * members the scene code uses are mapped. */
struct UnkActorClone_80170A9C {
    /* The actor that owns the clone, and the clone's number (fn_80170540). */
    /* 0x00 */ class UnkActor_80170A9C *field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* The clone's clump. */
    /* 0x08 */ RpClump *field_0x8;
    /* The clone's load state: 2 once no cut is loading (meaning inferred). */
    /* 0x0C */ s32 field_0xC;
    /* The motion path fn_8016FAAC registers the cut's motion data under. */
    /* 0x10 */ char field_0x10[0x2C];
    /* 0x3C */ _stMtnPlayWork *field_0x3C;
    /* 0x40 */ MotionBinding *motionBinding;
    /* Motion data per cut, released to MotionResourceLoadItem once registered. */
    /* 0x44 */ void *field_0x44[12];
    /* The load state of each cut's motion data (0 none, 1 loading; meanings inferred). */
    /* 0x74 */ s32 field_0x74[12];
    /* The registered motion id, or -1. */
    /* 0xA4 */ s32 field_0xA4;
    /* The cut whose motion is playing; -1 from the actor's constructor. */
    /* 0xA8 */ s32 field_0xA8;
};
CHECK_SIZEOF(UnkActorClone_80170A9C, 0xAC);

/* The morph block at 0xC of an event actor (placeholder name). */
struct UnkActorMorph_80170A9C {
    /* The animation started on the main clump's atomics (name inferred). */
    /* 0x00 */ RpDMorphAnimation *animation;
    /* The morph's load state (1 while loading; name inferred). */
    /* 0x04 */ s32 state;
    /* The atomic objRpClumpGetAtomic finds in the main clump. */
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
    /* 0x04 */ MotionBinding *motionBinding;
    /* The motion's load state: 1 while loading, 2 when done (meanings inferred). */
    /* 0x08 */ s32 field_0x8;
    /* The clump fn_8016F7F4 takes out of its world (meaning unknown). */
    /* 0x0C */ RpClump *field_0xC;
    /* The loaded motion file, which fn_80170298 registers with the pack list. */
    /* 0x10 */ PackEntry *field_0x10;
    /* The motion id stMtnCreatePlayWork creates the control from (the pack list id). */
    /* 0x14 */ u32 field_0x14;
    /* The motion's load state: 2 once loaded (meaning inferred). */
    /* 0x18 */ s32 field_0x18;
    /* Motion data and load state per cut, as in UnkActorClone_80170A9C. */
    /* 0x1C */ void *field_0x1C[12];
    /* 0x4C */ s32 field_0x4C[12];
    /* The registered motion id, or -1. */
    /* 0x7C */ s32 field_0x7C;
    /* The cut whose motion is playing; -1 after the actor's constructor. */
    /* 0x80 */ s32 field_0x80;
};
CHECK_SIZEOF(UnkActorMotion_80170A9C, 0x84);

/* An actor of an event scene (placeholder name; the scene code allocates 0xFBC bytes and
 * constructs it with fn_80170A9C). Members are mapped from the constructor and the scene code. */
class UnkActor_80170A9C {
  public:
    /* Clears the actor and stores its name and arg2 (behaviour from its body). */
    UnkActor_80170A9C(const char *name, TPjsEventActionScene *owner);
    /* Takes the clumps out of their worlds and releases the clones, the main motion, its data,
     * the morph animation and the main clump. */
    ~UnkActor_80170A9C();
    /* Clears field_0xE38 and takes field_0x20's clump and clones 1 to 19 out of their worlds;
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
        MotionTransform *transform =
            stMtnGetNodeTransform(field_0xA4->field_0x20.field_0x0, field_0xA8);
        if (transform == 0) {
            field_0xB0 = false;
            return 0;
        }
        return transform;
    }
    /* Sets field_0xE38, puts the main clump and clones 1 to 19 in the world m_worldIndex and
     * attaches the frame effects to them; returns whether any clump was set (behaviour from its
     * body). */
    bool fn_8016F88C();
    /* Whether the actor's calls are deferred (behaviour not yet recovered). */
    bool fn_8016FEC4();
    /* Switches the main motion and the motions of clones 1 to 19 to the current cut's, whose data
     * it registers first (name inferred). The PS2 release (SLUS-21261) keeps it as a function at
     * 0x2FD0B0, which its version of fn_8016FAAC calls. */
    void SwitchMotions();
    /* Per-frame update from event time from to time to: runs one deferred call while
     * fn_8016FEC4 holds; otherwise switches motions to the current cut, steps the morph,
     * places the clump and advances every motion to time to (behaviour from its body). */
    void fn_8016FAAC(float from, float to);
    /* Once the motions and the main clump are loaded, creates the motion helpers, starts the
     * morph and copies the main clump for each clone with a motion (behaviour from its body). */
    void fn_8017000C();
    /* Creates the motion controls whose motions have loaded, then runs fn_8017000C. */
    void fn_8017014C();
    /* Starts loading archive entry index as the actor's motion; fn_80170298 receives it.
     * Returns 1. */
    int fn_801703EC(TOneFile *archive, int index);
    /* Starts loading archive entry index as the morph animation; fn_801705EC receives it.
     * Returns 1. */
    int fn_8017061C(TOneFile *archive, int index);
    /* Releases clones 1 to 19 (motion helper, control, motion id, loaded motion data and the
     * cloned clump) and clears them all (behaviour from its body). */
    void fn_8017079C();
    /* Releases the main motion as fn_8017079C does a clone's: the helper, the control, the motion
     * id and the loaded motion data (name inferred). The PS2 release (SLUS-21261) keeps it as a
     * function at 0x2FDCF0, which the destructor calls. */
    void ReleaseMotion();
    /* The frame with the ID id under the main clump's frame (nRenderWare::SearchFrameFromFrameID),
     * or null without a main clump. */
    UnkFrameRef_8016F67C fn_8016F67C(int id);
    /* Starts loading archive entry index as the main clump (fn_8017066C receives it) and picks
     * the world from the entry's name. Returns 1. */
    int fn_80170730(TOneFile *archive, int index);
    /* Starts loading archive entry index as the motion of a clone in a cut of the event;
     * fn_80170440 receives it. Returns 1. The North American Xbox release prints "the clone number
     * is odd" when clone is not below 20 and "too many cuts" when cut is not below 12, both in
     * Japanese (0x22A960, USA (GUPE8P) 0x80170540). */
    int fn_80170540(TOneFile *archive, int index, int clone, int cut);

    /* The world that the actor's clumps go in; WORLD_O from the constructor. */
    /* 0x000 */ WorldIndex m_worldIndex;
    /* The actor's main clump, which fn_8016F88C puts in the world, and its load state (1 while
     * loading, 2 when it is there). The North American Xbox release prints "there is a clump
     * although loading has not finished" and the same about "a dmorph", in Japanese, when the
     * actor's destructor finds one of the two in another state than 2 (0x229870, USA (GUPE8P)
     * 0x801708BC). */
    /* 0x004 */ RpClump *m_clump;
    /* 0x008 */ s32 m_clumpState; /* name inferred */
    /* 0x00C */ UnkActorMorph_80170A9C m_dmorph;
    /* 0x020 */ UnkActorMotion_80170A9C field_0x20;
    /* The actor and node this actor is attached to (fn_8016F7D0); fn_8016F73C reads the node's
     * matrix while field_0xB0 is set (meanings inferred). */
    /* 0x0A4 */ UnkActor_80170A9C *field_0xA4;
    /* 0x0A8 */ u32 field_0xA8;
    /* 0x0AC */ s32 field_0xAC;
    /* 0x0B0 */ bool field_0xB0;
    /* 0x0B4 */ UnkActorClone_80170A9C m_clones[20];
    /* 0xE24 */ const char *field_0xE24;
    /* 0xE28 */ bool field_0xE28;
    /* 0xE2C */ s32 field_0xE2C;
    /* 0xE30 */ float field_0xE30;
    /* 0xE34 */ TPjsEventActionScene *field_0xE34;
    /* 0xE38 */ bool field_0xE38;
    /* Calls deferred while fn_8016FEC4 holds; fn_8016FAAC runs one per frame. The North American
     * Xbox release prints "the delayed callback buffer is too small", in Japanese, when all are in
     * use (0x229E50); the word is taken from there. */
    /* 0xE3C */ UnkActorCall_80170A9C m_delayedCallbacks[32];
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
/* Finds the world that a model named name belongs in (function name inferred). */
void GetEventWorldIndex(WorldIndex *world, const char *name);

/* The request fn_80170540 passes to its load callback (placeholder name; 8 bytes from
 * AllocateMemory, freed by the callback). */
struct UnkCloneLoad_80170540 {
    /* 0x0 */ UnkActorClone_80170A9C *field_0x0;
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(UnkCloneLoad_80170540, 0x8);

/* The TOneFile::OneFileLoadData callback of fn_80170540: stores a clone's loaded motion (data) for
 * the cut that user (an UnkCloneLoad_80170540) names. */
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

/* ".SNB" (placeholder name; defined in the camera track's file, which passes it to
 * nFileName::CheckFileExt in fn_80171DEC; the scene tests names against it in IsSnbFile). */
extern const char lbl_805F4C60[];
/* Two angles in degrees (58 and 44) that the camera track converts and passes to its camera mode
 * (fn_80171BA0); defined in Game/fn_80172560.cpp, the file of its .sdata position. */
extern float lbl_805E6838[2];
/* The "CLONE" tag of actor file names, whose two digits are the number of the clone (fn_80172868),
 * and a null pointer (defined in Game/fn_80172560.cpp). */
extern const char *lbl_805E6830[2];

/* The archive read callback of StartLoadArchive: gives the scene (user)
 * LOAD_STATE_LOAD_ONE_FINISH. */
void fn_801716E0(void *user);

/* The archive callback of the scene track (user): stores the .SNB file (data) and its camera
 * motion when the file is valid. */
void fn_80171B54(void *data, void *user);

/* Archive callbacks of the scene's loading (user is the scene): fn_80171580 stores the texture
 * dictionary (data) and sets its filter mode, fn_80171544 registers the texture animation data
 * (data) and stores the node. */
void fn_80171580(void *data, void *user);
void fn_80171544(void *data, void *user);

/* RpClumpForAllAtomics callbacks over a clump's atomics (see the scene code). */
RpAtomic *fn_8016F6D8(RpAtomic *atomic, void *data);
RpAtomic *fn_8016F70C(RpAtomic *atomic, void *data);

#endif
