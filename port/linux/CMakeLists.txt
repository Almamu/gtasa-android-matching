# The native Linux build (i386 for now): the units of config/units.csv, with the Android platform layer replaced by
# platform/. src/ is shared with the matching build and isn't changed: see README.md.
cmake_minimum_required(VERSION 3.16)
project(gtasa-linux C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

get_filename_component(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)

# The modding toolkit (toolkit/README.md, included at the end): its patches join the port's when it's on
option(GTASA_MODS "Embed the modding toolkit" OFF)
set(TOOLKIT_PATCH_DIRS)
if(GTASA_MODS)
  set(TOOLKIT_PATCH_DIRS ${ROOT}/toolkit/patches)
endif()

file(GLOB_RECURSE PATCHES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/patches/*.patch)
if(GTASA_MODS)
  file(GLOB_RECURSE TOOLKIT_PATCHES CONFIGURE_DEPENDS ${ROOT}/toolkit/patches/*.patch)
  list(APPEND PATCHES ${TOOLKIT_PATCHES})
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_CURRENT_SOURCE_DIR}/units.py ${ROOT} ${CMAKE_BINARY_DIR}
                        ${TOOLKIT_PATCH_DIRS}
                OUTPUT_FILE ${CMAKE_BINARY_DIR}/units.cmake RESULT_VARIABLE UNITS_RESULT)
if(UNITS_RESULT)
  message(FATAL_ERROR "units.py failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${ROOT}/config/units.csv ${ROOT}/config/thirdparty.csv ${CMAKE_CURRENT_SOURCE_DIR}/units.py
             ${PATCHES})
include(${CMAKE_BINARY_DIR}/units.cmake)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(GLES REQUIRED glesv2)
pkg_check_modules(OPENAL REQUIRED openal)

add_executable(gtasa ${GAME_SOURCES} platform/OSWrapperLinux.cpp platform/Input.cpp platform/Stubs.cpp)

target_include_directories(gtasa PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${ROOT}/src ${ROOT}/src/OSWrapper ${ROOT}/src/OSWrapper/OS_AND/BUILD/jnilibs
  ${ROOT}/thirdparty/nvidia-tegra ${ROOT}/thirdparty ${ROOT}/thirdparty/jpeg-6b
  ${ROOT}/thirdparty/zlib-1.1.3 ${ROOT}/thirdparty/libpng-1.6.34 ${ROOT}/thirdparty/mpg123-1.13.3/Mobile
  ${SDL2_INCLUDE_DIRS} ${GLES_INCLUDE_DIRS} ${OPENAL_INCLUDE_DIRS})

target_compile_options(gtasa PRIVATE
  -m32 -msse2 -mfpmath=sse -fno-strict-aliasing -fno-math-errno -w
  -include ${CMAKE_CURRENT_SOURCE_DIR}/include/gtasa_linux_compat.h)
target_compile_definitions(gtasa PRIVATE GTASA_LINUX PNG_ARM_NEON_OPT=0)
target_link_options(gtasa PRIVATE -m32 -no-pie)
target_link_libraries(gtasa PRIVATE ${SDL2_LINK_LIBRARIES} ${GLES_LINK_LIBRARIES} ${OPENAL_LINK_LIBRARIES}
                      pthread m dl)

set_property(SOURCE ${ROOT}/src/RWMBR/SDK/tool/png/rtpng.cpp APPEND PROPERTY COMPILE_OPTIONS
             -include ${CMAKE_CURRENT_SOURCE_DIR}/include/rtpng_compat.h)

# The modding toolkit: WebAssembly mods run by WAMR, hooked in by wrapping game functions at link time and by
# toolkit/patches/. OFF, the default, leaves the build exactly as it is.
if(GTASA_MODS)
  set(GTASA_MODS_TARGET gtasa)
  set(GTASA_MODS_BUILD linux_i686)
  set(GTASA_MODS_FLAGS -m32 -msse2 -mfpmath=sse)
  set(GTASA_MODS_BACKEND ${ROOT}/toolkit/backend/linux/backend_linux.cpp)
  include(${ROOT}/toolkit/toolkit.cmake)
endif()
