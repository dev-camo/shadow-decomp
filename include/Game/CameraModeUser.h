#ifndef GAME_CAMERAMODEUSER_H
#define GAME_CAMERAMODEUSER_H

#include "Game/Callback.h"
#include "Game/CameraMode.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraModeUser (class name from RTTI): the camera mode that
 * fn_80009704 creates. Its create function allocates 0xD0 bytes (0x800098AC), and its constructor
 * sets the class's vtable and constructs the three callbacks at 0xAC, 0xB8 and 0xC4. */
class CameraModeUser : public CameraMode {
  public:
    /* The arguments of the camera's update event (class name from RTTI; member names inferred:
     * m_request from CameraModeUser::UnkSlot1 at 0x800099B8, m_dt from the call chain: the camera
     * manager's Update, CameraManagerUnit::Update, fn_8000E928 at 0x802706D4, UnkSlot1). */
    class UpdateEventArgs {
      public:
        /* 0x0 */ float m_dt;
        /* 0x4 */ CameraRequest *m_request;
    };
    /* The arguments of the camera's switch events (class name from RTTI; member name inferred
     * from CameraModeUser::UnkSlot2/UnkSlot3 at 0x8000996C/0x800098E4). */
    class SwitchEventArgs {
      public:
        /* 0x0 */ CameraRequest *m_request;
    };

    CameraModeUser(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Creates a mode with new (0x80009894; name inferred): it allocates 0xD0 bytes, the end of
     * the callback at 0xC4. CameraFactory's constructor (0x8000BD6C) registers it with the id
     * -0x3FE and the name "User". */
    static CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns -0x3FE (0x80009610). */
    virtual int UnkSlot0();
    /* When the callback at 0xC4 is not empty, calls it with a 2-word record that holds arg1 at 0x0
     * and entry at 0x4 (0x800099B8). */
    virtual void UnkSlot1(CameraRequest *entry, float arg1);
    /* When the member at 0xAC (UnkSlot2, 0x8000996C) or 0xB8 (UnkSlot3, 0x800098E4) is not empty,
     * calls it with a 1-word record that holds entry. */
    virtual void UnkSlot2(CameraRequest *entry);
    virtual void UnkSlot3(CameraRequest *entry);
    /* The deleting destructor (0x80009A50); 0x8026F928 calls it through the vtable with 1 to
     * delete a mode. */
    virtual ~CameraModeUser();

    /* The switch callbacks that UnkSlot2 (field_0xAC) and UnkSlot3 (field_0xB8) call when they are
     * not empty (constructor 0x80009D58). LamborghiniImpl's constructor sets them (0x800A6A24). */
    /* 0xAC */ CallbackSlot<void, SwitchEventArgs &> field_0xAC;
    /* 0xB8 */ CallbackSlot<void, SwitchEventArgs &> field_0xB8;
    /* Called with the update event arguments. */
    /* 0xC4 */ CallbackSlot<void, UpdateEventArgs &> m_callback;
};
CHECK_SIZEOF(CameraModeUser::UpdateEventArgs, 0x8);
CHECK_SIZEOF(CameraModeUser::SwitchEventArgs, 0x4);
CHECK_OFFSETOF(CameraModeUser, field_0xAC, 0xAC);
CHECK_OFFSETOF(CameraModeUser, field_0xB8, 0xB8);
CHECK_OFFSETOF(CameraModeUser, m_callback, 0xC4);
/* The size that the create function allocates (0x800098AC). */
CHECK_SIZEOF(CameraModeUser, 0xD0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

typedef SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs CameraUpdateEventArgs;

/* The type of CameraModeUser's callback (name inferred). */
typedef boost::function1<void, CameraUpdateEventArgs &> CameraUpdateCallback;

/* The type of CameraModeUser's switch callbacks (name inferred). */
typedef boost::function1<void, SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &>
    CameraSwitchCallback;

extern "C" {
/* Creates a camera mode user (behaviour from its body: calls fn_8026F6A4(-0x3FE, params, arg1)
 * and dynamic_pointer_casts the result to CameraModeUser). */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser>
fn_80009704(const UnkCameraModeParams_8000EBB0 *params, int arg1);
/* Resets a CameraModeUser shared_ptr (behaviour from its body: calls mode.reset()). */
void fn_80009618(boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> &mode);
}

#endif
