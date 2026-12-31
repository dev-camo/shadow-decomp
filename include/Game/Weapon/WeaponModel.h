#ifndef GAME_WEAPON_WEAPONMODEL_H
#define GAME_WEAPON_WEAPONMODEL_H

#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
struct MaterialParam;

/* The three descriptions below are the ones of VehicleModel with small differences; the names are
 * inferred. A resource index is the index of a file in the model's archive, such as a
 * WeaponFile::Id. */

/* One motion of a part: the first motion of the file at resourceIndex plus motionOffset, or none
 * when resourceIndex is negative. nextMotion is the index of the motion that follows when this one
 * ends. The GameCube releases only store it; the E3 2005 prototype (G9SJ8P, 0x80080EB4) requests
 * that motion, as VehicleModel does. */
struct WeaponModelMotionDesc {
    /* 0x0 */ int resourceIndex;
    /* 0x4 */ int motionOffset;
    /* 0x8 */ int nextMotion;
};
CHECK_SIZEOF(WeaponModelMotionDesc, 0xC);

/* One part of the model: a clump and its motions. The part follows the frame parentNodeId of the
 * first part's clump with the frame nodeId of its own clump. A negative id, or one that is not
 * there, stands for the model's own frame and for the root of the clump. boneResourceIndex is the
 * index of the part's bones; it is negative for a part without motions. */
struct WeaponModelPartDesc {
    /* 0x00 */ int parentNodeId;
    /* 0x04 */ int nodeId;
    /* 0x08 */ int clumpResourceIndex;
    /* 0x0C */ int boneResourceIndex;
    /* 0x10 */ const WeaponModelMotionDesc *motions;
    /* 0x14 */ int motionCount;
};
CHECK_SIZEOF(WeaponModelPartDesc, 0x18);

/* What a model is built from: its parts, and the ids of the frames of the first part's clump that
 * GetFrameMatrix returns. The North American Xbox release prints an id that is not there as NodeID
 * (0x26A540). */
struct WeaponModelDesc {
    /* 0x00 */ const WeaponModelPartDesc *parts;
    /* 0x04 */ int partCount;
    /* 0x08 */ const int *nodeIds;
    /* 0x0C */ int nodeCount;
};
CHECK_SIZEOF(WeaponModelDesc, 0x10);

/* The model of a weapon, of a weapon item and of a few other objects such as Tails' tail. The names
 * of the class and of GetFrameMatrix come from messages of the North American Xbox release
 * (0x26A540 and 0x26A190). The other names are inferred, and so are the const, reference and
 * pointer spellings of the parameters. The functions work on the Impl that the constructor
 * creates. */
class WeaponModel {
  public:
    class Impl;

    /* Build the model from desc with the files of the archive resourceKey, or of RESOURCE_WEAPON.
     * The motions run at the time scale of owner, and at that of the characters without an
     * owner. */
    WeaponModel(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *desc);
    WeaponModel(const boost::weak_ptr<CharInfo> &owner, int resourceKey,
                const WeaponModelDesc *desc);
    WeaponModel(int resourceKey, const WeaponModelDesc *desc);
    ~WeaponModel();

    /* Passes parameters to SetClumpMaterialParam for the clump of every part. */
    void SetMaterialParam(const MaterialParam *parameters);
    void Show();
    void Hide();
    /* Update shows a blinking model in one frame and hides it in the next; while the tasks are
     * paused it stays visible. StopBlink shows it again. */
    bool IsBlinking();
    void StopBlink();
    void StartBlink();
    /* partIndex is not checked. The North American Xbox release prints "the model index is odd", in
     * Japanese, for an index without a part (0x26A1D0). */
    void SetPartScale(int partIndex, const Vector3 *scale);
    /* The matrix of the frame nodeIds[index] of the description, as of the last Update, or that of
     * the first frame when there are not so many. A negative index is not checked. The pointer is
     * valid as long as the model exists. */
    Matrix34 *GetFrameMatrix(int index);
    /* Starts motion in every part that has bones, from the beginning when it is the current one.
     * Motion 0 loops; the constructor starts it. */
    void SetMotion(int motion);
    /* Makes the current motion loop. */
    void EnableMotionLoop();
    /* Advances the model by dt seconds and refreshes the matrices that GetFrameMatrix returns. */
    void Update(float dt);
    /* Place the model. The matrices that GetFrameMatrix returns follow with the next Update. */
    void SetMatrix(const Matrix34 *matrix);
    void SetTransform(const Vector3 *position, const Angle3 *rotation);

    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(WeaponModel, 0x4);

#endif
