# fable2 - ReXGlue Recompiled Project
#
# SDK boilerplate lives in generated/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(fable2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Codegen needs the disc (game/default.xex). A tree without it (generated/ copied from a checkout that has it, e.g. a
# Linux build) builds that code as it is: generated/rexglue.cmake (rewritten by every codegen run) is included with
# its codegen step turned into a stamp and without its depfile (written with the other checkout's paths).
# FABLE2_CODEGEN=ON or OFF forces either; AUTO picks ON when game/default.xex exists or nothing was generated.
set(FABLE2_CODEGEN "AUTO" CACHE STRING "Run codegen in the build: ON, OFF or AUTO (when game/default.xex exists)")
set_property(CACHE FABLE2_CODEGEN PROPERTY STRINGS AUTO ON OFF)
set(_fable2_codegen ${FABLE2_CODEGEN})
if(_fable2_codegen STREQUAL "AUTO")
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/game/default.xex" OR EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/game/DEFAULT.XEX"
     OR NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/generated/default/sources.cmake")
    set(_fable2_codegen ON)
  else()
    set(_fable2_codegen OFF)
  endif()
endif()
if(_fable2_codegen)
  include(generated/rexglue.cmake)
else()
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/generated/rexglue.cmake" _fable2_rexglue)
  set(_fable2_codegen_command
    "COMMAND $<TARGET_FILE:rex::rexglue> codegen \${CMAKE_CURRENT_SOURCE_DIR}/fable2_manifest.toml")
  set(_fable2_codegen_depfile "DEPFILE \"\${CMAKE_CURRENT_SOURCE_DIR}/generated/default/codegen.d\"")
  string(FIND "${_fable2_rexglue}" "${_fable2_codegen_command}" _fable2_at_command)
  string(FIND "${_fable2_rexglue}" "${_fable2_codegen_depfile}" _fable2_at_depfile)
  if(_fable2_at_command EQUAL -1 OR _fable2_at_depfile EQUAL -1)
    message(FATAL_ERROR "generated/rexglue.cmake: its codegen step is not the expected one; regenerate on the disc's checkout")
  endif()
  string(REPLACE "${_fable2_codegen_command}"
    "COMMAND \${CMAKE_COMMAND} -E touch \"\${CMAKE_CURRENT_SOURCE_DIR}/generated/default/codegen.build.stamp\""
    _fable2_rexglue "${_fable2_rexglue}")
  string(REPLACE "${_fable2_codegen_depfile}" "" _fable2_rexglue "${_fable2_rexglue}")
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/rexglue_without_codegen.cmake" "${_fable2_rexglue}")
  message(STATUS "Codegen skipped (FABLE2_CODEGEN=${FABLE2_CODEGEN}): the generated code is built as it is")
  include("${CMAKE_CURRENT_BINARY_DIR}/rexglue_without_codegen.cmake")
endif()

# Sources
set(FABLE2_SOURCES
    src/main.cpp
    src/any360_graphics.cpp
    src/any360_system.cpp
    src/xdk_natives.cpp
    src/engine_natives.cpp
    src/hdr_histogram.cpp
    src/id_search.cpp
    src/glyph_prompts.cpp
    src/frame_waits.cpp
    src/thread_snapshot.cpp
    src/present_interval.cpp
    src/d3d_cases.cpp
    src/input_stats.cpp
    src/glyph_discovery.cpp
)

if(WIN32)
    add_executable(fable2 WIN32 ${FABLE2_SOURCES})
else()
    add_executable(fable2 ${FABLE2_SOURCES})
endif()

rexglue_setup_target(fable2)

# Any360 (github.com/GaetanVigner/Any360): its layers built from its checkout with this toolchain; the GPU goes
# through them with --any360_gpu=true (src/any360_graphics.cpp), the system calls with --any360_sys_groups=...
# (src/any360_system.cpp).
set(FABLE2_ANY360_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Any360" CACHE PATH "Any360 checkout")
add_subdirectory("${FABLE2_ANY360_DIR}/layer/sys" any360 EXCLUDE_FROM_ALL)
target_link_libraries(fable2 PRIVATE any360_host_rexglue)
# The C runtime functions Any360 has natives for, memcpy 82CA2C60 among them (Any360 0.1.914 on), bound at build
# time. Fable II has no fibers, so no any360_bind_xapi_fibers.
any360_bind_xdk_crt(fable2 "${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
any360_d3d_layout(fable2 fable2 "${CMAKE_CURRENT_SOURCE_DIR}/generated/default")

# -DFABLE2_ASAN=ON: AddressSanitizer over Any360's layers and this glue (not the recompiled title), to catch heap
# corruption where it happens.
option(FABLE2_ASAN "AddressSanitizer over Any360 and the glue" OFF)
if(FABLE2_ASAN)
  foreach(_asan_target fable2 any360_gfx any360_gfx_vulkan any360_host_rexglue any360_sys any360_sys_ppc any360_xenos_shader)
    if(TARGET ${_asan_target})
      target_compile_options(${_asan_target} PRIVATE -fsanitize=address)
      # Mixed with uninstrumented objects (the title, the runtime): no STL container annotations.
      target_compile_definitions(${_asan_target} PRIVATE _DISABLE_STL_ANNOTATION _DISABLE_STRING_ANNOTATION _DISABLE_VECTOR_ANNOTATION)
    endif()
  endforeach()
  # ASan's runtime defines the global operator new / delete: Any360's allocation counter leaves its own out.
  target_compile_definitions(any360_alloc_meter PRIVATE ANY360_ALLOC_METER_NO_OPERATORS)
  target_link_options(fable2 PRIVATE -fsanitize=address)
endif()

# Line tables for Any360's code and a PDB for the executable (the recompiled title's line tables come from
# REXGLUE_RECOMP_DEBUG_INFO): profiles (any360_gpu_profile) symbolized with llvm-symbolizer.
foreach(_any360_target any360_gfx any360_gfx_vulkan any360_host_rexglue any360_sys any360_xenos_shader)
  if(TARGET ${_any360_target})
    # CodeView and the PDB are the Windows (COFF) link's; line tables everywhere.
    target_compile_options(${_any360_target} PRIVATE -gline-tables-only $<$<PLATFORM_ID:Windows>:-gcodeview>)
  endif()
endforeach()
if(WIN32)
  target_link_options(fable2 PRIVATE "-Wl,/DEBUG")
endif()

# The runtime next to the executable (its RUNPATH is $ORIGIN); build.ps1 does it on Windows.
if(NOT WIN32)
  foreach(_rex_lib rex::runtime rex::gpu-xenos)
    if(TARGET ${_rex_lib})
      add_custom_command(TARGET fable2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${_rex_lib}> $<TARGET_FILE_DIR:fable2>
        VERBATIM)
    endif()
  endforeach()
endif()

# Writes the decrypted, decompressed guest image of default.xex (the input of tools/find-missing-functions.py and of
# Any360's analysis tools): cmake --build <dir> --target fable2_dump_image
add_executable(fable2_dump_image EXCLUDE_FROM_ALL tools/dump_image/main.cpp)
target_link_libraries(fable2_dump_image PRIVATE rex::runtime)
if(WIN32)
  add_custom_command(TARGET fable2_dump_image POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:rex::runtime>" "$<TARGET_FILE_DIR:fable2_dump_image>"
      VERBATIM)
endif()
