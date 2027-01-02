"""Ninja build for the retail PlayStation 2 executables."""

import io
import json
import shlex
import shutil
import subprocess
import sys
from collections.abc import Callable
from pathlib import Path

import yaml

from tools.ninja_syntax import Writer, escape, escape_path
from tools.project import (
    EXE,
    Object,
    ProjectConfig,
    build_dtk_and_objdiff,
    calculate_progress,
    generate_objdiff_config,
    is_windows,
    prepare_build_sha_manifest,
)

COMPILER = "3.0.1b151-050317"
BINUTILS = "v0.10"
SCRIPTS = Path("tools/ps2")
Matching = True  # Use the compiled object in the link, as in configure.py.
NonMatching = False  # Compile for objdiff and keep the split object in the link.


def configure_ps2(
    config: ProjectConfig,
    mode: str,
    warn: str | None,
    msl_includes: list[str],
    categorize_objects: Callable[[ProjectConfig], None],
) -> None:
    config.linker_version = f"PS2/{COMPILER}"
    config.ldflags = ["-nostdlib", "-map closure,unused"]

    def flags(
        inline: str, opt: str = "-O4,p", enum: str = "min", rtti: str = "on"
    ) -> list[str]:
        return [
            opt,
            "-opt nointrinsics",
            "-inline " + inline,
            "-str reuse,readonly",
            "-RTTI " + rtti,
            "-Cpp_exceptions off",
            "-wchar_t on",
            "-bool on",
            "-enum " + enum,
            "-sdatathreshold 0",
            "-nodefaults",
            "-nosyspath",
            "-stderr",
            "-multibyte",
            "-DNDEBUG=1",
            "-DPLATFORM_PS2",
            f"-DVERSION_{config.version.replace('.', '_')}",
            "-DSHADOW_MATCHING",
            "-i include",
            *msl_includes,
            *([f"-W {warn}"] if warn else []),
        ]

    # CSD vtables have a null type information pointer, for example
    # RCObject<CTexList> at 0x86AB58 in the USA release (SLUS_212.61).
    csd_flags = flags("auto,bottomup,deferred", enum="int", rtti="off")
    effect_flags = flags("auto,bottomup,deferred")
    motion_flags = flags("on")
    heap_flags = flags("auto,bottomup,level=1,deferred")
    config.libs = [
        {
            "lib": "Game",
            "cflags": flags("auto,bottomup,level=1,deferred", opt="-O4,s"),
            "objects": [
                Object(Matching, "Game/CSD/fn_8035EB70.cpp", cflags=csd_flags),
                Object(Matching, "Game/CSD/csdInit.cpp", cflags=csd_flags),
                Object(Matching, "Game/CSD/csdMemoryAlloc.cpp", cflags=csd_flags),
                Object(Matching, "Game/CSD/csdNode.cpp", cflags=csd_flags),
                Object(Matching, "Game/CSD/fn_80361A24.cpp", cflags=csd_flags),
                Object(Matching, "Game/Motion/MotionMemory.cpp", cflags=motion_flags),
                Object(Matching, "Game/Motion/StrIDTable.cpp", cflags=motion_flags),
                Object(Matching, "Game/Camera/CameraModeParam.cpp"),
                Object(Matching, "Game/System/UnkLock_800379E4.cpp"),
                Object(Matching, "Game/Common/CharCommandUnit.cpp"),
                Object(Matching, "Game/Common/UnkObject_801DDE9C.cpp"),
                Object(Matching, "Game/Common/UnkObject_801E29CC.cpp"),
                Object(Matching, "Game/Common/TaskManager.cpp"),
                Object(Matching, "Game/Common/throw_exception.cpp"),
                Object(Matching, "Game/Set/SetFileName.cpp"),
                Object(Matching, "Game/Gadget/Gadget.cpp"),
                Object(Matching, "Game/Gadget/GadgetSwitchManager.cpp"),
                Object(Matching, "Game/Debug/TestEffect.cpp"),
                Object(Matching, "Game/Stage/Status/BulletCount.cpp"),
                Object(Matching, "Game/Stage/Status/GaugeMax.cpp"),
                Object(Matching, "Game/Collision/UnkObject_800C18AC.cpp"),
                Object(Matching, "Game/Event/EventFolder.cpp"),
                Object(Matching, "Game/Event/PjsEventActionData.cpp"),
                Object(Matching, "Game/Enemy/EnemyDataFile.cpp"),
                Object(Matching, "Game/Common/PlayTime.cpp"),
                Object(Matching, "Game/System/MD5.cpp"),
                Object(Matching, "Game/Gadget/GadgetCommand.cpp"),
                Object(Matching, "Game/Stage/Status/VehicleHealth.cpp"),
                Object(Matching, "Game/Mission/CountMission.cpp"),
                Object(Matching, "Game/Camera/SetCameraData.cpp"),
                Object(Matching, "Game/Camera/ExternalCameraRequest.cpp"),
                Object(Matching, "Game/Camera/StageDefaultCamera.cpp"),
                Object(Matching, "Game/Camera/StageUtilityCamera.cpp"),
                Object(Matching, "Game/Path/JointPathList.cpp"),
                Object(Matching, "Game/System/BitTable.cpp"),
                Object(Matching, "Game/System/HandleTable.cpp"),
                Object(Matching, "Game/System/HandleUser.cpp"),
                Object(Matching, "Game/System/SharedListPool.cpp"),
                Object(Matching, "Game/System/WeakListPool.cpp"),
                Object(Matching, "Game/Stage/Stg0000.cpp"),
                Object(Matching, "Game/Stage/Stg0402.cpp"),
                Object(Matching, "Game/Player/Npc/NpcSpawn.cpp"),
                Object(Matching, "Game/Mission/GoalMission.cpp"),
                Object(Matching, "Game/System/FileList.cpp"),
                Object(Matching, "Game/GameState/FrameTime.cpp"),
                Object(Matching, "Game/Gadget/GadgetBuilderCrashInfoCtrl.cpp"),
                Object(Matching, "Game/Stage/Stg0501.cpp"),
                Object(Matching, "Game/Stage/Stg0502.cpp"),
                Object(Matching, "Game/Weapon/WeaponSpecial.cpp"),
                Object(Matching, "Game/Weapon/Bullet/BulletVacuum.cpp"),
                Object(Matching, "Game/GameState/SplitScreen.cpp"),
                Object(Matching, "Game/Stage/Stg0710.cpp"),
                Object(Matching, "Game/Advertise/AdvBase.cpp"),
                Object(Matching, "Game/Advertise/AdvModeManager.cpp"),
                Object(Matching, "Game/Advertise/MenuInput.cpp"),
                Object(Matching, "Game/Mission/TimerGoalMission.cpp"),
                Object(Matching, "Game/Stage/StageSequenceBase.cpp"),
                Object(Matching, "Game/Player/Npc/NpcAmySound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcBeeSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcDoomsEyeSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcEggMonitorSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcEspioSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcKnucklesSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcMariaSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcOmegaSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcRougeSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcSonicSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcTailsSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcVectorSound.cpp"),
                Object(Matching, "Game/Effect/EffectSystem.cpp", cflags=effect_flags),
                Object(Matching, "Game/Boss/BossForceClear.cpp"),
                Object(Matching, "Game/System/RasterCache.cpp"),
                Object(Matching, "Game/Mission/TimerCountMission.cpp"),
                Object(Matching, "Game/GameState/OptionFlags.cpp"),
                Object(Matching, "Game/Stage/Stg0202.cpp"),
                Object(Matching, "Game/Stage/Stg0503.cpp"),
                Object(Matching, "Game/Stage/Stg0301.cpp"),
                Object(Matching, "Game/Stage/Stg0504.cpp"),
                Object(Matching, "Game/Stage/Stg0601.cpp"),
                Object(Matching, "Game/Stage/Stg0602.cpp"),
                Object(Matching, "Game/Event/PjsEventUtility.cpp"),
                Object(Matching, "Game/Player/BossSonic/BossSonicDesireBase.cpp"),
                Object(Matching, "Game/Peripheral/VibrationParams.cpp"),
                Object(Matching, "Game/Peripheral/VibrationServer.cpp"),
                Object(
                    Matching,
                    "Game/Peripheral/VibrationServerPS2.cpp",
                    progress_category=["game"],
                ),
                Object(
                    Matching, "Game/Stage/Sequence/StageSequencePlayFlashbackQueue.cpp"
                ),
                Object(Matching, "Game/System/Heap.cpp", cflags=heap_flags),
                Object(Matching, "Game/Math/Pi.cpp"),
                Object(Matching, "Game/Math/RandomGenerator.cpp"),
                Object(
                    Matching,
                    "Game/Peripheral/MouseManager.cpp",
                    cflags=flags("auto,bottomup,deferred", opt="-O4,s"),
                ),
                Object(Matching, "Game/CSD/fn_8035BA0C.cpp", cflags=csd_flags),
                Object(Matching, "Game/CSD/csdmMotionPattern.cpp", cflags=csd_flags),
                Object(
                    Matching, "Game/CSD/csdmSceneMotionRepeat.cpp", cflags=csd_flags
                ),
                Object(Matching, "Game/Camera/CameraMode.cpp"),
                Object(Matching, "Game/Camera/CameraRequest.cpp"),
                Object(Matching, "Game/Collision/CollisionResult.cpp"),
                Object(Matching, "Game/Collision/CollisionResultList.cpp"),
                Object(Matching, "Game/System/UpdateClumpUVAnim.cpp"),
                Object(Matching, "Game/Common/CharInfo.cpp"),
                Object(Matching, "Game/Common/CullingGroup.cpp"),
                Object(Matching, "Game/Camera/AdjustOnlyAov.cpp"),
                Object(Matching, "Game/Set/SetAdapter.cpp"),
                Object(Matching, "Game/Set/SetManagerTask.cpp"),
                Object(Matching, "Game/GameInfo/GameInfomation.cpp"),
                Object(Matching, "Game/Gadget/GadgetCallback.cpp"),
                Object(Matching, "Game/Gadget/GadgetCharInfo.cpp"),
                Object(Matching, "Game/Gadget/GadgetList.cpp"),
                Object(Matching, "Game/Gadget/GadgetStageData.cpp"),
                Object(Matching, "Game/Stage/StageAction.cpp"),
                Object(Matching, "Game/Stage/StageInfoTable.cpp"),
                Object(Matching, "Game/Camera/PJSCameraFactory.cpp"),
                Object(Matching, "Game/Camera/PJSCameraMode.cpp"),
                Object(Matching, "Game/Camera/PJSCameraSystem.cpp"),
                Object(Matching, "Game/Sound/ActStageController.cpp"),
                Object(Matching, "Game/Weapon/Weapon.cpp"),
                Object(Matching, "Game/Weapon/WeaponAutoRifle.cpp"),
                Object(Matching, "Game/Weapon/WeaponData.cpp"),
                Object(Matching, "Game/Weapon/WeaponEffect.cpp"),
                Object(Matching, "Game/Weapon/WeaponGunBase.cpp"),
                Object(Matching, "Game/Weapon/WeaponHandGun.cpp"),
                Object(Matching, "Game/Weapon/WeaponSubMachineGun.cpp"),
                Object(Matching, "Game/Weapon/Bullet/BulletBase.cpp"),
                Object(Matching, "Game/Weapon/Bullet/BulletManagerTask.cpp"),
                Object(Matching, "Game/Camera/CameraModeFixEye.cpp"),
                Object(Matching, "Game/Stage/Status/ActionButtons.cpp"),
                Object(Matching, "Game/Stage/Status/LifeCount.cpp"),
                Object(Matching, "Game/Stage/Status/RingCount.cpp"),
                Object(Matching, "Game/Stage/Status/ScoreCounters.cpp"),
                Object(Matching, "Game/Gadget/Common/BlockChange.cpp"),
                Object(Matching, "Game/Gadget/Common/Sample.cpp"),
                Object(Matching, "Game/Gadget/Common/SecretDoor.cpp"),
                Object(Matching, "Game/Gadget/Common/SetParticle.cpp"),
                Object(Matching, "Game/Collision/CharaColliGeneralBone.cpp"),
                Object(Matching, "Game/Collision/CharaColliManageTask.cpp"),
                Object(Matching, "Game/Player/PlayerBehaviorAirAttack.cpp"),
                Object(Matching, "Game/Player/PlayerBehaviorIdle.cpp"),
                Object(Matching, "Game/Player/PlayerBehaviorLanding.cpp"),
                Object(Matching, "Game/Player/PlayerBehaviorOttotto.cpp"),
                Object(Matching, "Game/Player/PlayerBehaviorStream.cpp"),
                Object(Matching, "Game/Player/PlayerWatch.cpp"),
                Object(Matching, "Game/Player/PlayerWeaponBase.cpp"),
                Object(Matching, "Game/Enemy/EnemyEffect.cpp"),
                Object(Matching, "Game/Enemy/EnemyParamCommon.cpp"),
                Object(Matching, "Game/Collision/CollisionDetail.cpp"),
                Object(Matching, "Game/Weapon/WeaponAntiTankMissile.cpp"),
                Object(Matching, "Game/Weapon/WeaponRocketLauncher.cpp"),
                Object(Matching, "Game/Weapon/WeaponAntiAircraftRifle.cpp"),
                Object(Matching, "Game/Weapon/WeaponCannonBase.cpp"),
                Object(Matching, "Game/Weapon/WeaponLightShot.cpp"),
                Object(Matching, "Game/Weapon/Bullet/BulletModel.cpp"),
                Object(Matching, "Game/Sound/SoundEffectRange.cpp"),
                Object(Matching, "Game/Weapon/WeaponBazooka.cpp"),
                Object(Matching, "Game/Weapon/WeaponGrenade.cpp"),
                Object(Matching, "Game/Weapon/WeaponFlashShot.cpp"),
                Object(Matching, "Game/Event/PjsEventCamera.cpp"),
                Object(Matching, "Game/Vehicle/Vehicle.cpp"),
                Object(Matching, "Game/Vehicle/VehicleData.cpp"),
                Object(Matching, "Game/Effect/EffectUtility.cpp"),
                Object(Matching, "Game/Effect/EffectArrangerUSA.cpp"),
                Object(Matching, "Game/Effect/EffectObjectUSA.cpp"),
                Object(Matching, "Game/Effect/EffectParticleUSA.cpp"),
                Object(Matching, "Game/Weapon/WeaponRingShot.cpp"),
                Object(Matching, "Game/Gadget/GadgetUtility.cpp"),
                Object(Matching, "Game/Gadget/Common/SetVehicle.cpp"),
                Object(Matching, "Game/Camera/CameraModeStop.cpp"),
                Object(Matching, "Game/Camera/CameraModeUser.cpp"),
                Object(Matching, "Game/Vehicle/VehicleUtility.cpp"),
                Object(Matching, "Game/Enemy/MotionSequenceModule.cpp"),
                Object(Matching, "Game/GameState/BuildSettings.cpp"),
                Object(Matching, "Game/Weapon/WeaponTankCannon.cpp"),
                Object(Matching, "Game/Gadget/Circus/ShootingGameManagerTask.cpp"),
                Object(Matching, "Game/Enemy/BkWingSmall.cpp"),
                Object(Matching, "Game/Enemy/EnemyPath.cpp"),
                Object(Matching, "Game/Mission/Mission.cpp"),
                Object(Matching, "Game/Mission/RingMission.cpp"),
                Object(Matching, "Game/Camera/SetCameraRange.cpp"),
                Object(Matching, "Game/Camera/SetCameraTrigger.cpp"),
                Object(Matching, "Game/Player/PlayerControl.cpp"),
                Object(Matching, "Game/Boss/BossMotion.cpp"),
                Object(Matching, "Game/Boss/BossCtrl.cpp"),
                Object(Matching, "Game/Boss/BossTarget.cpp"),
                Object(Matching, "Game/Vehicle/VehicleCarDriver.cpp"),
                Object(Matching, "Game/Common/PickupCharInfo.cpp"),
                Object(Matching, "Game/Effect/EffectParticle3DPJS.cpp"),
                Object(Matching, "Game/Effect/EffectRayUSA.cpp"),
                Object(Matching, "Game/Weapon/WeaponBigBarrel.cpp"),
                Object(Matching, "Game/Weapon/WeaponBlackBarrel.cpp"),
                Object(Matching, "Game/Player/PlayerShadowControl.cpp"),
                Object(Matching, "Game/Enemy/AI/GunRobotAI.cpp"),
                Object(Matching, "Game/Enemy/EnemyWalker.cpp"),
                Object(Matching, "Game/Gadget/Ruins/RainEffect.cpp"),
                Object(Matching, "Game/Weapon/WeaponVulcan.cpp"),
                Object(Matching, "Game/Enemy/AI/EggPawnAI.cpp"),
                Object(Matching, "Game/Vehicle/AirWingModel.cpp"),
                Object(Matching, "Game/Player/Npc/NpcWatch.cpp"),
                Object(Matching, "Game/Player/Npc/NpcControlNoControl.cpp"),
                Object(Matching, "Game/Player/Npc/NpcCommand.cpp"),
                Object(Matching, "Game/Boss/BossAfterCtrl.cpp"),
                Object(Matching, "Game/Player/Npc/NpcBehaviorHide.cpp"),
                Object(Matching, "Game/Mission/EnemyMission.cpp"),
                Object(Matching, "Game/Weapon/WeaponEggBazooka.cpp"),
                Object(Matching, "Game/Weapon/WeaponEggGun.cpp"),
                Object(Matching, "Game/Player/Npc/HideDistantNpc.cpp"),
                Object(Matching, "Game/Weapon/WeaponBattery.cpp"),
                Object(Matching, "Game/Gadget/Cyber/ElecCircuit.cpp"),
                Object(Matching, "Game/Gadget/Cyber/ElecCristalWallSwitch.cpp"),
                Object(Matching, "Game/GameState/CurrentStage.cpp"),
                Object(Matching, "Game/GameState/SequenceState.cpp"),
                Object(Matching, "Game/Gadget/Common/Footing.cpp"),
                Object(Matching, "Game/Gadget/Common/DamageBlock.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionDeadAction.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionEndAction.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionEventAction.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionInitAction.cpp"),
                Object(Matching, "Game/Player/Npc/NpcTarget.cpp"),
                Object(Matching, "Game/GameInfo/StageTitleTask.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionPauseAction.cpp"),
                Object(Matching, "Game/Common/ScoreData.cpp"),
                Object(Matching, "Game/System/WaitInitialize.cpp"),
                Object(Matching, "Game/Mission/EnemyMissionQuery.cpp"),
                Object(Matching, "Game/Player/Npc/NpcDoomsEye.cpp"),
                Object(Matching, "Game/Player/Npc/NpcEggMonitor.cpp"),
                Object(Matching, "Game/Player/Npc/NpcKnuckles.cpp"),
                Object(Matching, "Game/Player/Npc/NpcSonic.cpp"),
                Object(Matching, "Game/Player/Npc/NpcAmy.cpp"),
                Object(Matching, "Game/Player/Npc/NpcBee.cpp"),
                Object(Matching, "Game/Player/Npc/NpcEspio.cpp"),
                Object(Matching, "Game/Player/Npc/NpcMaria.cpp"),
                Object(Matching, "Game/Player/Npc/NpcOmega.cpp"),
                Object(Matching, "Game/Player/Npc/NpcRouge.cpp"),
                Object(Matching, "Game/Player/Npc/NpcTails.cpp"),
                Object(Matching, "Game/Player/Npc/NpcVector.cpp"),
                Object(Matching, "Game/Player/Npc/NpcMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcAmyMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcBeeMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcDoomsEyeMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcEggMonitorMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcEspioMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcKnucklesMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcMariaMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcOmegaMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcRougeMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcSonicMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcTailsMotion.cpp"),
                Object(Matching, "Game/Player/Npc/NpcVectorMotion.cpp"),
                Object(Matching, "Game/Gadget/Cyber/ElecPillar.cpp"),
                Object(Matching, "Game/Weapon/WeaponLaserRifle.cpp"),
                Object(Matching, "Game/Weapon/WeaponReflector.cpp"),
                Object(Matching, "Game/Weapon/WeaponSplitter.cpp"),
                Object(Matching, "Game/Gadget/Ark/GrindGadget.cpp"),
                Object(Matching, "Game/Player/PlayerKind.cpp"),
                Object(Matching, "Game/Effect/EffectLocusUSA.cpp"),
                Object(Matching, "Game/Event/PjsEventLight.cpp"),
                Object(Matching, "Game/Gadget/Cyber/ElecSmallPillar.cpp"),
                Object(Matching, "Game/Gadget/Common/MissionClearCollision.cpp"),
                Object(Matching, "Game/Player/PlayerShadowWeaponCannon.cpp"),
                Object(Matching, "Game/Player/PlayerShadowWeaponLockon.cpp"),
                Object(Matching, "Game/Player/PlayerShadowWeaponStick.cpp"),
                Object(Matching, "Game/Player/PlayerShadowWeaponVacuum.cpp"),
                Object(Matching, "Game/Weapon/WeaponVacuumBase.cpp"),
                Object(Matching, "Game/Gadget/Common/DarkSpinEntrance.cpp"),
                Object(Matching, "Game/Stage/StageTriggerEventTask.cpp"),
                Object(Matching, "Game/Gadget/Cyber/ElecBomb.cpp"),
                Object(Matching, "Game/Gadget/Ark/BackDrop.cpp"),
                Object(Matching, "Game/Weapon/WeaponSpecialHealCannon.cpp"),
                Object(Matching, "Game/Weapon/WeaponSpecialOmochaoGun.cpp"),
                Object(Matching, "Game/Weapon/WeaponSpecialSatelliteLaser.cpp"),
                Object(Matching, "Game/Weapon/WeaponSpecialShadowRifle.cpp"),
                Object(Matching, "Game/Weapon/WeaponWormShooter.cpp"),
                Object(Matching, "Game/Player/PlayerResourceManager.cpp"),
                Object(Matching, "Game/Gadget/Common/ThrowContainer.cpp"),
                Object(Matching, "Game/Player/PlayerShadowElectric.cpp"),
                Object(Matching, "Game/Player/PlayerShadowSuper.cpp"),
                Object(Matching, "Game/Boss/BossRootTask.cpp"),
                Object(Matching, "Game/Stage/Stg0200.cpp"),
                Object(Matching, "Game/Stage/Stg0403.cpp"),
                Object(Matching, "Game/Enemy/EnemyVacuumBullet.cpp"),
                Object(Matching, "Game/Enemy/AI/EggPierrotAI.cpp"),
                Object(Matching, "Game/Camera/CameraTargetInfo.cpp"),
                Object(Matching, "Game/Player/BossSonic/BossSonic.cpp"),
                Object(Matching, "Game/Player/BossSonic/BossSonicControlAI.cpp"),
                Object(Matching, "Game/Player/BossSonic/BossSonicControlFactory.cpp"),
                Object(Matching, "Game/Player/BossSonic/BossSonicTarget.cpp"),
                Object(Matching, "Game/Player/Npc/NpcSonicTypeControlFactory.cpp"),
                Object(Matching, "Game/Player/Npc/NpcFlyTypeControlFactory.cpp"),
                Object(Matching, "Game/Weapon/Bullet/BulletMark.cpp"),
                Object(Matching, "Game/Enemy/AI/BkChaosAI.cpp"),
                Object(Matching, "Game/Advertise/AdvFolder.cpp"),
                Object(Matching, "Game/Math/ToRwMatrix.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonEffect.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonExecuter.cpp"),
                Object(Matching, "Game/Advertise/fn_802C8308.cpp"),
                Object(Matching, "Game/Mission/TimerMission.cpp"),
                Object(Matching, "Game/Vehicle/AirBoltModel.cpp"),
                Object(Matching, "Game/Vehicle/BirdModelBase.cpp"),
                Object(Matching, "Game/Weapon/WeaponAirBolt.cpp"),
                Object(Matching, "Game/Stage/Sequence/StageSequencePlay2POnce.cpp"),
                Object(Matching, "Game/Stage/Sequence/StageSequencePlay2PThree.cpp"),
                Object(Matching, "Game/Stage/Sequence/StageSequencePlayEvent.cpp"),
                Object(Matching, "Game/Stage/Sequence/StageSequencePlayOnce.cpp"),
                Object(Matching, "Game/Stage/StageBase.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonParam.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonBehaviorBase.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonDesireBase.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsBase.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsCharge.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsChargeMeter.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsHead.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsHPGauge.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsShoulder.cpp"),
                Object(Matching, "Game/Player/PlayerShadowSound.cpp"),
                Object(Matching, "Game/Player/PlayerSoundBase.cpp"),
                Object(
                    Matching, "Game/Effect/EffectArrangerRW3.cpp", cflags=effect_flags
                ),
                Object(
                    Matching, "Game/Effect/EffectObjectRW3.cpp", cflags=effect_flags
                ),
                Object(
                    Matching, "Game/Effect/EffectCommandExec.cpp", cflags=effect_flags
                ),
                Object(Matching, "Game/Effect/EffectArranger.cpp", cflags=effect_flags),
                Object(Matching, "Game/Effect/EffectObject.cpp", cflags=effect_flags),
                Object(
                    Matching, "Game/Effect/EffectGlobalParam.cpp", cflags=effect_flags
                ),
                Object(
                    Matching, "Game/Effect/EffectLensFlare.cpp", cflags=effect_flags
                ),
                Object(Matching, "Game/Effect/EffectShimmer.cpp", cflags=effect_flags),
                Object(Matching, "Game/Boss/Diablon/DiablonDesireEvent.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonBehaviorBeam.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonBehaviorBomb.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonBehaviorWipe.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonDesireBomb.cpp"),
                Object(Matching, "Game/Gadget/Common/HintController.cpp"),
                Object(Matching, "Game/Effect/EffectLauncherPJS.cpp"),
                Object(Matching, "Game/Effect/EffectManagerPJS.cpp"),
                Object(Matching, "Game/Effect/EffectVolumeShadowUSA.cpp"),
                Object(Matching, "Game/Effect/EffectGlobalParamUSA.cpp"),
                Object(Matching, "Game/Gadget/BlackComet/BAShield.cpp"),
                Object(Matching, "Game/Gadget/BlackComet/BDTrue.cpp"),
                Object(Matching, "Game/Mission/Message.cpp"),
                Object(Matching, "Game/Mission/MissionMessageTable.cpp"),
                Object(Matching, "Game/Weapon/WeaponHeavyShot.cpp"),
                Object(Matching, "Game/Player/Npc/NpcTalk.cpp"),
                Object(Matching, "Game/Boss/EggLastMech/EggLastMechGadget.cpp"),
                Object(Matching, "Game/Boss/EggLastMech/EggLastMechTask.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionSaveAction.cpp"),
                Object(Matching, "Game/Stage/Action/StageActionTryAgainAction.cpp"),
                Object(Matching, "Game/Player/Npc/NpcSound.cpp"),
                Object(Matching, "Game/Player/Npc/NpcBeeFeather.cpp"),
                Object(Matching, "Game/Player/Npc/NpcTailsTail.cpp"),
                Object(Matching, "Game/Boss/Diablon/DiablonPartsCameraControl.cpp"),
                Object(Matching, "Game/Boss/BossDesireBase.cpp"),
                Object(Matching, "Game/Stage/Status/KeyCount.cpp"),
                Object(Matching, "Game/Common/MaterialBlink.cpp"),
                Object(Matching, "Game/GameState/GameClock.cpp"),
                Object(
                    Matching, "Game/Boss/EggLastMech/EggLastMechEffectController.cpp"
                ),
                Object(Matching, "Game/Player/BossSonic/BossSonicWork.cpp"),
                Object(Matching, "Game/Boss/BossDesireManager.cpp"),
                Object(
                    Matching, "Game/Player/BossSonic/BossSonicDesireCounterAttack.cpp"
                ),
                Object(Matching, "Game/Player/BossSonic/BossSonicDesireDodge.cpp"),
                Object(Matching, "Game/Player/BossSonic/BossSonicSubControlJump.cpp"),
                Object(Matching, "Game/Player/PlayerBarrier.cpp"),
                Object(Matching, "Game/Gadget/Common/SetSeOneShot.cpp"),
                Object(Matching, "Game/Player/PlayerBarrierMagnetEffect.cpp"),
                Object(Matching, "Game/Gadget/Common/ThrowVacuumBomb.cpp"),
                Object(Matching, "Game/Vehicle/VehicleEffect.cpp"),
                Object(Matching, "Game/Weapon/EmbeddedWeapons.cpp"),
                Object(Matching, "Game/Stage/StageStaffroll.cpp"),
                Object(Matching, "Game/Advertise/AdvCsdEffect.cpp"),
                Object(Matching, "Game/Math/MatrixStack.cpp"),
                # Files that still link from the split and need library flags.
                Object(NonMatching, "Game/CSD/csdAccess.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdAnimation.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdByteOrder.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdDraw.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdLoader.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdMatrix.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdMotionPalette.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdFileSystem.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdTexList.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdmMotionPalette.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdmNode.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdmProject.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdmScene.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdmSceneList.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/CSD/csdmSceneObserver.cpp", cflags=csd_flags),
                Object(NonMatching, "Game/Motion/MotionPack.cpp", cflags=motion_flags),
                Object(NonMatching, "Game/Motion/MotionBone.cpp", cflags=motion_flags),
                Object(
                    NonMatching, "Game/Motion/MotionMatrix.cpp", cflags=flags("auto")
                ),
                Object(
                    NonMatching, "Game/Motion/MotionControl.cpp", cflags=motion_flags
                ),
                Object(NonMatching, "Game/Motion/MotionQuat.cpp", cflags=motion_flags),
                Object(NonMatching, "Game/Motion/MotionLib.cpp", cflags=motion_flags),
                Object(NonMatching, "Game/Motion/MotionCurve.cpp", cflags=motion_flags),
                Object(
                    NonMatching, "Game/Motion/MotionByteOrder.cpp", cflags=motion_flags
                ),
                Object(
                    NonMatching,
                    "Game/Math/Random.cpp",
                    cflags=flags("auto,bottomup,deferred"),
                ),
                Object(
                    NonMatching, "Game/Math/Angle.cpp", cflags=flags("auto,deferred")
                ),
                Object(
                    Matching, "Game/Effect/EffectManagerRW3.cpp", cflags=effect_flags
                ),
                Object(Matching, "Game/Effect/EffectBlurRW3.cpp", cflags=effect_flags),
                Object(
                    NonMatching, "Game/Effect/EffectGlareRW3.cpp", cflags=effect_flags
                ),
                Object(
                    NonMatching,
                    "Game/Effect/EffectParticleRW3.cpp",
                    cflags=effect_flags,
                ),
                Object(
                    NonMatching,
                    "Game/Effect/EffectVolumeShadowRW3.cpp",
                    cflags=effect_flags,
                ),
                Object(
                    NonMatching, "Game/Effect/EffectRayRW3.cpp", cflags=effect_flags
                ),
                Object(
                    NonMatching,
                    "Game/Effect/EffectGlobalLensFlareRW3.cpp",
                    cflags=effect_flags,
                ),
                Object(
                    NonMatching,
                    "Game/Effect/EffectFullScreenShimmerRW3.cpp",
                    cflags=effect_flags,
                ),
                Object(
                    NonMatching,
                    "Game/Effect/EffectScreenColorRW3.cpp",
                    cflags=effect_flags,
                ),
                Object(
                    NonMatching,
                    "Game/Effect/EffectGlobalParamRW3.cpp",
                    cflags=effect_flags,
                ),
                Object(
                    NonMatching, "Game/Effect/EffectLocusRW3.cpp", cflags=effect_flags
                ),
                Object(
                    NonMatching, "Game/Effect/EffectManager.cpp", cflags=effect_flags
                ),
                Object(Matching, "Game/Effect/EffectParticle.cpp", cflags=effect_flags),
                Object(Matching, "Game/Effect/EffectRay.cpp", cflags=effect_flags),
                Object(NonMatching, "Game/Effect/EffectLocus.cpp", cflags=effect_flags),
                Object(
                    NonMatching, "Game/System/RelocatableFile.cpp", cflags=heap_flags
                ),
            ],
        }
    ]
    if mode == "progress":
        calculate_progress(config)
        return

    config.build_check_sha_path = prepare_build_sha_manifest(config)
    build = config.out_path()
    manifest = build / "config.json"
    split = None
    if manifest.is_file():
        split = json.loads(manifest.read_text(encoding="utf-8"))

    data = io.StringIO()
    ninja = Writer(data)
    ninja.variable("ninja_required_version", "1.10")
    ninja.variable("python", f'"{sys.executable}"')
    args = config.configure_args
    command = subprocess.list2cmdline(args) if is_windows() else shlex.join(args)
    ninja.variable("configure_args", escape(command))
    ninja.variable("outdir", build)
    ninja.newline()

    tools = tool_paths(ninja, config)
    ninja.rule(
        "split",
        command='$python tools/ps2/split.py $in "$outdir" --as "$as" -j4',
        description="SPLIT $in",
        depfile=build / "dep",
        # configure learns the implicit outputs only after the first split.
        generator=True,
    )
    original = Path("orig") / config.version / config.version
    targets = []
    if split:
        targets.append(split["ldscript"])
        for unit in split["units"]:
            targets.append(unit["object"])
            targets.append(build / "asm" / Path(unit["name"]).with_suffix(".s"))
    ninja.build(
        manifest,
        "split",
        inputs=config.config_path,
        implicit=[
            original,
            config.check_sha_path,
            SCRIPTS / "split.py",
            "uv.lock",
            tools["as"],
        ],
        implicit_outputs=targets,
        variables={"as": tools["as"]},
    )

    # Assembly browsing and m2c need only the split, without the CodeWarrior tools.
    ninja.build("split", "phony", inputs=manifest)

    # As with the GameCube build, Ninja reruns configure after the first split.
    ninja.rule(
        "configure",
        command="$python configure.py $configure_args",
        generator=True,
        description="RUN configure.py",
        restat=True,
    )
    template = build / "objdiff.json.in"
    generated = ["build.ninja"]
    if split:
        generated.extend([template, build / "objects.txt"])
    ninja.build(
        generated,
        "configure",
        implicit=[
            manifest,
            "configure.py",
            # The game's categories follow the addresses of the USA GameCube release.
            "config/GUPE8P/splits.txt",
            "tools/project.py",
            "tools/ninja_syntax.py",
            "tools/versions.py",
            SCRIPTS / "project.py",
        ],
    )

    # Keep the previous outputs above so Ninja updates their timestamps in its log.
    # After a rename, wait for the new split before checking the source list.
    settings = yaml.safe_load(config.config_path.read_text(encoding="utf-8"))
    splits_path = Path(settings["splits"])
    latest_input = max(
        config.config_path.stat().st_mtime_ns, splits_path.stat().st_mtime_ns
    )
    if split and manifest.stat().st_mtime_ns >= latest_input:
        # The split names the files available for comparison in this release.
        # Only the explicit Matching entries replace a linker input.
        game_objects = config.libs[0]["objects"]
        explicit = {obj.name for obj in game_objects}
        for unit in split["units"]:
            name = unit["name"]
            if unit["autogenerated"] or not name.startswith("Game/"):
                continue
            if name not in explicit:
                game_objects.append(Object(NonMatching, name))

        categorize_objects(config)
        objects = config.objects()
        missing = objects.keys() - {unit["name"] for unit in split["units"]}
        if missing:
            raise ValueError(f"Missing PS2 split for {sorted(missing)}")
        # objdiff reports 100% for a category without files. Show a library's category
        # once the split names a file of it.
        config.progress_categories = [
            category
            for category in config.progress_categories
            if any(
                category.id in obj.options["progress_category"]
                for obj in objects.values()
            )
        ]
        # objdiff preserves user mappings by unit name across reconfigurations.
        # Keep compiler-specific names separate from the GameCube units.
        generate_objdiff_config(config, objects, dict(split, name="PS2"), template)
        link_inputs = compile_units(ninja, config, tools, split, objects)
        ninja.rule(
            "objdiff_config",
            command="$python tools/ps2/objdiff_config.py $in $out",
            description="CONFIG $out",
            restat=True,
        )
        ninja.build(
            "objdiff.json",
            "objdiff_config",
            inputs=template,
            implicit=["all_source", SCRIPTS / "objdiff_config.py"],
        )
        link(ninja, config, tools, split, link_inputs)
        reports(ninja, config, tools)
    else:
        ninja.default(escape_path(str(manifest)))

    Path("build.ninja").write_text(data.getvalue(), encoding="utf-8")


