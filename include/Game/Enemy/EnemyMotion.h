#ifndef GAME_ENEMY_ENEMYMOTION_H
#define GAME_ENEMY_ENEMYMOTION_H

#include "Game/System/Callback.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Geometry.h"
#include <map>
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "layout_check.h"

/* EnemyRender owns the motion control and its node matrices through this object.
 * The class, file and member names are inferred from the motion API and its callers. */
class EnemyMotion {
  public:
    typedef std::map<unsigned int, Matrix34> MatrixMap;
    EnemyMotion();
    ~EnemyMotion();

    /* PlayMotion maps motion 1 to m_firstMotionId. This applies the inverse offset. */
    unsigned short GetMotionId();
    void SetRootMotionDisabled(bool disabled);
    void SetLoop(bool enabled);
    void SetRotation(const Angle3 &rotation);
    void Translate(const Vector3 *offset);
    void SetMatrix(const Matrix34 &matrix);
    void SetPose(const Vector3 &position, const Angle3 &rotation);
    void GetMovement(Vector3 *vector);
    void GetPosition(Vector3 *vector);

    /* Returns null if the node has no transform, even if a matrix is already
     * cached. The first successful lookup stores the matrix. Motion updates
     * refresh it in place while the transform exists. */
    Matrix34 *GetNodeMatrix(unsigned int nodeId);

    /* Flag 3 reads bit 0x400000. MotionAdvancePlayers sets it when playback clamps
     * or wraps in either direction. UpdatePlayers clears it for each listed player
     * before the next advance. */
    bool HasReachedMotionEnd();
    void SetSpeed(float speed);
    void PlayMotion(unsigned short motionId, float blendFrames, MotionBlendType type);
    void Update();
    void DestroyPlayWork();
    void Init(unsigned int boneId, unsigned int firstMotionId, int playerCount);

    /* Returns m_control. Matching workaround: an inferred inline member (name inferred), of which
     * no copy is known. EnemyRender::GetPlayWork calls the two functions that yield the object (USA
     * (GUPE8P) 0x802CD42C and 0x802CD430; 0x5B4148 and 0x5B4150 in the PS2 release, SLUS-21261),
     * which the compiler leaves as calls only in the object expression or an argument of an inline
     * function's call that is a whole statement. Revisit when a release with a copy turns up. */
    _stMtnPlayWork *GetControl() {
        return m_control;
    }

    /* 0x00 */ _stMtnPlayWork *m_control;
    /* 0x04 */ unsigned int m_boneId;
    /* 0x08 */ unsigned int m_firstMotionId;
    /* 0x0C */ bool m_enabled;
    /* 0x10 */ MatrixMap m_matrices;
    /* 0x20 */ CallbackSlot<void, EnemyMotionEventArg &> m_callback;

  private:
    Matrix34 MakeRotationMatrix(const Angle3 &rotation);
};
CHECK_SIZEOF(EnemyMotion, 0x2C);

#endif
