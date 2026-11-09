/* The one WAMR configuration of every game build (research R2): included before each WAMR source by toolkit/wamr.cmake
 * and toolkit/wamr.mk, so every platform runs mods with the same features. Only the platform's and the native-call
 * shim's definitions (BH_PLATFORM_*, BUILD_TARGET_*) differ, and those come from the build fragments. */
#ifndef GTASA_TOOLKIT_WAMR_CONFIG_H
#define GTASA_TOOLKIT_WAMR_CONFIG_H

/* the interpreter is the only tier WAMR has on all six builds; the fast one (about 10x native on i686, R1) */
#define WASM_ENABLE_INTERP 1
#define WASM_ENABLE_FAST_INTERP 1
/* per-callback instruction budgets: the same verdict on every machine (R6) */
#define WASM_ENABLE_INSTRUCTION_METERING 1
/* the gta.manifest custom section is read from the loaded module (R5) */
#define WASM_ENABLE_LOAD_CUSTOM_SECTION 1
/* clang's wasm32 defaults need both; part of the SDK's pinned feature set (R11) */
#define WASM_ENABLE_BULK_MEMORY 1
#define WASM_ENABLE_REF_TYPES 1

/* off: mods reach the game, files and network only through the toolkit's imports (FR-007) */
#define WASM_ENABLE_LIBC_WASI 0
#define WASM_ENABLE_LIBC_BUILTIN 0
/* off: a mod is single-threaded, called from the game's thread */
#define WASM_ENABLE_SHARED_MEMORY 0
#define WASM_ENABLE_THREAD_MGR 0
#define WASM_ENABLE_LIB_PTHREAD 0
/* off: not in the pinned feature set, and SIMD isn't available the same way on every target (R11) */
#define WASM_ENABLE_SIMD 0
/* off: compiled tiers are a later feature (R1); none exists for every build */
#define WASM_ENABLE_AOT 0
#define WASM_ENABLE_JIT 0
#define WASM_ENABLE_FAST_JIT 0
/* off: one module per mod, imports only from the toolkit's "gta" module */
#define WASM_ENABLE_MULTI_MODULE 0
/* the full loader, which checks modules completely before any of their code runs (FR-008) */
#define WASM_ENABLE_MINI_LOADER 0

/* WAMR's own allocator names, as its build scripts define them */
#define BH_MALLOC wasm_runtime_malloc
#define BH_FREE wasm_runtime_free

#endif
