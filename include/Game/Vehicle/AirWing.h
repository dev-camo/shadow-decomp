#ifndef GAME_VEHICLE_AIRWING_H
#define GAME_VEHICLE_AIRWING_H

#include "Game/Vehicle/BirdBase.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::AirWingModel (class name from RTTI, with Vehicle::BirdBase::BirdModelBase as its only
 * base): 0x8-byte model wrapper created by AirWing::CreateModel (constructor 0x801B429C). */
class AirWingModel : public BirdBase::BirdModelBase {
  public:
    explicit AirWingModel(BirdBase::BirdBase *owner);
    virtual ~AirWingModel();

    /* Requests the model, skeleton and motion data, as in AirBoltModel (name inferred). */
    static void LoadResources();
};
CHECK_SIZEOF(Vehicle::AirWingModel, 0x8);

namespace BirdBase {

/* Vehicle::BirdBase::AirWing (class name from RTTI, with CharInfo, Vehicle::TVehicleBase and
 * Vehicle::BirdBase::BirdBase as its bases): the 0x120-byte AirWing vehicle. Method names marked
 * "(name inferred)" are inferred from their bodies and callers. */
class AirWing : public BirdBase {
  public:
    explicit AirWing(Kind::Id kind);
    virtual ~AirWing();
    /* Reads the index-0 matrix of m_model (when m_model is non-null), writing its translation to
     * position and its angles for ROTATE_ORDER_ZXY (from the transformed +Y and -Z axes) to
     * rotation when non-null. When either output is non-null, m_model->GetFrameMatrix(0) must
     * return a valid matrix pointer. */
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* Resets health/max-health to 14.0f, creates the model, runs BirdBase::SetupAttack, clears
     * m_flags and m_forwardAccel, and creates the collision from VH_COL_AIRWING1.CCL and
     * VH_COL_AIRWING2.CCL. */
    virtual void OnStart();
    /* Delegates to BirdBase::OnCommand. */
    virtual void OnCommand(CharCommand *command);

    /* Replaces m_model with a new AirWingModel, initializes it to STATE_IDLE via ChangeState, and
     * passes its index-0 matrix to m_vehicleEffect via Vehicle::Effect::SetMatrix when
     * m_vehicleEffect is non-null (name inferred). Model allocation and its inner Impl allocation
     * must succeed (ChangeState dereferences m_model and m_impl without a null check). When
     * m_vehicleEffect is non-null, it must hold a live Impl at 0x28; SetMatrix stores the borrowed
     * matrix pointer at 0x10 of that Impl, so that consumer must stop using it before m_model is
     * replaced or destroyed. */
    void CreateModel();

    /* Makes Kind::AirWing available, requests the model resources through LoadResources and
     * requests its two collision files (name inferred). */
    static void Initialize();
    /* Prints "%s::Finalize\n" (name inferred). */
    static void Finalize();
    /* Allocates and returns a new AirWing (name inferred). */
    static TVehicleBase *Create(Kind::Id kind);

    static const char *s_name;

  private:
    void DeleteModel() {
        if (m_model) {
            delete m_model;
            m_model = 0;
        }
    }
};
CHECK_SIZEOF_GC(Vehicle::BirdBase::AirWing, 0x120);
CHECK_SIZEOF_PS2(Vehicle::BirdBase::AirWing, 0x170);

} // namespace BirdBase
} // namespace Vehicle

#endif
