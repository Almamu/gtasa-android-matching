// The natives behind the imports, one group per toolkit/api/api_*.cpp file. The registry (registry.cpp) lists them with
// their WAMR signatures.
#pragma once

#include "wasm_export.h"

#include <stdint.h>

namespace gta_toolkit
{

// api_log_time.cpp
void Import_log(wasm_exec_env_t execEnv, uint32_t text, uint32_t len);
int32_t Import_frame_counter(wasm_exec_env_t execEnv);
int32_t Import_time_ms(wasm_exec_env_t execEnv);

// api_files.cpp
int32_t Import_file_open(wasm_exec_env_t execEnv, int32_t area, uint32_t path, uint32_t len, int32_t mode);
int32_t Import_file_read(wasm_exec_env_t execEnv, int32_t handle, uint32_t buffer, uint32_t len);
int32_t Import_file_write(wasm_exec_env_t execEnv, int32_t handle, uint32_t buffer, uint32_t len);
int32_t Import_file_size(wasm_exec_env_t execEnv, int32_t handle);
int32_t Import_file_seek(wasm_exec_env_t execEnv, int32_t handle, int32_t position);
int32_t Import_file_close(wasm_exec_env_t execEnv, int32_t handle);

// api_world.cpp: the toolkit's own functions over the game's world (not game functions)
int32_t Import_peds_near(wasm_exec_env_t execEnv, float x, float y, float z, float radius, uint32_t out, int32_t max);

// api_draw.cpp
int32_t Import_draw_text(wasm_exec_env_t execEnv, float x, float y, float size, uint32_t rgba, uint32_t text,
                         uint32_t len);
float Import_screen_aspect(wasm_exec_env_t execEnv);

}  // namespace gta_toolkit