def tool_paths(ninja: Writer, config: ProjectConfig) -> dict[str, Path]:
    """Use a supplied toolchain or download the tools into the build directory."""
    base = config.build_dir / "tools"
    downloader = config.tools_dir / "download_tool.py"
    ninja.rule(
        "download_tool",
        command=f"$python {downloader} $tool $out --tag $tag",
        description="TOOL $out",
    )
    dtk, objdiff = build_dtk_and_objdiff(ninja, config)

    # The compiler and assembler downloads take a directory as their destination.
    # Track the actual executables, whose archived timestamps can be older.
    ninja.rule(
        "download_archive",
        command=f'$python {downloader} $tool "$destination" --tag $tag',
        description="TOOL $tool $tag",
        restat=True,
    )

    def download(tool, tag, destination, files):
        ninja.build(
            [destination / name for name in files],
            "download_archive",
            implicit=downloader,
            variables={"tool": tool, "tag": tag, "destination": destination},
        )

    compilers = config.compilers_path or base / "ps2" / COMPILER
    if not config.compilers_path:
        download("mwcps2", COMPILER, compilers, ["mwccps2.exe", "mwldps2.exe"])

    assembler = f"mips-ps2-decompals-as{EXE}"
    binutils = config.binutils_path or base / "ps2" / BINUTILS
    if not config.binutils_path:
        download("ps2-binutils", BINUTILS, binutils, [assembler])

    wrapper = config.compiler_wrapper()
    if config.use_wibo():
        ninja.build(
            wrapper,
            "download_tool",
            implicit=downloader,
            variables={"tool": "wibo", "tag": config.wibo_tag},
        )
    elif wrapper:
        wrapper = Path(shutil.which(str(wrapper)) or wrapper)
    ninja.variable("wrapper", f'"{wrapper}"' if wrapper else "")

    return {
        "as": binutils / assembler,
        "cc": compilers / "mwccps2.exe",
        "ld": compilers / "mwldps2.exe",
        "wrapper": wrapper,
        "dtk": dtk,
        "objdiff": objdiff,
    }


