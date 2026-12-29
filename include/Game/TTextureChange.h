#ifndef GAME_TTEXTURECHANGE_H
#define GAME_TTEXTURECHANGE_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "Game/AllocateMemory.h"
#include "layout_check.h"
#include <dolphin/types.h>
#include <string>

struct RpMaterial;
struct RwTexture;
struct UnkManagerNode_80013BC4;

/* Keyframe record following the UnkTextureAnimData_8004F0A4 header (placeholder name; member
 * names inferred). */
struct UnkTextureAnimFrame_8004F0A4 {
    /* 0x0 */ int time;
    /* 0x4 */ int textureIndex;
};
CHECK_SIZEOF(UnkTextureAnimFrame_8004F0A4, 0x8);

/* Texture animation asset header (placeholder name). The North American Xbox release prints every
 * member but the first, whose name is inferred, with its name (0x22A90). The numOfItem
 * UnkTextureAnimFrame_8004F0A4 keyframe records immediately follow this 0x4C-byte header in the
 * asset buffer. */
struct UnkTextureAnimData_8004F0A4 {
    /* 0x00 */ int totalTime;
    /* 0x04 */ char originalTextureName[0x20]; /* the texture that the animation replaces */
    /* 0x24 */ char baseName[0x20]; /* the textures are baseName, a dot and the record's index */
    /* 0x44 */ s32 startTimer;
    /* 0x48 */ int numOfItem;
};
CHECK_SIZEOF(UnkTextureAnimData_8004F0A4, 0x4C);

/* Input descriptor pair passed to TTextureChange::TTextureChange / TTextureChange::Setup
 * (placeholder name). */
struct UnkTextureAnimDesc_8004F22C {
    /* 0x0 */ RpMaterial *material;
    /* 0x4 */ UnkManagerNode_80013BC4 *holder;
};
CHECK_SIZEOF(UnkTextureAnimDesc_8004F22C, 0x8);

/* Per-material texture animation slot inside TTextureChange (placeholder name; member names
 * inferred). */
struct UnkTextureAnimEntry_8004F0A4 {
    /* Frees the list of textures. Matching workaround: an inferred inline member (name inferred).
     * ReleaseEntries, the loop over the entries, stays a call in the destructor (USA (GUPE8P)
     * 0x8004F3F8), which the compiler does only to a function that contains a call that could be
     * expanded as well. Revisit when a release with a copy turns up. */
    void Release() {
        if (textures != NULL) {
            FreeMemory(textures);
        }
    }

    /* 0x00 */ UnkTextureAnimData_8004F0A4 *data;
    /* 0x04 */ RpMaterial *material;
    /* 0x08 */ RwTexture *baseTexture;
    /* 0x0C */ RwTexture **textures;
    /* 0x10 */ int currentFrame;
};
CHECK_SIZEOF(UnkTextureAnimEntry_8004F0A4, 0x14);

/* Task that animates material textures from a table of keyframed texture lists (class name from
 * RTTI; member and non-virtual method names inferred). */
class TTextureChange : public Task, public HandleUser {
  public:
    /* Reads descs->holder->data->originalTextureName even when count is 0 (unchecked). */
    TTextureChange(Task *parent, UnkTextureAnimDesc_8004F22C *descs, int count, const char *name);
    virtual ~TTextureChange();
    virtual void Update(float dt);

    /* Does not check the result of new. */
    static UnkHandle_80039ED4 Create(UnkTextureAnimDesc_8004F22C *descs, int count,
                                     const char *name, Task *parent);

    /* Clears the table and adds an entry for each of the count descriptors. Does not check count
     * against 32. */
    bool Setup(UnkTextureAnimDesc_8004F22C *descs, int count);
    /* Adds an entry for desc and returns true when its base texture is in the current dictionary.
     * Does not check AllocateMemory's result. The GameCube releases expand it in Setup and drop the
     * function itself; the PS2 release (SLUS-21261) keeps it at 0x474260. */
    bool AddEntry(UnkTextureAnimDesc_8004F22C *desc);
    void ReleaseEntries();
    void ApplyEntry(int index);
    /* Divides by data->totalTime and converts the quotient to int (requires totalTime != 0 and
     * quotient in int range). */
    int CalcFrameIndex(UnkTextureAnimEntry_8004F0A4 *entry);

    /* 0x30 */ int m_entryCount;
    /* 0x34 */ float m_time;
    /* 0x38 */ std::string m_taskName;
    /* 0x44 */ UnkTextureAnimEntry_8004F0A4 m_entries[32];
};
CHECK_SIZEOF(TTextureChange, 0x2C8);

/* When >= 0.0f, overrides m_time in CalcFrameIndex (name inferred; defined in the following unit's
 * .sdata at USA 0x805E39A0). */
extern float g_textureChangeTime;

/* Returns g_textureChangeTime, as the counterpart of SetTextureChangeTime. Matching workaround: an
 * inferred inline function (name inferred). CalcFrameIndex, which reads the value, stays a call in
 * ApplyEntry (USA (GUPE8P) 0x8004F18C), which the compiler does only to a function that contains a
 * call that could be expanded as well. Revisit when a release with a copy turns up. */
inline float GetTextureChangeTime() {
    return g_textureChangeTime;
}

/* Sets g_textureChangeTime.
 * Matching workaround: an inline function inferred from ResetTextureChangeTime's place (name
 * inferred). The game keeps that function out of line and emits it (USA (GUPE8P) 0x8005001C) right
 * after ReleaseAll and before vector::clear, although ReleaseAll calls clear first: MWCC emits a
 * function's inline callees last to first. At level-1 inlining an inline function stays out of line
 * when it calls another one; with the assignment written in ResetTextureChangeTime it is expanded
 * in its callers. TPjsEventActionScene::Update stores to g_textureChangeTime directly, as an
 * expanded call of this function does. Revisit when the original function is identified. */
inline void SetTextureChangeTime(float time) {
    g_textureChangeTime = time;
}

/* Sets g_textureChangeTime to -1.0f, so that each TTextureChange uses its own time again. */
inline void ResetTextureChangeTime() {
    SetTextureChangeTime(-1.0f);
}

#endif
