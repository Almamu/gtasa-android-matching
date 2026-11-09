# WAMR 2.4.5 (vendored subset, one change)

WebAssembly Micro Runtime, the interpreter the modding toolkit (`toolkit/`) embeds to run mods in the game builds.
Not part of the original game, not counted in progress, never linked into the matching builds.

- **Upstream:** <https://github.com/bytecodealliance/wasm-micro-runtime/releases/tag/WAMR-2.4.5> (published
  2026-06-29; the repository now redirects to `github.com/wasm-micro-runtime/wasm-micro-runtime`). Tarball
  <https://codeload.github.com/bytecodealliance/wasm-micro-runtime/tar.gz/refs/tags/WAMR-2.4.5>,
  sha256 `1ab09d51099f276ca4a1d6629f6b589aab2bd0caa01445e05031a4bed22c199b`.
- **Our changes:** one, `thirdparty/patches/wamr-2.4.5/instruction-count-writeback.patch`: the fast interpreter
  keeps an instruction budget's count in a local and never stores it back, so a caller can't tell how much of the
  budget a call used; the patch stores it in the exec env's `instructions_to_execute` when the call returns to
  native code or raises an exception (the toolkit's soft budget, research R6). WAMR's build files (`build-scripts/runtime_lib.cmake` and the `*.cmake` files it includes)
  aren't taken or run; they were read to find the sources and definitions of our one configuration
  (`toolkit/wamr_config.h`), which `toolkit/wamr-sources.txt` lists: the interpreter only (fast and classic), no AOT,
  JIT, WASI or libc-builtin, bulk memory and reference types on.
- **Taken** (the paths keep WAMR's tree; `tools/vendor-thirdparty.sh` has the exact list):
  - `core/config.h`, `core/version.h`, `core/iwasm/include/*.h` (the embedding API);
  - `core/iwasm/common/*.c`, `*.h` (what `iwasm_common.cmake` globs) and the native-call shims of the six game
    builds in `core/iwasm/common/arch/`: `invokeNative_arm.s`, `_arm_vfp.s`, `_aarch64.s`, `_ia32.s`, `_ia32.asm`,
    `_em64.s`, `_em64.asm`, `_mingw_x64.s`;
  - `core/iwasm/interpreter/`: `wasm_loader.c`, `wasm_runtime.c`, `wasm_interp_fast.c`, `wasm_interp_classic.c` and
    their headers (`iwasm_interp.cmake`; the mini loader left out);
  - `core/iwasm/aot/aot_runtime.h` and `core/iwasm/compilation/aot.h`: declarations only, which the interpreter build
    includes unconditionally (no AOT code is built);
  - the platforms: `core/shared/platform/include/`; `android/` and `linux/` (`platform_init.c`,
    `platform_internal.h`) with the files `platform_api_posix.cmake` keeps without WASI or the debugger
    (`common/posix/posix_blocking_op.c`, `posix_malloc.c`, `posix_memmap.c`, `posix_sleep.c`, `posix_thread.c`,
    `posix_time.c`); `windows/` without `win_file.c` (WASI only), and `common/memory/mremap.c`, which the Windows
    platform (and a POSIX libc without `mremap`) uses;
  - `core/shared/mem-alloc/` (`mem_alloc.c`, `mem_alloc.h`, `ems/`) and `core/shared/utils/*.c`, `*.h`;
  - `LICENSE`, `ATTRIBUTIONS.md`.
- **Left out:** AOT and both JITs (`core/iwasm/aot/*.c`, `compilation/`, `fast-jit/`), the libraries (`libc-builtin`,
  `libc-wasi`, pthreads, ...), `core/deps`, the other platforms and `invokeNative` variants (the SIMD ones among
  them), `product-mini/`, `wamr-compiler/`, `samples/`, `tests/`, the docs and every build script.
- **Licence:** Apache 2.0 with LLVM exceptions (`LICENSE`).
