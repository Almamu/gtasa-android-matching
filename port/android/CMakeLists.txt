cmake_minimum_required(VERSION 3.18)
project(gtasa-android C CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

if(ANDROID_ABI STREQUAL "arm64-v8a")
  set(GTASA_ARCH "arm64")
elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
  set(GTASA_ARCH "armv7")
else()
  message(FATAL_ERROR "Unsupported ANDROID_ABI: ${ANDROID_ABI} (expected arm64-v8a or armeabi-v7a)")
endif()

if(NOT Python3_EXECUTABLE)
  find_program(Python3_EXECUTABLE NAMES python3 python
    PATHS
      "${ANDROID_NDK}/toolchains/llvm/prebuilt/windows-x86_64/python3"
      "${ANDROID_NDK}/toolchains/llvm/prebuilt/linux-x86_64/python3/bin"
      "${ANDROID_NDK}/toolchains/llvm/prebuilt/darwin-x86_64/python3/bin"
    NO_CMAKE_FIND_ROOT_PATH
  )
endif()
if(NOT Python3_EXECUTABLE)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
endif()
execute_process(
  COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/units.py" "${ROOT}" "${GTASA_ARCH}"
  OUTPUT_FILE "${CMAKE_BINARY_DIR}/units.cmake"
  RESULT_VARIABLE UNITS_RESULT
)
if(UNITS_RESULT)
  message(FATAL_ERROR "port/android/units.py failed with code ${UNITS_RESULT}")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${ROOT}/config/units.csv"
  "${ROOT}/config/units-arm64.csv"
  "${ROOT}/config/thirdparty.csv"
  "${CMAKE_CURRENT_SOURCE_DIR}/units.py"
)
include("${CMAKE_BINARY_DIR}/units.cmake")

add_library(GTASA SHARED
  ${GAME_SOURCES}
  "${CMAKE_CURRENT_SOURCE_DIR}/Stubs.cpp"
  "${ROOT}/port/samp/samp_engine_hooks.cpp"
)

target_include_directories(GTASA PRIVATE
  "${ROOT}/src"
  "${ROOT}/port/samp"
)

target_compile_definitions(GTASA PRIVATE
  SAMP_BUILD=1
)

target_compile_options(GTASA PRIVATE
  -fno-strict-aliasing
  -fno-math-errno
  -w
  $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
  $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
)

if(GTASA_ARCH STREQUAL "arm64")
  target_compile_options(GTASA PRIVATE -ffp-contract=fast)
elseif(GTASA_ARCH STREQUAL "armv7")
  target_compile_options(GTASA PRIVATE -mfpu=neon)
endif()

target_link_libraries(GTASA PRIVATE
  android
  log
  EGL
  GLESv2
  OpenSLES
  m
  dl
)
