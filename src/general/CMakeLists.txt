cmake_minimum_required(VERSION 3.22)
project(HOI4PerfAccelerator LANGUAGES C CXX)

# Enforce static CRT (/MT) across every target and third-party subproject
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

set(OUT_DIR "${CMAKE_SOURCE_DIR}/src/build" CACHE PATH "Binaries for this build tree")
set(PDX_PGO_MODE "OFF" CACHE STRING "Optional MSVC PGO mode: OFF|GEN|USE")
set_property(CACHE PDX_PGO_MODE PROPERTY STRINGS OFF GEN USE)

# Shared baseline x86-64 C++20 compiler flags (NEVER add /arch:AVX2 or /fp:fast here!)
add_library(perf_baseline_opts INTERFACE)
target_compile_features(perf_baseline_opts INTERFACE cxx_std_20)
target_compile_options(perf_baseline_opts INTERFACE
    /nologo /O2 /W4 /wd4324 /utf-8 /EHsc /fp:precise
)

# ==============================================================================
# Core SDK Submodules (GPL-3.0): algo_core, sig_engine, engine_core, clausewitz_kit
# Uses local sdk/ if present, otherwise reuses shared sibling SDK checkout.
# ==============================================================================
if(EXISTS "${CMAKE_SOURCE_DIR}/sdk/algo_core/CMakeLists.txt")
    set(_DEFAULT_SDK_ROOT "${CMAKE_SOURCE_DIR}/sdk")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/../../sdk/algo_core/CMakeLists.txt")
    set(_DEFAULT_SDK_ROOT "${CMAKE_SOURCE_DIR}/../../sdk")
else()
    set(_DEFAULT_SDK_ROOT "${CMAKE_SOURCE_DIR}/../EU4-Perf-Accelerator/sdk")
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/src/third_party/mimalloc/src/static.c")
    set(_DEFAULT_TP_ROOT  "${CMAKE_SOURCE_DIR}/src/third_party")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/../../third_party/mimalloc/src/static.c")
    set(_DEFAULT_TP_ROOT  "${CMAKE_SOURCE_DIR}/../../third_party")
else()
    set(_DEFAULT_TP_ROOT  "${CMAKE_SOURCE_DIR}/../EU4-Perf-Accelerator/src/third_party")
endif()

set(ALGO_CORE_DIR      "${_DEFAULT_SDK_ROOT}/algo_core"      CACHE PATH "" FORCE)
set(SIG_ENGINE_DIR     "${_DEFAULT_SDK_ROOT}/sig_engine"     CACHE PATH "" FORCE)
set(ENGINE_CORE_DIR    "${_DEFAULT_SDK_ROOT}/engine_core"    CACHE PATH "" FORCE)
set(CLAUSEWITZ_KIT_DIR "${_DEFAULT_SDK_ROOT}/clausewitz_kit" CACHE PATH "" FORCE)
set(THIRD_PARTY_DIR    "${_DEFAULT_TP_ROOT}"                 CACHE PATH "" FORCE)

add_subdirectory("${ALGO_CORE_DIR}"      "${CMAKE_BINARY_DIR}/algo_core")
add_subdirectory("${SIG_ENGINE_DIR}"     "${CMAKE_BINARY_DIR}/sig_engine")
add_subdirectory("${ENGINE_CORE_DIR}"    "${CMAKE_BINARY_DIR}/engine_core")
add_subdirectory("${CLAUSEWITZ_KIT_DIR}" "${CMAKE_BINARY_DIR}/clausewitz_kit")

# ==============================================================================
# HOI4 Thin Game Plugin -> src/build/hoi4_perf_accel.dll
# ==============================================================================
add_library(hoi4_perf_accel SHARED
    src/games/hoi4/plugin_main.cpp
    src/games/hoi4/hoi4_sigs.cpp
    src/games/hoi4/hoi4_startup.cpp
    src/games/hoi4/hoi4_save_accel.cpp
    src/games/hoi4/hoi4_threadpool.cpp
    src/games/hoi4/hoi4_frame_gov.cpp
    src/games/hoi4/hoi4_sim_accel.cpp
    src/games/hoi4/hoi4_supply_pwch.cpp
    src/games/hoi4/hoi4_kswi_jit.cpp
    src/games/hoi4/hoi4_jzmc_accel.cpp
    src/games/hoi4/hoi4_unit_ai_accel.cpp
    src/games/hoi4/hoi4_render_accel.cpp
    src/games/hoi4/hoi4_late_accel.cpp
    src/games/hoi4/hoi4_lpt_sched.cpp
    src/games/hoi4/hoi4_collapse_accel.cpp
    src/games/hoi4/hoi4_bench.cpp
)
target_include_directories(hoi4_perf_accel PRIVATE
    "${CMAKE_SOURCE_DIR}/src/games/hoi4"
)
target_link_libraries(hoi4_perf_accel PRIVATE
    perf_baseline_opts
    clausewitz_kit algo_core engine_core sig_engine
    mimalloc_static zlibstatic libdeflate_static
    advapi32 psapi user32
)
target_link_options(hoi4_perf_accel PRIVATE /NOIMPLIB /NOEXP)
if(MSVC)
    string(TOUPPER "${PDX_PGO_MODE}" _PDX_PGO_MODE_UP)
    if(_PDX_PGO_MODE_UP STREQUAL "GEN")
        target_compile_options(hoi4_perf_accel PRIVATE /GL)
        target_link_options(hoi4_perf_accel PRIVATE
            /LTCG:PGI
            "/PGD:${CMAKE_CURRENT_BINARY_DIR}/hoi4_perf_accel.pgd"
        )
    elseif(_PDX_PGO_MODE_UP STREQUAL "USE")
        target_compile_options(hoi4_perf_accel PRIVATE /GL)
        target_link_options(hoi4_perf_accel PRIVATE
            /LTCG:PGO
            "/PGD:${CMAKE_CURRENT_BINARY_DIR}/hoi4_perf_accel.pgd"
        )
    endif()
