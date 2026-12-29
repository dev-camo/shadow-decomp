#ifndef GAME_GADGETMODELINFO_H
#define GAME_GADGETMODELINFO_H

#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "Game/GadgetData.h"
#include "Game/HandleUser.h"
#include <list>
#include "Game/BitSet.h"
#include "Game/ResourceKey.h"
#include "Game/GadgetCharCollision.h"
#include "Game/Callback.h"
#include "Game/MotionRange.h"
#include "Game/WorldIndex.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class MotionBinding;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
struct _stMtnPlayWork;
struct RpClump;
struct RwFrame;
typedef struct RwMatrixTag RwMatrix;
struct MaterialState;

/* A part of a model as GadgetModelInfo::ForAllParts passes it on (all names inferred). */
struct GadgetModelPart {
    /* 0x0 */ RpClump *clump;
    /* 0x4 */ const char *name;
    /* 0x8 */ s32 id;
};
CHECK_SIZEOF(GadgetModelPart, 0xC);

/* The models of a gadget with their motions and collisions, made from the data in one file (see
 * Game/GadgetData.h). A model consists of parts, and each part has its own clump.
 *
 * The class name is known from RTTI. The North American Xbox release has the names of Attach,
 * AttachChild, CreateModel, CreateModelSub, EnableMaterialSetting, EnableMaterialSettingSub,
 * EnableCollisionSetting, EnableCollisionSettingSub, SetupMotionSub and GetMotionID in its messages
 * (0x17A890 to 0x17DF50). All other names are inferred, those of the parameters and members too.
 * SetupMotion follows the pattern of CreateModel.
 *
 * A function that takes an id or a name uses the first record or entry that has it, and one that
 * takes an index does not check it, unless a comment says otherwise. The file has to be loaded
 * before the object is made and has to stay loaded: the entries of the three lists point into its
 * data. */
class GadgetModelInfo {
  public:
    /* Take the file with the name or the index from the archive with the key. */
    GadgetModelInfo(ResourceKey key, const char *fileName);
    GadgetModelInfo(ResourceKey key, int index);
    virtual ~GadgetModelInfo();
    /* Clears the members and the lists for the constructors. */
    void Initialize();

    /* Create the model with the id or the name, next to those that exist already, and return false
     * when the data has none. Only a model with canFade shows the opacity that SetOpacity and the
     * two fades give it. */
    bool CreateModel(int id, bool canFade);
    bool CreateModel(const char *name, bool canFade);
    /* Returns false for an index above the last one. */
    bool CreateModelSub(int index, bool canFade);
    /* Deletes all models and creates the one with the index. Returns the index that was used. The
     * limit is the number of parts, not the number of models: a negative index becomes the number
     * of parts - 1 and an index above that becomes 0. In a file with more parts than models this
     * can leave no model, and the index is returned all the same. */
    int ChangeModel(int index, bool canFade);
    /* Deletes all models, but not their motions, which keep pointers to them. */
    void DeleteAllModels();
    /* Whether the data has a model with the id. */
    bool HasModel(int id);
    /* The number of models in the data. */
    int GetModelCount();
    /* The name of the model that was created last, or null. */
    const char *GetModelName();
    /* The data of the part with the id, or null. Its model does not have to exist. */
    GadgetBuilder::ModelPartInfo *GetPartInfo(int id);
    /* Calls callback for each part of the models until it returns null. */
    void ForAllParts(GadgetModelPart *(*callback)(GadgetModelPart *part, void *userData),
                     void *userData);

    /* Attach puts each part into its own world, which its clump's data or its worldType selects,
     * and AttachToWorld puts all parts into one. */
    void Attach();
    void AttachToWorld(WorldIndex index);
    /* Takes each part out of the world that it is in. */
    void Detach();
    /* Connect the frame of each part that has a parent with the parent's, and take it off again. */
    void AttachChild();
    void DetachChild();
    /* Moves the models. A part with a parent follows it, and one with a motion follows the motion,
     * which gets the matrix. */
    void SetMatrix(const Matrix34 *matrix);

    /* Calls the collision callbacks, advances the motions, and blinks and fades. */
    void Update(float dt);
    /* Only advances the motions, and also those that are paused. */
    void UpdateMotion();

    void Show();
    void Hide();
    bool IsHidden();
    /* Shows and hides the models by turns: for a time in seconds, or until StopBlink when it is
     * negative. */
    void StartBlink(float time);
    void StopBlink();

    /* The opacity goes from 0, invisible, to 1. The parts move into the world WORLD_AL for it and
     * stay there until ResetOpacity. */
    void SetOpacity(float opacity);
    void ResetOpacity();
    /* Change the opacity by 0.98 of the speed in each update. FadeOut goes to 0 from where the last
     * fade has ended (1 when there was none), and FadeIn goes from 0 to 1. A speed that is not
     * above 0 stands for 0.15. */
    void FadeOut(float speed);
    void FadeIn(float speed);
    /* Whether a FadeOut has ended, which it does with the step that would take the opacity below 0
     * (a step to exactly 0 does not end it yet). Only the next FadeOut resets this. */
    bool IsFadedOut();

