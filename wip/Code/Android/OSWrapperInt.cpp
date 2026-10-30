// Draft of Code/Android/OSWrapperInt.cpp (chunk #32), the OS wrapper's unity build: one compile unit that includes
// War Drum's OS wrapper sources and the NVIDIA helpers (docs/third-party.md). The order of the includes is the
// original's, recovered from the order of the first definitions in the code (the DWARF's decl_file of each function,
// by address); a function called before its definition sits where it's first called, as clang creates it there.
// Layout: each included file is at its original path under OSWrapper/ (wip/OSWrapper/... while the unit is a draft,
// src/OSWrapper/... once it matches), included relative to this file; their headers are under src/OSWrapper/ and
// are included as "OSWrapper/..." (the original's include paths -IC:/Projects/OSWrapper, OS_BASE/OS and OS_BASE/LIB
// aren't set for this unit; OS_AND/BUILD/jnilibs is, for NVIDIA's helpers: tools/configure.py).
//
// What's left (2026-10-30: 419/455 functions match; each file's TODO comments say more):
// - NVIDIA's third-party helpers (not counted; docs/third-party.md): nv_glesutil/nv_images, nv_hhdds, nv_log,
//   nv_math (nv_math, nv_matrix, nv_quat) and nv_shader are the samples pack's files (SDK v10.10) with the game's
//   changes, from build/thirdparty/nvidia-tegra (tools/fetch-thirdparty.sh); all 84 functions match. nv_thread.cpp
//   is decompiled, 4 of 5 (NVThreadGetCurrentJNIEnv's literal pool is in another order).
// - Calls to local functions across the unit only match once the whole layout does: the nv_event JNI callbacks
//   (NVEventJNIInit, Touch/Key/Accelerometer/Pause/Resume, QuitAndWait, SetWindowSize, NVLowMemory,
//   MultiTouchEvent), NvUtilInit, OS_ThreadLaunch, the TouchSense constructor, LIB_InputEvent, NvFGets,
//   ZIPFile::ReadExisting, OS_BillingUpdate, NVThreadSpawnJNIThread, AND_GetJNI and LoadAllGamesFromCloud are
//   otherwise identical, waiting for the codegen differences below (the helpers have the original's sizes now).
// - Codegen left: OS_FileOpen, OS_FileSetPosition, AND_FileUpdate (and NVEventAppMain, which inlines it where the
//   original calls it), ZIPFile::Initialize, NvFOpen, OS_GamepadTouchpad, OS_ConvertUTF16toUTF8,
//   ButtonContainer<100>::Update, findDataMatch, NVEventGetNextEvent, nvGetSystemCapabilities.
// - FAKEMATCH: ProcessEvents' case order (ANDMain.cpp) and TouchSense::run's loop (TouchSenseImm.cpp).
#include "../../OSWrapper/OS_AND/ANDDebug.cpp"
#include "../../OSWrapper/OS_AND/ANDFile.cpp"
#include "../../OSWrapper/OS_AND/ANDGamepad.cpp"
#include "../../OSWrapper/OS_AND/ANDKeyboard.cpp"
#include "../../OSWrapper/OS_AND/ANDLanguage.cpp"
#include "../../OSWrapper/OS_AND/ANDMain.cpp"
#include "../../OSWrapper/OS_AND/ANDMovie.cpp"
#include "../../OSWrapper/OS_AND/ANDPointing.cpp"
#include "../../OSWrapper/OS_AND/ANDSystem.cpp"
#include "../../OSWrapper/OS_AND/ANDThread.cpp"
#include "../../OSWrapper/OS_AND/ANDTiming.cpp"
#include "../../OSWrapper/OS_AND/ANDService.cpp"
#include "../../OSWrapper/OS_AND/ANDBilling.cpp"
#include "../../OSWrapper/OS_AND/ANDGameService.cpp"
#include "../../OSWrapper/OS_BASE/LIB/LIBZipFile.cpp"
#include "../../OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#include "../../OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/immersion/TouchSenseImm.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_apk_file/nv_apk_file.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_event/nv_event.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_glesutil/nv_images.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_hhdds/nv_hhdds.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_log/nv_log.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_math/nv_math.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_math/nv_matrix.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_math/nv_quat.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_shader/nv_shader.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_syscaps/nv_syscaps.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_thread/nv_thread.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/nv_util/nv_util.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/war_gamepad/war_gamepad.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/war_media/war_media.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/war_billing/war_billing.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/war_game_service/war_game_service.cpp"
#include "../../OSWrapper/OS_AND/BUILD/jnilibs/war_utils/war_http.cpp"
