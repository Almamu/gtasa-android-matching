# The toolkit in a port's game build, included by port/<platform>/CMakeLists.txt after its game target when
# GTASA_MODS is ON. Set before including it:
#   GTASA_MODS_TARGET   the game's executable target (its compile options and include paths are the game's)
#   GTASA_MODS_BUILD    the game build: linux_i686, linux_x86_64, windows_x86, windows_x86_64
#   GTASA_MODS_FLAGS    compile options the toolkit and WAMR need to match the game (e.g. -m32)
#   GTASA_MODS_BACKEND  the platform's backend source (toolkit/backend/<platform>/...)
# It builds WAMR and the toolkit, generates the hook wrappers (toolkit/gen/genhooks.py), adds them and the game side
# (toolkit/game/) to the game, links with one --wrap per wrapped hook, and checks before the link that no wrapped
# function is called from its own object (tools/wrapcheck.py).
set(TOOLKIT_DIR ${CMAKE_CURRENT_LIST_DIR})
get_filename_component(TOOLKIT_ROOT ${TOOLKIT_DIR}/.. ABSOLUTE)
set(TOOLKIT_GEN ${CMAKE_BINARY_DIR}/toolkit)

include(${TOOLKIT_DIR}/wamr.cmake)
target_compile_options(wamr PRIVATE ${GTASA_MODS_FLAGS})

find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${TOOLKIT_DIR}/gen/genhooks.py --platform ${GTASA_MODS_BUILD}
                        --csv ${TOOLKIT_DIR}/hooks.csv --out ${TOOLKIT_GEN}
                RESULT_VARIABLE TOOLKIT_GENHOOKS_RESULT)
if(TOOLKIT_GENHOOKS_RESULT)
  message(FATAL_ERROR "toolkit/gen/genhooks.py failed")
endif()
execute_process(COMMAND ${Python3_EXECUTABLE} -B ${TOOLKIT_DIR}/gen/genclasses.py --csv ${TOOLKIT_DIR}/api/classes.csv
                        --out ${TOOLKIT_GEN}
                RESULT_VARIABLE TOOLKIT_GENCLASSES_RESULT)
if(TOOLKIT_GENCLASSES_RESULT)
  message(FATAL_ERROR "toolkit/gen/genclasses.py failed")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${TOOLKIT_DIR}/hooks.csv ${TOOLKIT_DIR}/gen/genhooks.py
             ${TOOLKIT_DIR}/api/classes.csv ${TOOLKIT_DIR}/gen/genclasses.py)
file(STRINGS ${TOOLKIT_GEN}/wrapflags TOOLKIT_WRAPFLAGS)

add_library(gtasa_toolkit STATIC
  ${TOOLKIT_DIR}/core/budget.cpp ${TOOLKIT_DIR}/core/net.cpp ${TOOLKIT_DIR}/core/permissions.cpp ${TOOLKIT_DIR}/core/conflicts.cpp ${TOOLKIT_DIR}/core/hooks.cpp ${TOOLKIT_DIR}/core/testmode.cpp ${TOOLKIT_DIR}/core/loader.cpp ${TOOLKIT_DIR}/core/log.cpp
  ${TOOLKIT_DIR}/core/manifest.cpp ${TOOLKIT_DIR}/core/mod.cpp ${TOOLKIT_DIR}/core/package.cpp
  ${TOOLKIT_DIR}/core/runtime.cpp ${TOOLKIT_DIR}/backend/posix/files_posix.cpp ${TOOLKIT_DIR}/backend/posix/net_posix.cpp
  ${TOOLKIT_GEN}/classes.natives.gen.cpp ${TOOLKIT_DIR}/api/api_draw.cpp ${TOOLKIT_DIR}/api/api_net.cpp ${TOOLKIT_DIR}/api/api_world.cpp ${TOOLKIT_DIR}/api/api_files.cpp ${TOOLKIT_DIR}/core/files.cpp ${TOOLKIT_DIR}/api/api_log_time.cpp ${TOOLKIT_DIR}/api/registry.cpp ${GTASA_MODS_BACKEND})
target_include_directories(gtasa_toolkit PUBLIC ${TOOLKIT_GEN} ${TOOLKIT_DIR})
target_compile_options(gtasa_toolkit PRIVATE ${GTASA_MODS_FLAGS} -std=gnu++14)
# private: the game's own sources must not get WAMR's definitions and configuration header
target_link_libraries(gtasa_toolkit PRIVATE wamr)

# the wrappers and the game side are compiled as part of the game, with its flags and src/'s headers
target_sources(${GTASA_MODS_TARGET} PRIVATE ${TOOLKIT_GEN}/hooks.gen.cpp ${TOOLKIT_GEN}/classes.game.gen.cpp
                                            ${TOOLKIT_DIR}/game/game.cpp ${TOOLKIT_DIR}/game/handles.cpp)
target_link_libraries(${GTASA_MODS_TARGET} PRIVATE gtasa_toolkit)
target_link_options(${GTASA_MODS_TARGET} PRIVATE ${TOOLKIT_WRAPFLAGS})
# the game's objects, one per line: too many for one command line
file(GENERATE OUTPUT ${TOOLKIT_GEN}/objects.txt
     CONTENT "$<JOIN:$<TARGET_OBJECTS:${GTASA_MODS_TARGET}>,\n>\n")
# `mods-test`: the test mods in the game, unattended (toolkit/core/testmode.h), after toolkit/sdk/build-mods.sh. It
# needs the player's game data: GTASA_DATA in the environment; without it, it says so and does nothing.
set(GTASA_MODS_TEST_DIR ${TOOLKIT_ROOT}/build/mods/tests CACHE PATH "the test mods the mods-test target runs")
add_custom_target(mods-test
                  COMMAND sh -c "if [ -z \"$GTASA_DATA\" ]; then echo 'mods-test: skipped: set GTASA_DATA to your game data (port README)'; exit 0; fi; GTASA_MODS_DIR='${GTASA_MODS_TEST_DIR}' GTASA_MODS_TEST=newgame \"$<TARGET_FILE:${GTASA_MODS_TARGET}>\""
                  DEPENDS ${GTASA_MODS_TARGET}
                  USES_TERMINAL
                  COMMENT "Running the test mods in the game (GTASA_MODS_TEST=newgame)"
                  VERBATIM)

add_custom_command(TARGET ${GTASA_MODS_TARGET} PRE_LINK
                   COMMAND ${Python3_EXECUTABLE} -B ${TOOLKIT_ROOT}/tools/wrapcheck.py
                           --wrapflags ${TOOLKIT_GEN}/wrapflags @${TOOLKIT_GEN}/objects.txt
                   COMMENT "Checking every wrapped hook's callers are in other objects (tools/wrapcheck.py)"
                   VERBATIM)