def compile_units(ninja, config, tools, split, objects):
    # CodeWarrior can allocate registers differently when the environment or command line
    # changes size. Give it the same program name and flags under wibo wherever it is
    # installed. The driver looks for its own executable on PATH.
    wibo = not is_windows() and tools["wrapper"].name == "wibo"
    if wibo:
        ninja.variable("ccdir", tools["cc"].parent)
        command = 'env -i PATH="$ccdir" $wrapper "$cc" -- mwccps2.exe @$out.rsp'
    else:
        command = '$wrapper "$cc" $cflags'
    command += " -gccdep -MMD -c $in -o $out"
    compiler_deps = [tools["cc"]]
    if not is_windows():
        command += ' && $python tools/transform_dep.py "$depfile" "$depfile"'
        compiler_deps.extend([tools["wrapper"], "tools/transform_dep.py"])
    ninja.rule(
        "cc",
        command=command,
        depfile="$depfile",
        deps="gcc",
        description="CC $out",
        rspfile="$out.rsp" if wibo else None,
        rspfile_content="$cflags" if wibo else None,
    )
    for obj in objects.values():
        ninja.build(
            obj.src_obj_path,
            "cc",
            inputs=obj.src_path,
            implicit=compiler_deps,
            variables={
                "cc": tools["cc"],
                "cflags": obj.options["cflags"] + obj.options["extra_cflags"],
                "depfile": obj.src_obj_path.with_suffix(".d"),
            },
        )
    ninja.build(
        "all_source", "phony", inputs=[o.src_obj_path for o in objects.values()]
    )

    # For inline functions and template statics, mwldps2 keeps the first
    # CodeWarrior definition. Preserve the order of the split.
    inputs = []
    for unit in split["units"]:
        obj = objects.get(unit["name"])
        if obj and obj.completed:
            inputs.append(obj.src_obj_path)
        else:
            inputs.append(unit["object"])
    return inputs


