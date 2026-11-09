# WAMR for the ports' game builds (included by toolkit/toolkit.cmake): one static library, wamr, from the sources
# toolkit/wamr-sources.txt lists for GTASA_MODS_BUILD (linux_i686, linux_x86_64, windows_x86, windows_x86_64), with
# toolkit/wamr_config.h included first. WAMR's own build scripts aren't used (thirdparty/wamr/VENDOR.md).
enable_language(ASM)

set(WAMR_ROOT ${CMAKE_CURRENT_LIST_DIR}/../thirdparty/wamr/core)
set(WAMR_CONFIG ${CMAKE_CURRENT_LIST_DIR}/wamr_config.h)

if(NOT GTASA_MODS_BUILD)
  message(FATAL_ERROR "toolkit/wamr.cmake: set GTASA_MODS_BUILD (linux_i686, linux_x86_64, windows_x86, windows_x86_64)")
endif()
string(REGEX REPLACE "_.*" "" WAMR_PLATFORM ${GTASA_MODS_BUILD})
if(GTASA_MODS_BUILD STREQUAL linux_i686)
  set(WAMR_TARGET X86_32)
elseif(GTASA_MODS_BUILD STREQUAL linux_x86_64)
  set(WAMR_TARGET X86_64)
elseif(GTASA_MODS_BUILD STREQUAL windows_x86)
  set(WAMR_TARGET X86_32)
elseif(GTASA_MODS_BUILD STREQUAL windows_x86_64)
  set(WAMR_TARGET X86_64)
else()
  message(FATAL_ERROR "toolkit/wamr.cmake: unknown GTASA_MODS_BUILD ${GTASA_MODS_BUILD}")
endif()

# the rows of wamr-sources.txt for this build: all, posix (not on Windows), the platform's and the build's shim
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/wamr-sources.txt WAMR_ROWS REGEX "^[a-z]")
set(WAMR_SOURCES)
foreach(row ${WAMR_ROWS})
  string(REGEX REPLACE " .*" "" tag "${row}")
  string(REGEX REPLACE "^[^ ]+ " "" path "${row}")
  if(tag STREQUAL all OR tag STREQUAL WAMR_PLATFORM OR tag STREQUAL GTASA_MODS_BUILD
     OR (tag STREQUAL posix AND NOT WAMR_PLATFORM STREQUAL windows))
    list(APPEND WAMR_SOURCES ${WAMR_ROOT}/${path})
  endif()
endforeach()

# what WAMR's build scripts would define for this platform and target. Public: wasm_export.h reads some of them
string(TOUPPER ${WAMR_PLATFORM} platform_upper)
set(WAMR_DEFINITIONS BH_PLATFORM_${platform_upper} BUILD_TARGET_${WAMR_TARGET} BUILD_TARGET="${WAMR_TARGET}")
if(WAMR_PLATFORM STREQUAL linux)
  list(APPEND WAMR_DEFINITIONS _GNU_SOURCE WASM_HAVE_MREMAP=1)
else()
  list(APPEND WAMR_DEFINITIONS HAVE_STRUCT_TIMESPEC _WINSOCK_DEPRECATED_NO_WARNINGS WASM_HAVE_MREMAP=0)
endif()

add_library(wamr STATIC ${WAMR_SOURCES})
target_compile_definitions(wamr PUBLIC ${WAMR_DEFINITIONS})
target_include_directories(wamr PUBLIC
  ${WAMR_ROOT} ${WAMR_ROOT}/iwasm/include ${WAMR_ROOT}/iwasm/common ${WAMR_ROOT}/iwasm/interpreter
  ${WAMR_ROOT}/shared/platform/${WAMR_PLATFORM} ${WAMR_ROOT}/shared/platform/include ${WAMR_ROOT}/shared/mem-alloc
  ${WAMR_ROOT}/shared/utils)
# the configuration first, in every WAMR source and in everything that includes WAMR's headers
# (one SHELL: option, so CMake's de-duplication of repeated flags can't split -include from its file)
target_compile_options(wamr PUBLIC "$<$<COMPILE_LANGUAGE:C,CXX>:SHELL:-include ${WAMR_CONFIG}>")
target_compile_options(wamr PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu99> $<$<COMPILE_LANGUAGE:C,CXX>:-w>)
# the assembler doesn't mark the stack non-executable by itself
target_compile_options(wamr PRIVATE $<$<COMPILE_LANGUAGE:ASM>:-Wa,--noexecstack>)
if(WAMR_PLATFORM STREQUAL linux)
  target_link_libraries(wamr PUBLIC pthread m dl)
endif()