endif()
set_target_properties(hoi4_perf_accel PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUT_DIR}"
)

# ==============================================================================
# Offline Verification Suite -> src/build/test_hoi4_offline.exe
# ==============================================================================
add_executable(test_hoi4_offline
    src/tests/test_hoi4_offline.cpp
    src/games/hoi4/hoi4_mp_accel.cpp # Legacy controller tests only; not linked by the player DLL.
    src/games/hoi4/hoi4_sigs.cpp
    src/games/hoi4/hoi4_startup.cpp
    src/games/hoi4/hoi4_save_accel.cpp
    src/games/hoi4/hoi4_threadpool.cpp
    src/games/hoi4/hoi4_sim_accel.cpp
    src/games/hoi4/hoi4_supply_pwch.cpp
    src/games/hoi4/hoi4_kswi_jit.cpp
    src/games/hoi4/hoi4_jzmc_accel.cpp
    src/games/hoi4/hoi4_unit_ai_accel.cpp
    src/games/hoi4/hoi4_render_accel.cpp
    src/games/hoi4/hoi4_late_accel.cpp
    src/games/hoi4/hoi4_lpt_sched.cpp
    src/games/hoi4/hoi4_collapse_accel.cpp
)
target_compile_definitions(test_hoi4_offline PRIVATE HEAF_MP_TESTS=1)
target_include_directories(test_hoi4_offline PRIVATE
    "${CMAKE_SOURCE_DIR}/src/tests"
    "${CMAKE_SOURCE_DIR}/src/games/hoi4"
)
target_link_libraries(test_hoi4_offline PRIVATE
    perf_baseline_opts
    clausewitz_kit algo_core engine_core sig_engine
    mimalloc_static zlibstatic libdeflate_static
    advapi32 psapi user32
)
set_target_properties(test_hoi4_offline PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUT_DIR}"
)

# Single player package: a single owner of the native script query.
set(HLYM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../integrations/hlym")
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/guards.obj"
 COMMAND ml64 /nologo /c "/Fo${CMAKE_BINARY_DIR}/guards.obj" "${HLYM_DIR}/guards.asm"
 DEPENDS "${HLYM_DIR}/guards.asm" VERBATIM)
add_library(player_integration STATIC "${HLYM_DIR}/bridge.cpp" "${CMAKE_BINARY_DIR}/guards.obj")
target_link_libraries(player_integration PRIVATE perf_baseline_opts)
target_include_directories(player_integration PUBLIC "${HLYM_DIR}")
foreach(t hoi4_perf_accel test_hoi4_offline)
 target_link_libraries(${t} PRIVATE player_integration)
endforeach()

option(HEAF_PLAYER_FULL "Use the full-speed player profile" OFF)
if(HEAF_PLAYER_FULL)
 set(_installer "${CMAKE_CURRENT_SOURCE_DIR}/../../installer")
 option(HEAF_WORKSHOP_SYNC "Build the optional Workshop exit helper" ON)
 if(HEAF_WORKSHOP_SYNC AND EXISTS "${_installer}/channel.json")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(_sync "${CMAKE_BINARY_DIR}/sync")
    add_custom_command(OUTPUT "${_sync}/sync_pin.h" "${_sync}/HEAF.ExitSync.exe"
        COMMAND "${Python3_EXECUTABLE}" -B "${_installer}/build_sync.py" "${_sync}"
        DEPENDS "${_installer}/ExitSync.cs" "${_installer}/build_sync.py"
                "${_installer}/channel.json" "${_installer}/package.py" VERBATIM)
    target_sources(hoi4_perf_accel PRIVATE "${_sync}/sync_pin.h")
    target_include_directories(hoi4_perf_accel PRIVATE "${_sync}")
    target_compile_definitions(hoi4_perf_accel PRIVATE HEAF_WORKSHOP_SYNC=1)
 endif()
 set(_revision_file "${CMAKE_CURRENT_SOURCE_DIR}/../../installer/revision.txt")
 set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_revision_file}")
 file(READ "${_revision_file}" _revision)
 string(STRIP "${_revision}" _revision)
 string(LENGTH "${_revision}" _digits)
 if(NOT _revision MATCHES "^[1-9][0-9]*$" OR _digits GREATER 8)
  message(FATAL_ERROR "Invalid HEAF revision in installer/revision.txt")
 endif()
 foreach(t hoi4_perf_accel test_hoi4_offline)
  target_compile_definitions(${t} PRIVATE HEAF_PLAYER_REVISION="${_revision}")
  target_compile_options(${t} PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/player_full.h")
 endforeach()
endif()