def link(ninja, config, tools, split, inputs):
    build = config.out_path()
    elf = build / "main.elf"
    binary = build / config.version
    # Keep the response file so coverage checks can use the actual link order.
    response = build / "objects.txt"
    contents = "".join(f'"{Path(path).as_posix()}"\n' for path in inputs)
    if not response.is_file() or response.read_text(encoding="utf-8") != contents:
        response.write_text(contents, encoding="utf-8")
    ninja.rule(
        "link",
        command='$wrapper "$ld" $ldflags -main $entry -o $out @"$outdir/objects.txt" "$script"',
        description="LINK $out",
    )
    ninja.build(
        elf,
        "link",
        inputs=inputs,
        implicit=[tools["ld"], response, split["ldscript"]]
        + ([tools["wrapper"]] if tools["wrapper"] else []),
        implicit_outputs=[build / "main.elf.xMAP"],
        variables={
            "ld": tools["ld"],
            "ldflags": config.ldflags,
            "entry": split["entry"],
            "script": split["ldscript"],
        },
    )
    ninja.rule(
        "strip",
        command="$python tools/ps2/strip.py $in $out",
        description="STRIP $out",
    )
    ninja.build(binary, "strip", inputs=elf, implicit=SCRIPTS / "strip.py")
    # Check global symbol placement in the unstripped ELF as well as the
    # final file. Stripping removes the names, so a hash alone cannot do both.
    compared = build / "main.elf.ok"
    ninja.rule(
        "compare",
        command='$python tools/ps2/compare.py "$config" $in --stamp $out',
        description="COMPARE $in",
    )
    ninja.build(
        compared,
        "compare",
        inputs=elf,
        implicit=SCRIPTS / "compare.py",
        variables={"config": config.config_path},
    )
    ninja.rule(
        "check",
        command='"$dtk" shasum -c "$sha" -o $out',
        description="CHECK $in",
        restat=True,
    )
    ninja.build(
        build / "ok",
        "check",
        inputs=binary,
        implicit=[compared, tools["dtk"], config.build_check_sha_path],
        variables={
            "dtk": tools["dtk"],
            "sha": config.build_check_sha_path,
        },
    )
    ninja.build("diff", "phony", inputs=[build / "ok", "objdiff.json"])


