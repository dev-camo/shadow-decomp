#ifndef GAME_TTEXTURECHANGE_H
#define GAME_TTEXTURECHANGE_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>
#include <string>

struct RpMaterial;
struct RwTexture;

/* Keyframe record inside UnkTextureAnimData_8004F0A4 (placeholder name; member names inferred). */
struct UnkTextureAnimFrame_8004F0A4 {
    /* 0x0 */ int time;
    /* 0x4 */ int textureIndex;
};
CHECK_SIZEOF(UnkTextureAnimFrame_8004F0A4, 0x8);

/* Texture animation asset header (placeholder name; member names inferred). */
struct UnkTextureAnimData_8004F0A4 {
    /* 0x00 */ int totalTime;
    /* 0x04 */ char baseName[0x20];
    /* 0x24 */ char prefix[0x24]; /* 0x44..0x47 unread; could be char[0x20] + 4 bytes */
    /* 0x48 */ int frameCount;
    /* 0x4C */ UnkTextureAnimFrame_8004F0A4 frames[1];
};

/* Wrapper holding a pointer to UnkTextureAnimData_8004F0A4 at offset 0x4 (placeholder name). */
struct UnkTextureAnimHolder_8004F22C {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ UnkTextureAnimData_8004F0A4 *data;
};

/* Input descriptor pair passed to TTextureChange::TTextureChange / TTextureChange::Setup
 * (placeholder name). */
struct UnkTextureAnimDesc_8004F22C {
    /* 0x0 */ RpMaterial *material;
    /* 0x4 */ UnkTextureAnimHolder_8004F22C *holder;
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

#endif
