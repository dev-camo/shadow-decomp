# Provenance

This decompilation builds on work that other decompilation and reverse-engineering projects have published. This page says which part of the source goes back to which project: code that was taken over or adapted, names, and code that was only compared.

Every reconstructed file is still verified against this game's own executable.

- [Dolphin SDK](#dolphin-sdk)
- [CodeWarrior runtime and MSL](#codewarrior-runtime-and-msl)
- [CRI middleware](#cri-middleware)
- [RenderWare](#renderware)
- [Boost](#boost)
- [CSD interface library](#csd-interface-library)
- [Game code](#game-code)
- [Tools](#tools)

## Dolphin SDK

`src/dolphin/`, `include/dolphin` and `include/libc`.

| Project | Used for |
| --- | --- |
| [Resident Evil 4](https://github.com/adonis-singh/re4) (GameCube) | The SDK headers and sources, and names of SDK functions |
| [Dolphin SDK 2004 decompilation](https://github.com/doldecomp/dolsdk2004) | Origin of the sources and headers that were taken from the Resident Evil 4 project, including the `SDK_REVISION` handling of the Nov 2004 GX/OS builds. Used directly for `CARDOpen.c`, `CARDNet.c`, `__start.c`, `__ppc_eabi_init.c`, `dsp_debug.c` and `odenotstub.c` |
| [Mario Party 4 PC port (partyboard)](https://github.com/mariopartyrd/partyboard) | The OdemuExi2 source `DebuggerDriver.c`, taken from the Resident Evil 4 project |

## CodeWarrior runtime and MSL

`src/PowerPC_EABI_Support/` and `src/Runtime.PPCEABI.H/`.

| Project | Used for |
| --- | --- |
| [The Legend of Zelda: Twilight Princess](https://github.com/zeldaret/tp) | Sources and headers of the runtime and of MSL C: fdlibm math, mem, mem_funcs, direct_io, signal, string, strtoul, strtold, wchar_io, arith, buffer_io, char_io, ctype, extras (file layout), file_io, FILE_POS, critical_regions, errno, ansi_files, uart_console_io_gcn, __va_arg, ptmf and NMWException. Also the build flags of the GC/2.7 runtime, the pool structures and `__pool_free` of the MSL `alloc.c`, and the fragment registration of Gecko_ExceptionPPC in `src/Runtime.PPCEABI.H/` |
| [The Legend of Zelda: The Wind Waker](https://github.com/zeldaret/tww) and [Twilight Princess](https://github.com/zeldaret/tp) | References for the runtime and the Dolphin OS: `GCN_mem_alloc.c`, abort, signal and the names of the heap functions. The Wind Waker also for the file layout of `CPlusLibPPC.cp` |
| [Pikmin 2](https://github.com/projectPiki/pikmin2) | Function names and sizes of the MSL allocator (`alloc.c`), the body of `__strtold` in `strtold.c`, the functions of `ansi_fp.c`, `printf.c`, `scanf.c` and `mbstring.c`, the sources and headers of MetroTRK, the data of `float.c` and `locale.c`, and the original sizes of the MSL `string.c` functions that the linker removed |
| [Super Mario Strikers](https://github.com/yannicksuter/smstrikers-decomp) | Reference for the shared node operations and the lookup with a key template in the MSL tree, the base of `<map>` |
| [Metroid Prime](https://github.com/PrimeDecomp/prime) and [Mario Kart: Double Dash!!](https://github.com/doldecomp/mkdd) | Comparison references for the MSL allocator |
| [newlib](https://github.com/mirror/newlib-cygwin/blob/master/newlib/libc/include/sys/reent.h) | The names of the PS2's C library state and its streams in `<cstdio>`: `_reent`, `_impure_ptr`, `_errno`, `_stdin`, `_stdout` and `_stderr` |
| [Sun fdlibm](https://www.netlib.org/fdlibm/k_tan.c) | The double-precision tangent kernel in MSL C (`k_tan.c`), adapted for the original's reciprocal of tiny arguments and its constant layout |

## CRI middleware

`src/CRI/` and its headers.

| Project | Used for |
| --- | --- |
| [Resident Evil 4](https://github.com/adonis-singh/re4) (GameCube) | Basis for most of `src/CRI/`: ADX (ADXF, ADXB format decoders, ADXSJD, ADXT init, header decoding, ADXPD, ADXRNA, ADXAMP, errors), LSC, SJ, SVM, CVFS and the MFCI/GCCI device interfaces, the Sofdec MPV/MPS/SFD and UTY helper units and the MWSTM stream glue. Also the CRI interface and Sofdec layout headers and names of CRI functions |
| [Mortal Kombat: Deception](https://github.com/ShulkMaster/mk-deception) (GameCube) | Reference for `svm.c`, `lsc.c` and `adx_fini.c`: function order and names such as `SVM_ExecSvrMain`/`Fs`/`Vsync`/`MwIdle`, `SVM_SetCbBdr`, `LSC_SetLpFlg` and `LSC_Start`. The inlined cosine helper `dctac_Cos` in `dct_ac.c`. The Sofdec `sfset_SetCondAll` helper, which groups the handle loop and the library default update in `sfd_set.c`. The device lookup and optional prefix in `cri_cvfs.c`. The timestamp queue in `sfd_pts.c`, which separates the packet search from the read-index update and uses a shared wrap macro. Names of the thread functions and callbacks of `adx_mgc.c` and of the `Finish` functions of the SFX and SUD libraries. The linker map shows which functions and variables of the library are static. The names `initScaleTbl` in `dct_fsri.c`, `sfadxt_UpdateFlowCnt` in `sfd_adxt.c`, `sfbuf_IsSjRbf` and `sfbuf_IsSjMem` in `sfd_buf.c`, `sfmpv_UpdateFlowCnt` in `sfd_mpv.c` and `MWSFSFX_DecideCompoMode` in `mwsfdsfx.c` |
| [Sonic Heroes](https://github.com/Jovinull/sonicheroes) | Comparison reference for `cri_cvfs.c` and `adx_fini.c`. The handlers of the ADXT preparation and playback states in `adx_tsvr.c`. Names of the thread functions and callbacks of `adx_mgc.c` |
| An unstripped PS2 binary of Sonic Heroes | Names of functions, most of them static, in `sj_mem.c`, `sj_rbf.c`, `sj_utl.c`, `lsc.c`, `lsc_ini.c`, `lsc_svr.c`, `svm.c`, `cri_cvfs.c`, `mfci.c`, `skg.h`, `adx_baif.c`, `adx_bau.c`, `adx_bsc.c`, `adx_dcd3.c`, `adx_sjd.c`, `adx_sje.c`, `adx_stmc.c`, `adx_tlk.c`, `adx_xpnd.c`, `cft_lib.c`, `mps_dec.c`, `mps_lib.c`, `mpv_err.c`, `mpv_hdec.c`, `mpv_lib.c`, `mwsfdcre.c`, `mwsfdfrm.c`, `mwsfdlib.c`, `mwsfdply.c`, `mwsfdset.c`, `mwsfdsfx.c`, `mwsfdsst.c`, `mwsfdsvm.c`, `mwsfdsvr.c`, `mwstm.c`, `sfd_adxt.c`, `sfd_aoap.c`, `sfd_buf.c`, `sfd_hds.c`, `sfd_lib.c`, `sfd_mps.c`, `sfd_mpv.c`, `sfd_mpvf.c`, `sfd_pl2.c`, `sfd_ply.c`, `sfd_pts.c`, `sfd_see.c`, `sfd_set.c`, `sfd_tim.c`, `sfd_trn.c`, `sfd_tst.c`, `sfd_uo.c`, `sfd_vom.c`, `sfh_main.c`, `sfx_alp.c`, `sfx_cnv.c`, `sfx_lib.c`, `sfx_set.c`, `sfx_zmv.c`, `sud_lib.c` and `uty_tmr.c`, of `mwPlySwitchToIdle`, and of the functions after which conditions in `sfd.h` and `mpv.h` are named |
| [Sonic Adventure 2](https://github.com/reshaped/sonic-adventure-2) | The symbol table of its event module confirms the Sofdec helper name `sfset_SetCondAll` and names `sfmps_SkipZeroPack` and `sfmps_SetMpsRaw`; the latter groups the saved video and audio system headers in `sfd_mps.c`. Reference for `ADXB_EndDecode` and its block and padding calculations, and for the byte cursor and the two packet header lengths that `SFHDS_SetHdr` uses in `sfd_hds.c` |
| [Street Fighter III: 3rd Strike](https://github.com/crowded-street/3s-decomp) | A newer `lsc.c`: source order, numbering of the error codes and names such as `LSC_ResetEntry` and the LSC stream queries. Function bodies and ADXF/ADXSTM function names in `adx_fs.c`. Function names, order and error codes in `adx_lsc.c`. `ADXT_StartFname` and `ADXT_StartAfs` in `adx_tlk2.c`, and ADXT names such as `ADXT_StopWithoutLsc` and `ADXT_GetTimeReal`. The Pro Logic II loop in front of `ADXB_EndDecode` in `adx_bsc.c`. The separate preparation and playback states of the server in `adx_tsvr.c`. The symbols confirm the names of the thread functions of `adx_mgc.c`. The declarations of the stream joints in `sj.h`, such as `SJ_LIN_FREE`, `SJ_LIN_DATA`, `SJCK_LEN_MAX` and `UUID`, and the type `ADXRNA` in `adx_rna.h`. The record `ADX_TALK`, the constants and the function declarations of the player in `adx_t.h`, the record `ADXM_TPRM` in `adx.h` and the names `ADXB_EvokeExpandPl2` in `adx_bsc.c`, `ADXSTM_GetFileSct` in `adx_stmc.c`, `ADXM_SetCbSleepMwIdle` in `adx_mgc.c`, `adxt_detach_ahx`, `adxt_detach_pl2` and `adxt_time_adjust_trap` in `adx_tlk.c` and `adxt_set_outpan` in `adx_tsvr.c`. Types, constants and declarations of the player in `crimwsfd.h` (from Ver. 2.31 of CRI's header) |
| [Teenage Mutant Ninja Turtles 2: Battle Nexus](https://github.com/xntrz/tmnt2) (PC reimplementation) | Structure of `adx_fs.c`: public `ADXF_*` entries wrapping `adxf_*` workers. Constants and size macros in `adx_f.h`, such as `ADXF_FMG_TYPE_SHORT`, `ADXF_CMD_SEEK` and `ADXF_CALC_PTINFO_SIZE`, and the declaration of `ADXF_Open` there. The declarations of `ADXT_SetCbDec`, `ADXT_EntryFnameRange` and `ADXT_StartFnameRangeLp` in `adx_t.h`. The members of `SFD_FLOWCNT` and `SFD_FRMM2V` in `sfd.h`; `MPV_PICATR` in `mpv.h` has the names of the latter, too. Types, members, constants and declarations of the player in `crimwsfd.h` (from Ver. 4.75 of CRI's header) |
| [The World Ends With You](https://github.com/Yotona/twewy) | Function order of `adx_crs.c` and the names `ADXCRS_Enter` and `ADXCRS_Leave`. Structure of `adx_stmc.c` (public `ADXSTM_*` entries over `adxstm_*` workers). The `ADXB_EndDecode` helper that the ADX decoder uses after a block finishes. The device lookup and optional prefix in `cri_cvfs.c`. `CRICFG_Read` and `CRICFG_ITEM` in `cfg_lib.c`. The form of the block decoders in `adx_dcd5.c` |
| [Dragon Ball Z: Budokai Tenkaichi 3](https://github.com/z3xox/Tenkaichi3Decomp) | Notes on the names of the workers and wrappers in `adx_fs.c` |
| [Xenoblade Chronicles](https://github.com/xbret/xenoblade) | The names `SJCRS_Init` and `SJCRS_Finish` in `sj_crs.c`, those of the workers for creation, reset and chunks in `sj_mem.c` and `sj_rbf.c`, `SVM_SetCbSvrWithString`, `SVM_SetCbSvrIdWithString`, `svm_SetCbSvr` and `svm_SetCbSvrId` in `svm.c`, `mfCiOptFn1` in `mfci.c`, `CRICFG_Read` in `cfg_lib.c`, `adxsjd_insert_proc` and `adxsjd_discard_proc` in `adx_sjd.c`, `ADXB_GetDecErrMode` in `adx_bsc.c`, `ADXPD_EntryPl2` in `adx_xpnd.c`, `axrna_start_flash` and `axrna_start_trans` in `ax_rna.c`, `ADXCRS_Finish` in `adx_crs.c`, `adxf_GetFnameRangeEx` in `adx_fs.c`, `adxt_ExecFsSvr` in `adx_fsvr.c`, `ADXT_ExecLscSvr` in `adx_lsc.c`, `adxt_ExecServer`, `adxt_GetTimeSfreq2`, `adxt_InsertSilence` and `adxt_StopWithoutLsc` in `adx_tlk.c`, `ADXSTM_ExecFsSvr` in `adx_stmc.c`, `mpvumc_InitOneRef` in `mpv_umc.c`, `SFTMR_GetTmr` and `SFTMR_GetTmrUnit` in `sfd_tmr.c`, the functions of `sfx_cnv.c` that set a callback, `SFX_CnvFrmByCbFunc`, `sfxcnv_ExecCnvFrmByCbFunc`, `SFX_SetBytePerPixelOutBuf` and `sfxcnv_MakeDstBufInf` there, `SFX_GetCnvBottomUp` in `sfx_set.c`, `mwsffrm_SetSudDatInf` in `mwsfdfrm.c`, `mwPlyStop` in `mwsfdply.c`, and `MWSFD_IsColAdjFrame`, `MWSFD_IsColAdjFile` and `MWSFD_GetFxType` in `mwsfdsfx.c` |
| [Resident Evil Code: Veronica X](https://github.com/AshfordFamily/recvx-decomp) (PS2) | Records, members, constants and parameter names of the stream joints (`sj.h`, `sj_uni.c`), the load scheduler (`lsc.h`), the virtual file system (`cvfs.h`), the ADX decoder (`adx_b.h`, `adx_dcd.h`, `adx_sjd.h`), the sound output (`adx_rna.h`) and the ADXT player (`adx_t.h`, `adx_f.h`, `adx_amp.h`). Names of static functions and of local variables in `adx_baif.c`, `adx_bau.c`, `adx_bsc.c`, `adx_bsps.c`, `adx_bwav.c`, `adx_dcd.c`, `adx_dcd5.c`, `adx_sjd.c`, `adx_stmc.c`, `adx_tlk.c`, `adx_tsvr.c` and `adx_xpnd.c` |
| [MapleStory 2](https://github.com/riyukuro/GFx418-Recomp) (PC client) | The names `sjmem_Init` and `sjmem_Finish` in `sj_mem.c`, `sjrbf_Init` and `sjrbf_Finish` in `sj_rbf.c`, `svm_SetCbSvr`, `svm_SetCbSvrId` and `svm_DelCbSvr` in `svm.c`, `DCT_AcFdctDouble` in `dct_ac.c`, `seq2dctfsir` in `dct_fsri.c`, `mpvbdec_SetupIxa` in `mpv_bdec.c`, `mpvcmc_InitMcOiTa` in `mpv_cmc.c`, and `mpvumc_CalcOfs`, `mpvumc_SubMbadr` and `mpvumc_IncreMbadr` in `mpv_umc.c` (`mpvumct_*` there). The static functions of `mpv_vlc.c` |

## RenderWare

`src/rw/` and `include/rw/`.

| Project | Used for |
| --- | --- |
| [Heavy Iron DWARF Dumps](https://github.com/seilc/hidwarfs) (the Ratatouille GameCube prototype of January 18, 2006) | The names of source files, static functions and variables, the enumerations, and the names, parameters and types of functions that the compiler expanded in this game, reconstructed from the prototype's debug data |
| [Ratatouille](https://github.com/seilc/rat), [The Incredibles](https://github.com/seilc/incredibles), [The Incredibles: Rise of the Underminer](https://github.com/seilc/rotu) and [The SpongeBob SquarePants Movie](https://github.com/bfbbdecomp/tssm) (GameCube) | The names of functions, data and source files: symbol maps of games with the same version of the library |
| [Piglet's Big Game](https://github.com/tgsm/pbg) (GameCube), [Silent Hill: Shattered Memories](https://github.com/shdecompilations/silent-hill-shattered-memories-rearc) and [Burnout 3 and Burnout Revenge](https://github.com/u0rhs/burnout3-symbols) (PlayStation 2) | The names of functions, data and source files that those four games do not have: symbol lists of other games |
| An unstripped PS2 binary of Sonic Heroes | The names of seven functions that the other lists do not have |
| [fdlibm](https://www.netlib.org/fdlibm/) via newlib ([acos](https://github.com/mirror/newlib-cygwin/blob/master/newlib/libm/math/ef_acos.c), [cube root](https://github.com/mirror/newlib-cygwin/blob/master/newlib/libm/common/sf_cbrt.c)) | The single-precision acos (`ef_acos.c`), adapted for the keyframe interpolation in `src/rw/plugin/hanim/stdkey.c`, and cube root (`sf_cbrt.c`), in `src/Game/System/Calc.cpp`; both float conversions are by Ian Lance Taylor, Cygnus Support. Their notices are kept with the code |

## Boost

`include/boost/`.

| Project | Used for |
| --- | --- |
| [Boost 1.32](https://www.boost.org/) (Boost Software License 1.0) | `config` (exception configuration), `assert`, `checked_delete`, `scoped_ptr`, `scoped_array`, `shared_ptr` with its `shared_count`, `weak_ptr`, `enable_shared_from_this`, `throw_exception`, `get_pointer`, `mem_fn`, `bind`, `visit_each`, `function` and `utility/addressof` are adapted from the Boost sources and checked against the game's code. Each file keeps its Boost copyright notice, and [`LICENSE_1_0.txt`](/include/boost/LICENSE_1_0.txt) is the license text |

## CSD interface library

`src/Game/CSD/` and `include/Game/CSD/`.

| Project | Used for |
| --- | --- |
| [BlueBlur](https://github.com/blueskythlikesclouds/BlueBlur) (Sonic Generations), [SWA](https://github.com/hedge-dev/SWA) (Sonic Unleashed), [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp) and [Marathon Library](https://github.com/ReimousTH/Sonic-The-Hedgehog-2006-Marathon-Library) (Sonic the Hedgehog, 2006), [OpenLW](https://github.com/Radfordhound/OpenLW) (list of file names) | Names only: the classes `SubjectBase`, `CObserverBase`, `CSceneObserver`, `CNodeObserver`, `CSceneMotionRepeat`, `CMotionPattern`, `CMotionPalette` and `CFontCollection`, the data types `Scene`, `Node` and `MotionPattern`, and the original names of the library's files |
| [Sega NN Binary Chunk File Specification](https://gist.github.com/Radfordhound/5650ef12209da2709a6bf9b705bdd79c), [Marathon](https://github.com/hyperbx/Marathon) (Sonic the Hedgehog, 2006) and [Sonic4Episode1](https://github.com/WanKerr/Sonic4Episode1) (Windows Phone) | The chunks of SEGA's NN format, after which the tags of `csdChunkTags.h` are named |

## Game code

`src/Game/` and `include/Game/` without the CSD library.

The subfolders are inferred: from the order in which the North American Xbox release links the files, from the namespaces of the classes, and from the subject of the files.

| Project | Used for |
| --- | --- |
| An unstripped PS2 binary of Sonic Heroes | Names of classes, functions and variables that the two games share: the sound module (`AudioManager`, `AudioTableUnit`, `IsndADX`, `IsndCallSE`), the light manager (`CLIGHT`), the atomic plugin (`RpAtomicMCC`), the clump functions (`ClumpUtility`), the framework (`RsFramework`, `gcn.c`, `main` and `MemoryFunctions`), and the memory card code (`TMemoryCardCtrl`, `TMemoryCardDrive`, `TMemoryCardHeader`, `TDes` and `TMD5`) |
| [Sega NN Binary Chunk File Specification](https://gist.github.com/Radfordhound/5650ef12209da2709a6bf9b705bdd79c), [Marathon](https://github.com/hyperbx/Marathon) (Sonic the Hedgehog, 2006), [Sonic4Episode1](https://github.com/WanKerr/Sonic4Episode1) (Windows Phone) and [SR2](https://github.com/KidWizardOfTheWeb/SR2) (Sonic Riders: Zero Gravity, PS2) | The format of SEGA's NN library, which the game's camera and light motion files have: what the members and the type values of `KeyFrameFile`, `KeyFrameMotion`, `KeyFrameCamera` and `KeyFrameLight` mean |

## Tools

| Project | Used for |
| --- | --- |
| [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [dtk-template](https://github.com/encounter/dtk-template) and [objdiff](https://github.com/encounter/objdiff) | Project tooling, build template and object diffing |
