#ifndef GAME_AIRWING_H
#define GAME_AIRWING_H

#include "Game/BirdBase.h"
#include "Game/TVehicleBase.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::AirWingModel (class name from RTTI, with Vehicle::BirdBase::BirdModelBase as its only
 * base): 0x8-byte model wrapper created by AirWing::CreateModel (constructor 0x801B429C). */
class AirWingModel : public BirdBase::BirdModelBase {
  public:
    explicit AirWingModel(BirdBase::BirdBase *owner);
    virtual ~AirWingModel();
};
CHECK_SIZEOF(Vehicle::AirWingModel, 0x8);

namespace BirdBase {

/* Vehicle::BirdBase::AirWing (class name from RTTI, with CharInfo, Vehicle::TVehicleBase and
 * Vehicle::BirdBase::BirdBase as its bases): the 0x120-byte AirWing vehicle. Method names marked
 * "(name inferred)" are inferred from their bodies and callers. */
class AirWing : public BirdBase {
  public:
    explicit AirWing(int type);
    virtual ~AirWing();
    /* Reads the index-0 matrix of m_model (when m_model is non-null), writing its translation to
     * position and its order-2 Euler angles (from transformed +Y and -Z axes) to rotation when
     * non-null. When either output is non-null, m_model->fn_802C8FC4(0) must return a valid matrix
     * pointer. */
    virtual void GetPosition(Fn8040Vector3 *position, UnkRotation3 *rotation);
    /* Resets health/max-health to 14.0f, creates the model, runs BirdBase setup (fn_802CAD60),
     * clears field_0x9C and field_0xEC, and registers collision resources 0x53 and 0x54. */
    virtual void fn_801B634C();
    /* Delegates to BirdBase::OnCommand. */
    virtual void OnCommand(CharCommand *command);

    /* Replaces m_model with a new AirWingModel, initializes it via m_model->fn_802C9044(0), and
     * passes its index-0 matrix to field_0x74 via fn_8034F250 when field_0x74 is non-null (name
     * inferred). Model allocation and its inner Impl allocation must succeed (fn_802C9044
     * dereferences m_model and m_impl without a null check). When field_0x74 is non-null, it must
     * hold a live inner object at 0x28; fn_8034F250 stores the borrowed matrix pointer at 0x10 of
     * that inner object, so that consumer must stop using it before m_model is replaced or
     * destroyed. */
    void CreateModel();

    /* Prints "%s::Initialize\n", registers vehicle type 8 and AirWing model resources (0x53, 0x54)
     * (name inferred). */
    static void Initialize();
    /* Prints "%s::Finalize\n" (name inferred). */
    static void Finalize();
    /* Allocates and returns a new AirWing (name inferred). */
    static TVehicleBase *Create(int type);

    static const char *s_name;

  private:
    void DeleteModel() {
        if (m_model != 0) {
            delete m_model;
            m_model = 0;
        }
    }
};
CHECK_SIZEOF(Vehicle::BirdBase::AirWing, 0x120);

} // namespace BirdBase
} // namespace Vehicle

extern "C" {
void fn_801B4204(void);
}

#endif
