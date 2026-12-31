#ifndef GAME_CAMERA_CAMERAFACTORY_H
#define GAME_CAMERA_CAMERAFACTORY_H

#include <map>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraAdjust;
class CameraAdjustParam;
class CameraMode;
class CameraModeParam;
class CameraTargetInfo;

/* SonicteamUSA::System::Camera::CameraFactory (class name from RTTI): the registry of the functions
 * that create camera modes and adjusters, each under an id and a name. Its constructor registers
 * the engine's own three modes, and the game's factory (PJSCamera::PJSCameraFactory) adds the
 * others.
 *
 * All other names are inferred. */
class CameraFactory {
  public:
    typedef CameraMode *(*ModeCreateFunc)(const CameraModeParam *params, int unitIndex);
    typedef CameraAdjust *(*AdjustCreateFunc)(const CameraAdjustParam &params);

    /* The flags of a mode. Only the set camera editor that the North American Xbox release still
     * contains reads them (0x28A10, called at 0x16A8AD and 0x169778): it moves its own camera to
     * the extra eye and look point only for a mode with MODE_FLAG_EXTRA_CAMERA, and clears them for
     * the others. It does not test the other flag, which the two modes with a fixed eye have. */
    enum ModeFlag { MODE_FLAG_EXTRA_CAMERA = 0x1, MODE_FLAG_FIX_EYE = 0x2 };

    /* What is registered under an id.
     *
     * The constructors and destructors of both entries are inferred from the factory's object,
     * where nothing else is inlined into a caller that calls another inline function: the register
     * functions store the words in place (an inline constructor), and the pairs have out-of-line
     * destructors that destroy nothing (0x8000B9E8, 0x8000BA48, 0x8000B848 and 0x8000B8A0; an empty
     * inline destructor). The copy functions are the implicit ones. */
    struct ModeEntry {
        ModeEntry(const char *name_, ModeCreateFunc create_, int flags_)
            : name(name_), create(create_), flags(flags_) {}
        ~ModeEntry() {}

        /* 0x0 */ const char *name;
        /* 0x4 */ ModeCreateFunc create;
        /* 0x8 */ int flags;
    };
    struct AdjustEntry {
        AdjustEntry(const char *name_, AdjustCreateFunc create_) : name(name_), create(create_) {}
        ~AdjustEntry() {}

        /* 0x0 */ const char *name;
        /* 0x4 */ AdjustCreateFunc create;
    };

    CameraFactory();

    void RegisterAdjust(int id, const char *name, AdjustCreateFunc create);
    void RegisterMode(int id, const char *name, ModeCreateFunc create, int flags);
    /* The id must be registered. Returns null when it has no create function; params may be null
     * then. */
    CameraAdjust *CreateAdjust(int id, const CameraAdjustParam *params) const;
    /* The id must be registered with a create function. */
    CameraMode *CreateMode(int id, const CameraModeParam *params, int unitIndex) const;

    /* 0x00: vtable */
    /* Creates what a camera unit keeps about its target. */
    virtual CameraTargetInfo *CreateTargetInfo() = 0;
    virtual ~CameraFactory();

    /* 0x04 */ std::map<int, ModeEntry> m_modes;
    /* 0x14 */ std::map<int, AdjustEntry> m_adjusters;

  private:
    /* Null when nothing is registered under id. */
    const ModeEntry *FindModeEntry(int id) const;
    const AdjustEntry *FindAdjustEntry(int id) const;

    /* Copying is disabled in this reconstructed interface: no copy is known. */
    CameraFactory(const CameraFactory &);
    CameraFactory &operator=(const CameraFactory &);
};
CHECK_SIZEOF(CameraFactory, 0x24);
CHECK_SIZEOF(CameraFactory::ModeEntry, 0xC);
CHECK_SIZEOF(CameraFactory::AdjustEntry, 0x8);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