def reports(ninja, config, tools):
    build = config.out_path()
    raw = build / "report_unverified.json"
    report = build / "report.json"
    baseline = build / "baseline.json"
    changes = build / "report_changes.json"
    ninja.variable("objdiff", tools["objdiff"])
    ninja.build("always", "phony")

    # Developers need changes and changes_all even while a unit fails to
    # match. Only a verified build can produce report.json or a new baseline.
    ninja.rule(
        "report",
        command='"$objdiff" report generate -o $out',
        description="REPORT $out",
    )
    ninja.build(
        raw,
        "report",
        implicit=[
            tools["objdiff"],
            "objdiff.json",
            "all_source",
            build / "config.json",
        ],
    )
    ninja.rule(
        "verify",
        command='$python tools/ps2/report.py "$outdir" $in $out',
        description="VERIFY $out",
        restat=True,
    )
    deps = [
        SCRIPTS / "report.py",
        build / "ok",
        build / "main.elf.xMAP",
        build / "objects.txt",
    ]
    ninja.build(report, "verify", inputs=raw, implicit=deps)
    ninja.build("report", "phony", inputs=report)
    ninja.build(baseline, "verify", inputs=raw, implicit=[*deps, "always"])
    ninja.build("baseline", "phony", inputs=baseline)
    ninja.rule(
        "changes",
        # Only an explicit baseline command may update the reference.
        command='"$objdiff" report changes --format json-pretty "$outdir/baseline.json" $in -o $out',
        description="CHANGES",
    )
    ninja.build(changes, "changes", inputs=raw, implicit=[tools["objdiff"], "always"])
    ninja.rule("format", command="$python tools/changes_fmt.py $args $in")
    for name, args in (("changes", ""), ("changes_all", "--all")):
        ninja.build(
            name,
            "format",
            inputs=changes,
            implicit="tools/changes_fmt.py",
            variables={"args": args},
        )
    ninja.rule("progress", command="$python configure.py $configure_args progress")
    ninja.build("progress", "progress", inputs=report)
    ninja.default("progress" if config.progress else "diff")