    /* Give the part of the material setting its colour, and return false when there is no such
     * setting or no such part. */
    bool EnableMaterialSetting(int id);
    bool EnableMaterialSetting(const char *name);
    bool EnableMaterialSettingSub(int index);
    /* Only takes back the settings with MODE_RENDER. */
    void DisableAllMaterialSettings();
    /* The state of the first part whose last setting with MODE_RENDER is the one with the id or the
     * name, or null. */
    MaterialState *GetMaterialState(int id);
    MaterialState *GetMaterialState(const char *name);

    /* Set the motion up on the part that it belongs to. They return false when there is no such
     * motion or part, or when the part has a motion already. */
    bool SetupMotion(int id);
    bool SetupMotion(const char *name);
    bool SetupMotionSub(int index);
    void ReleaseMotion(int id);
    void ReleaseAllMotions();
    /* Start a motion and return whether it is set up. The number selects a motion of a pack; the
     * first one is 1. */
    bool RequestMotion(int id);
    bool RequestMotion(int id, int number);
    bool RequestMotion(const char *name);
    bool RequestMotion(const char *name, int number);
    /* The same, with the motion at its last frame. */
    bool RequestMotionAtEnd(int id, int number);
    /* For all motions with the id or the name. */
    void EnableMotionLoop(int id);
    void EnableMotionLoop(const char *name);
    /* For all motions: they move the root of the model in y as well (ST_MTN_FLG_Y_MOVE). */
    void EnableMotionYMove();
    /* Update leaves a paused motion as it is. */
    void PauseMotion(int id);
    void PauseMotion(const char *name);
    void ResumeMotion(int id);
    /* Whether the motion is set up and has ended. */
    bool IsMotionEnd(int id);
    boost::weak_ptr<_stMtnPlayWork> GetMotionPlayWork(int id);
    boost::weak_ptr<_stMtnPlayWork> GetMotionPlayWork(const char *name);
    /* The motion's id in the motion system, which is that of the first motion for a pack, or 0 when
     * it is not set up. */
    s32 GetMotionID(const char *name);

    /* Create the collision for a character info, which also gets the rotate order of the setting.
     * They return false when the data has no such collision, its file is not loaded, or the
     * character info does not exist any more. The North American Xbox release passes info by value
     * to these six functions (0x17D540 to 0x17DD50). */
    bool EnableCollisionSetting(int id, boost::weak_ptr<CharInfo> info);
    bool EnableCollisionSetting(const char *name, boost::weak_ptr<CharInfo> info);
    /* Checks the index, but not whether the character info exists. */
    bool EnableCollisionSettingSub(int index, boost::weak_ptr<CharInfo> info);
    /* The same for a collision that follows a motion, without the check of the character info. The
     * motion has to be set up; of several with the id or the name, the last one counts. */
    bool EnableCollisionSetting(int id, boost::weak_ptr<CharInfo> info, int motionId);
    bool EnableCollisionSetting(const char *name, boost::weak_ptr<CharInfo> info,
                                const char *motionName);
    bool EnableCollisionSetting(int index, boost::weak_ptr<CharInfo> info, _stMtnPlayWork *motion);
    /* Delete a collision and return whether it existed. */
    bool DisableCollisionSetting(int id);
    bool DisableCollisionSetting(const char *name);
    void DisableAllCollisionSettings();
    /* The collision, or an empty pointer when it does not exist. */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetCollision(int id);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    GetCollision(const char *name);
    /* The contents of the collision's file, or null. The collision does not have to exist. */
    void *GetCollisionData(int id);
    /* Create the attack object of a collision (CharaColliManager::CreateAttack). The pointer is
     * empty when the collision does not exist. */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> CreateAttack(int id);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
    CreateAttack(const char *name);
    /* For all collisions with the id or the name: switch their ranges on and off, and change the
     * size of a range and its place relative to the character info. The selector picks the range
     * (see CharaColliBase). */
    void EnableCollision(int id, int selector);
    void EnableCollision(const char *name, int selector);
    void DisableCollision(int id, int selector);
    void DisableCollision(const char *name, int selector);
    void SetCollisionSize(int id, float x, float y, float z, int selector);
    void SetCollisionOffset(int id, const Vector3 *offset, int selector);
    /* Stop Update from calling the collision callbacks, for a time in seconds or until
     * EnableCollisionCallbacks, which does not end the time of the first one. */
    void DisableCollisionCallbacks(float time);
    void DisableCollisionCallbacks();
    void EnableCollisionCallbacks();

    /* Empty in every release. Most gadgets call it in ResetFromOwner, where many also draw their
     * debug shapes; the name follows from that. */
    void DrawDebug();

    /* Sets a flag that nothing reads. The GadgetCommonDataStart gadget type calls it. */
    static void InitializeFlags();

