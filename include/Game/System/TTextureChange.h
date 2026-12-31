#ifndef GAME_SYSTEM_TTEXTURECHANGE_H
#define GAME_SYSTEM_TTEXTURECHANGE_H

#include "Game/System/HandleUser.h"
#include "Game/System/Task.h"
#include "Game/System/AllocateMemory.h"
#include "layout_check.h"
#include <dolphin/types.h>
#include <string>

struct RpMaterial;
struct RwTexture;
struct TextureChangeNode;

/* One step of a texture change: from time on, the material shows the texture with this index (names
 * inferred; the North American Xbox release prints the number of these records as numOfItem). */
struct TextureChangeItem {
    /* 0x0 */ int time;
    /* 0x4 */ int textureIndex;
};
CHECK_SIZEOF(TextureChangeItem, 0x8);

/* The start of an .ADB file, which describes one texture change (type name inferred). The North
 * American Xbox release prints every member but the first, whose name is inferred, with its name
 * (0x22A90). The file's numOfItem records of type TextureChangeItem follow. */
struct TextureChangeData {
    /* 0x00 */ int totalTime;
    /* 0x04 */ char originalTextureName[0x20]; /* the texture that the animation replaces */
    /* 0x24 */ char baseName[0x20]; /* the textures are baseName, a dot and the record's index */
    /* 0x44 */ s32 startTimer;
    /* 0x48 */ int numOfItem;
};
CHECK_SIZEOF(TextureChangeData, 0x4C);

/* A material and the node whose data change its texture. TTextureChangeManager::addStock collects
 * them for the task (type name inferred from that function's, which is original). */
struct TextureChangeStock {
    /* 0x0 */ RpMaterial *material;
    /* 0x4 */ TextureChangeNode *node;
};
CHECK_SIZEOF(TextureChangeStock, 0x8);

/* A material whose texture a TTextureChange changes, with the textures of all items (names
 * inferred). */
struct TextureChangeEntry {
    /* Frees the list of textures. Matching workaround: an inferred inline member (name inferred).
     * ReleaseEntries, the loop over the entries, stays a call in the destructor (USA (GUPE8P)
     * 0x8004F3F8), which the compiler does only to a function that contains a call that could be
     * expanded as well. Revisit when a release with a copy turns up. */
    void Release() {
        if (textures) {
            FreeMemory(textures);
        }
    }

    /* 0x00 */ TextureChangeData *data;
    /* 0x04 */ RpMaterial *material;
    /* 0x08 */ RwTexture *baseTexture;
    /* 0x0C */ RwTexture **textures;
    /* 0x10 */ int currentItem;
};
CHECK_SIZEOF(TextureChangeEntry, 0x14);

/* Task that animates material textures from a table of keyframed texture lists (class name from
 * RTTI; member and non-virtual method names inferred). */
class TTextureChange : public Task, public HandleUser {
  public:
    /* Reads stocks->node->data->originalTextureName even when count is 0 (unchecked). */
    TTextureChange(Task *parent, TextureChangeStock *stocks, int count, const char *name);
    virtual ~TTextureChange();
    virtual void Update(float dt);

    /* Does not check the result of new. */
    static Handle Create(TextureChangeStock *stocks, int count, const char *name, Task *parent);

    /* Clears the table and adds an entry for each of the count stocks. Does not check count against
     * 32. */
    bool Setup(TextureChangeStock *stocks, int count);
    /* Adds an entry for stock and returns true when its base texture is in the current dictionary.
     * Does not check AllocateMemory's result. The GameCube releases expand it in Setup and drop the
     * function itself; the PS2 release (SLUS-21261) keeps it at 0x474260. */
    bool AddEntry(TextureChangeStock *stock);
    void ReleaseEntries();
    void ApplyEntry(int index);
    /* Divides by data->totalTime and converts the quotient to int (requires totalTime != 0 and
     * quotient in int range). */
    int CalcItemIndex(TextureChangeEntry *entry);

    /* 0x30 */ int m_entryCount;
    /* 0x34 */ float m_time;
    /* 0x38 */ std::string m_taskName;
    /* 0x44 */ TextureChangeEntry m_entries[32];
};
CHECK_SIZEOF(TTextureChange, 0x2C8);

/* When >= 0.0f, overrides m_time in CalcItemIndex (name inferred; defined in the following unit's
 * .sdata at USA 0x805E39A0). */
extern float g_textureChangeTime;

/* Returns g_textureChangeTime, as the counterpart of SetTextureChangeTime. Matching workaround: an
 * inferred inline function (name inferred). CalcItemIndex, which reads the value, stays a call in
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
