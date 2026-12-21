#ifndef GAME_TTEXTURECHANGE_H
#define GAME_TTEXTURECHANGE_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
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

/* Texture animation asset header (placeholder name; member names inferred). The frameCount
 * UnkTextureAnimFrame_8004F0A4 keyframe records immediately follow this 0x4C-byte header in the
 * asset buffer. */
struct UnkTextureAnimData_8004F0A4 {
    /* 0x00 */ int totalTime;
    /* 0x04 */ char baseName[0x20];
    /* 0x24 */ char prefix[0x20];
    /* 0x44 */ s32 field_0x44;
    /* 0x48 */ int frameCount;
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
    /* Reads descs->holder->data->baseName even when count is 0 (unchecked). */
    TTextureChange(Task *parent, UnkTextureAnimDesc_8004F22C *descs, int count, const char *name);
    virtual ~TTextureChange();
    virtual void Update(float dt);

    /* Does not check the result of new. */
    static UnkHandle_80039ED4 Create(UnkTextureAnimDesc_8004F22C *descs, int count,
                                     const char *name, Task *parent);

    /* Does not check count against 32 or fn_80049B90's result. */
    bool Setup(UnkTextureAnimDesc_8004F22C *descs, int count);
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

/* When >= 0.0f, overrides m_time in CalcFrameIndex (placeholder name; defined in the following
 * unit's .sdata at USA 0x805E39A0). */
extern float lbl_805E39A0;

/* Sets lbl_805E39A0.
 * Matching workaround: an inline function inferred from fn_8005001C's place (name inferred). The
 * game keeps that function out of line and emits it (USA (GUPE8P) 0x8005001C) right after
 * fn_8004FF84 and before vector::clear, although fn_8004FF84 calls clear first: MWCC emits a
 * function's inline callees last to first. At level-1 inlining an inline function stays out of line
 * when it calls another one; with the assignment written in fn_8005001C it is expanded in its
 * callers. TPjsEventActionScene::Update stores to lbl_805E39A0 directly, as an expanded call of
 * this function does. Revisit when the original function is identified. */
inline void SetTextureChangeTime(float time) {
    lbl_805E39A0 = time;
}

/* Sets lbl_805E39A0 to -1.0f, so that each TTextureChange uses its own time again. */
extern "C" inline void fn_8005001C(void) {
    SetTextureChangeTime(-1.0f);
}

#endif
