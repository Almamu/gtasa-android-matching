# The host test program: the toolkit and WAMR with the game stubbed, for any Linux machine.
#
#   cmake -S toolkit/host -B build/toolkit-host -G Ninja && ninja -C build/toolkit-host
#   ctest --test-dir build/toolkit-host          after toolkit/sdk/build-mods.sh (MODS_DIR, default build/mods)
cmake_minimum_required(VERSION 3.16)
project(mods_host C CXX ASM)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(TOOLKIT ${ROOT}/toolkit)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# the host's own build: linux_x86_64 on a 64-bit machine, linux_i686 with -DGTASA_MODS_BUILD=linux_i686 and -m32 flags
if(NOT GTASA_MODS_BUILD)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(GTASA_MODS_BUILD linux_x86_64)
  else()
    set(GTASA_MODS_BUILD linux_i686)
  endif()
endif()
include(${TOOLKIT}/wamr.cmake)

# the hook table's ids for this build (the host has no wrappers: mods_host calls the hooks itself)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(TOOLKIT_GEN ${CMAKE_BINARY_DIR}/toolkit)
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${TOOLKIT}/gen/genhooks.py --platform ${GTASA_MODS_BUILD}
                        --csv ${TOOLKIT}/hooks.csv --out ${TOOLKIT_GEN}
                RESULT_VARIABLE GENHOOKS_RESULT)
if(GENHOOKS_RESULT)
  message(FATAL_ERROR "toolkit/gen/genhooks.py failed")
endif()
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${TOOLKIT}/gen/genclasses.py --csv ${TOOLKIT}/api/classes.csv
                        --out ${TOOLKIT_GEN}
                RESULT_VARIABLE GENCLASSES_RESULT)
if(GENCLASSES_RESULT)
  message(FATAL_ERROR "toolkit/gen/genclasses.py failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${TOOLKIT}/hooks.csv ${TOOLKIT}/gen/genhooks.py
             ${TOOLKIT}/api/classes.csv ${TOOLKIT}/gen/genclasses.py)

add_library(gtasa_toolkit STATIC
  ${TOOLKIT}/core/budget.cpp ${TOOLKIT}/core/net.cpp ${TOOLKIT}/core/permissions.cpp ${TOOLKIT}/core/conflicts.cpp ${TOOLKIT}/core/hooks.cpp ${TOOLKIT}/core/testmode.cpp ${TOOLKIT}/core/loader.cpp ${TOOLKIT}/core/log.cpp ${TOOLKIT}/core/manifest.cpp ${TOOLKIT}/core/mod.cpp ${TOOLKIT}/core/package.cpp
  ${TOOLKIT}/core/runtime.cpp
  ${TOOLKIT_GEN}/classes.natives.gen.cpp ${TOOLKIT}/api/api_draw.cpp ${TOOLKIT}/api/api_net.cpp ${TOOLKIT}/api/api_world.cpp ${TOOLKIT}/api/api_files.cpp ${TOOLKIT}/core/files.cpp ${TOOLKIT}/api/api_log_time.cpp ${TOOLKIT}/api/registry.cpp)
target_include_directories(gtasa_toolkit PUBLIC ${TOOLKIT_GEN} ${TOOLKIT})
target_link_libraries(gtasa_toolkit PUBLIC wamr)
target_compile_options(gtasa_toolkit PRIVATE -Wall -Wextra -Wno-unused-parameter)

add_executable(mods_host ${TOOLKIT}/host/mods_host.cpp ${TOOLKIT}/host/game_stub.cpp ${TOOLKIT}/host/backend_host.cpp
  ${TOOLKIT}/host/classes_stub.cpp ${TOOLKIT}/backend/posix/files_posix.cpp ${TOOLKIT}/backend/posix/net_posix.cpp)
target_link_libraries(mods_host PRIVATE gtasa_toolkit)
target_compile_options(mods_host PRIVATE -Wall -Wextra -Wno-unused-parameter)

# The test mods, built by toolkit/sdk/build-mods.sh
set(MODS_DIR ${ROOT}/build/mods CACHE PATH "where toolkit/sdk/build-mods.sh wrote the mods")
enable_testing()
add_test(NAME examples COMMAND mods_host run ${MODS_DIR}/examples 900)
add_test(NAME tests COMMAND mods_host run ${MODS_DIR}/tests 900)
# interface version 1's test mods as they were built: later versions must still run them unchanged (SC-006)
add_test(NAME archive_v1 COMMAND mods_host run ${TOOLKIT}/sdk/tests/archive/v1 900)
# each set on its own (its own order.cfg): the sets toolkit/sdk/tests/sets/ has
file(GLOB TEST_SETS LIST_DIRECTORIES true ${TOOLKIT}/sdk/tests/sets/*)
foreach(set ${TEST_SETS})
  if(IS_DIRECTORY ${set})
    get_filename_component(name ${set} NAME)
    add_test(NAME set_${name} COMMAND mods_host run ${MODS_DIR}/sets/${name} 300)
    # each set in a user area of its own, fresh for its first run
    set(user ${CMAKE_BINARY_DIR}/user-${name})
    add_test(NAME set_${name}_clean COMMAND ${CMAKE_COMMAND} -E rm -rf ${user})
    set_tests_properties(set_${name}_clean PROPERTIES FIXTURES_SETUP clean_${name})
    set_tests_properties(set_${name} PROPERTIES ENVIRONMENT GTASA_MODS_HOST_USER=${user} FIXTURES_REQUIRED clean_${name})
  endif()
endforeach()
# the persist set's second run, in the same user area: it must see the first's file
add_test(NAME set_persist_run2 COMMAND mods_host run ${MODS_DIR}/sets/persist 300)
set_tests_properties(set_persist_run2 PROPERTIES DEPENDS set_persist
                     ENVIRONMENT "GTASA_MODS_HOST_USER=${CMAKE_BINARY_DIR}/user-persist;GTASA_MODS_TEST_RUN=2")
# the network across two programs: the echo server in one mods_host, the client in another (toolkit/host/net-test.sh)
add_test(NAME net_two_programs COMMAND ${TOOLKIT}/host/net-test.sh $<TARGET_FILE:mods_host> ${MODS_DIR}/sets/net_echo)