    /* The bits of m_flags. */
    enum {
        FLAG_NO_CALLBACKS_FOR_TIME = 0, /* until m_noCallbackTime is over */
        FLAG_NO_CALLBACKS = 1,
        FLAG_HIDDEN = 2,
        FLAG_BLINK_FOR_TIME = 4, /* until m_blinkTime is over */
        FLAG_BLINK = 5,
        FLAG_TRANSPARENT = 6, /* the parts are in the world WORLD_AL */
        FLAG_FADE = 7,        /* with FLAG_FADE_OUT or FLAG_FADE_IN */
        FLAG_FADE_OUT = 8,
        FLAG_FADE_IN = 9,
        FLAG_FADED_OUT = 10
    };

    /* What a part's word at 0x20 points to. Release deletes it without running a destructor, but
     * nothing allocates it, so no member is known (placeholder name). */
    struct UnkModelOwnedAllocation {};

    /* A part of a model that exists. */
    struct PartEntry {
        enum { HAS_MOTION = 0x1 };

        PartEntry();
        ~PartEntry() {}
        /* Deletes what belongs to the entry, which the clump does not, and clears it. */
        inline void Release();

        /* 0x00 */ RpClump *clump;
        /* 0x04 */ RwFrame *frame;         /* of the clump */
        /* 0x08 */ const char *uvAnimFile; /* the file of its UV animation, or null */
        /* 0x0C */ UnkHandle_80039ED4 textureChangeHandle; /* the task of its texture animation */
        /* 0x10 */ const GadgetBuilder::ModelPartInfo *partInfo;
        /* 0x14 */ RwMatrix *baseMatrix; /* the place of the part in the model */
        /* 0x18 */ u32 flags;
        /* 0x1C */ MaterialState *materialState;
        /* 0x20 */ UnkModelOwnedAllocation *field_0x20;
    };

    /* A motion that is set up. */
    struct MotionEntry {
        enum {
            PAUSED = 0x1,
            NOT_ADVANCED = 0x2 /* its frame stays the same; nothing sets this */
        };

        MotionEntry();
        ~MotionEntry() {}
        /* Deletes the motion binding and clears the entry except for the play work. */
        inline void Release();

        /* 0x00 */ const char *name;
        /* 0x04 */ boost::shared_ptr<_stMtnPlayWork> playWork;
        /* 0x0C */ MotionBinding *motionBinding;
        /* 0x10 */ unsigned int boneId;
        /* 0x14 */ u32 motionId;
        /* 0x18 */ const GadgetBuilder::MotionInfo *motionInfo;
        /* 0x1C */ u32 flags;
    };

    /* A collision that exists. */
    struct CollisionEntry {
        enum { TOUCHING = 0x1 }; /* something touched it at the last update */

        CollisionEntry() : name(0), setting(0), flags(0) {}
        /* Gives the collision back (CharaColliManager::Release) and clears the entry. */
        inline void Release();

        /* 0x00 */ const char *name;
        /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> collision;
        /* 0x0C */ const GadgetBuilder::CollisionSetting *setting;
        /* 0x10 */ u32 flags;
    };

    /* What Update calls for a collision: the first one in every update in which something touches
     * it, the second when that starts and the third when it ends. The gadgets set them. */
    /* 0x04 */ CallbackSlot<void, ColliDetectArgs &> m_collisionCallback;
    /* 0x10 */ CallbackSlot<void, ColliDetectArgs &> m_collisionStartCallback;
    /* 0x1C */ CallbackSlot<void, ColliDetectArgs &> m_collisionEndCallback;
    /* 0x28 */ u32 m_modelIndex; /* of the model that was created last */
    /* 0x2C */ s32 m_partCount;  /* of the data; see ChangeModel */
    /* 0x30 */ GadgetBuilder::GadgetData *m_gadgetData;
    /* 0x34 */ const GadgetBuilder::ModelInfo *m_modelInfo; /* the model that was created last */
    /* 0x38 */ float m_noCallbackTime;
    /* 0x3C */ BitSet32 m_flags;
    /* 0x40 */ float m_blinkTime;
    /* 0x44 */ float m_opacity; /* of a fade */
    /* 0x48 */ float m_fadeSpeed;
    /* 0x4C */ std::list<PartEntry> m_parts;
    /* 0x58 */ std::list<MotionEntry> m_motions;
    /* 0x64 */ std::list<CollisionEntry> m_collisions;
    /* 0x70 */ ResourceKey m_resourceKey;
};
CHECK_SIZEOF(GadgetModelInfo::PartEntry, 0x24);
CHECK_SIZEOF(GadgetModelInfo::MotionEntry, 0x20);
CHECK_SIZEOF(GadgetModelInfo::CollisionEntry, 0x14);
CHECK_SIZEOF(GadgetModelInfo, 0x74);

/* Make a new GadgetModelInfo with the constructor that has the same parameters (names inferred). */
boost::shared_ptr<GadgetModelInfo> CreateGadgetModelInfo(ResourceKey key, const char *fileName);
boost::shared_ptr<GadgetModelInfo> CreateGadgetModelInfo(ResourceKey key, int index);

/* Looks for the frame with the id arg3 in the model's part arg2, stores the frame's world matrix in
 * matrix and returns whether it was found (behaviour inferred from its ForAllParts callback). */
extern "C" bool fn_80169EF0(Matrix34 *matrix, boost::shared_ptr<GadgetModelInfo> model, int arg2,
                            int arg3);

#endif
