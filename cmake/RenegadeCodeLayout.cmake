# Where the code lies and what the compiler knows about it. Used by the console
# target and by the host engine, so that a variant can be proven on the host.
# With every setting at its default the compiled functions are those of an
# ordinary build.
#
# RENEGADE_VITA_HOT_ORDER        Place the functions that run each frame next to
#                                each other (cmake/hot_functions.ld, written by
#                                tools/hot_function_order.py). Only addresses
#                                change.
# RENEGADE_VITA_VECT_VERY_CHEAP  -fvect-cost-model=very-cheap for WW3D, WWPhys
#                                and WWMath: vectorise only loops that need no
#                                run-time checks, peeling or scalar tail.
# RENEGADE_VITA_PGO              generate: count how often each branch runs and
#                                write the counts at the end of a pilot run.
#                                use: compile the per-frame folders with the
#                                counts in RENEGADE_VITA_PGO_PROFILE
#                                (tools/compiler_profile.py).
option(RENEGADE_VITA_HOT_ORDER
  "Place the per-frame functions next to each other" ON)
option(RENEGADE_VITA_VECT_VERY_CHEAP
  "Limit the loop vectoriser in WW3D, WWPhys and WWMath (hardware A/B)" OFF)
set(RENEGADE_VITA_PGO "" CACHE STRING
  "Profile guided build of the per-frame folders: empty, generate or use")
if(NOT RENEGADE_VITA_PGO MATCHES "^(generate|use)?$")
  message(FATAL_ERROR "RENEGADE_VITA_PGO must be empty, generate or use")
endif()
get_filename_component(rv_layout_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(RENEGADE_VITA_PGO_PROFILE "${rv_layout_root}/port/profile/frames.prof"
  CACHE FILEPATH "Stored branch counts for RENEGADE_VITA_PGO=use")

function(renegade_code_layout rv_target rv_root)
  get_target_property(rv_sources ${rv_target} SOURCES)
  if(RENEGADE_VITA_HOT_ORDER AND CMAKE_CROSSCOMPILING)
    execute_process(COMMAND "${CMAKE_LINKER}" --help
      OUTPUT_VARIABLE rv_linker_help ERROR_QUIET)
    if(rv_linker_help MATCHES "--section-ordering-file")
      set(rv_order "${rv_root}/cmake/hot_functions.ld")
      target_link_options(${rv_target} PRIVATE "-Wl,--section-ordering-file=${rv_order}")
      set_property(TARGET ${rv_target} APPEND PROPERTY LINK_DEPENDS "${rv_order}")
      message(STATUS "Per-frame functions ordered by ${rv_order}")
    else()
      message(STATUS "The linker has no --section-ordering-file; functions keep their usual order")
    endif()
  endif()

  if(RENEGADE_VITA_VECT_VERY_CHEAP)
    set(rv_files ${rv_sources})
    list(FILTER rv_files INCLUDE REGEX "/staging/(ww3d2|wwmath|wwphys)/")
    set_property(SOURCE ${rv_files} APPEND PROPERTY COMPILE_OPTIONS
      -fvect-cost-model=very-cheap)
    list(LENGTH rv_files rv_count)
    message(STATUS "Very cheap vectoriser cost model: ${rv_count} units")
  endif()

  if(RENEGADE_VITA_PGO STREQUAL "generate")
    set(rv_files ${rv_sources})
    list(FILTER rv_files INCLUDE REGEX
      "/staging/(ww3d2|wwmath|wwphys|combat|wwlib)/.*\\.(cpp|CPP)$|/port/renderer/vita/.*\\.cpp$")
    # Branch counts only. The value and call target counters need functions
    # that the toolchain's libgcov.a does not contain.
    set_property(SOURCE ${rv_files} APPEND PROPERTY COMPILE_OPTIONS
      -fprofile-generate -fno-profile-values -fprofile-update=single
      -fprofile-info-section=renegade_profile_info)
    target_compile_definitions(${rv_target} PRIVATE RENEGADE_COMPILER_PROFILE=1)
    target_sources(${rv_target} PRIVATE "${rv_root}/port/developer/compiler_profile.cpp")
    set_property(TARGET ${rv_target} APPEND PROPERTY LINK_LIBRARIES gcov)
    list(LENGTH rv_files rv_count)
    message(STATUS "Counting branches in ${rv_count} units")
  elseif(RENEGADE_VITA_PGO STREQUAL "use")
    # The compiler looks for the counts under the full object name. CMake names
    # objects of sources outside the project folder by their full path.
    set(rv_objects "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${rv_target}.dir")
    if(NOT rv_root STREQUAL CMAKE_CURRENT_SOURCE_DIR)
      string(APPEND rv_objects "${rv_root}")
    endif()
    # Another set of counts gets another folder, so neither ninja nor ccache
    # can keep an object made with the old one.
    file(SHA256 "${RENEGADE_VITA_PGO_PROFILE}" rv_id)
    string(SUBSTRING "${rv_id}" 0 12 rv_id)
    set(rv_used "${CMAKE_CURRENT_BINARY_DIR}/profile-${rv_id}")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    execute_process(
      COMMAND "${Python3_EXECUTABLE}" "${rv_root}/tools/compiler_profile.py" use
        --root "${rv_root}" --objects "${rv_objects}" --output "${rv_used}"
        --compiler "${CMAKE_CXX_COMPILER_VERSION}" "${RENEGADE_VITA_PGO_PROFILE}"
      OUTPUT_VARIABLE rv_names ERROR_VARIABLE rv_note RESULT_VARIABLE rv_status
      OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_STRIP_TRAILING_WHITESPACE)
    if(NOT rv_status EQUAL 0)
      message(FATAL_ERROR "${rv_note}")
    endif()
    string(REPLACE "\n" ";" rv_names "${rv_names}")
    # Functions that never ran keep their usual optimisation (partial training):
    # a short run does not see every weapon or vehicle.
    # The counts also switch on loop unrolling, peeling and tail duplication.
    # Measured on the console code of the per-frame functions, those make the
    # code that runs 21 % larger; without them it gets 6 to 9 % smaller.
    foreach(rv_name IN LISTS rv_names)
      set_property(SOURCE "${rv_root}/${rv_name}" APPEND PROPERTY COMPILE_OPTIONS
        "-fprofile-use=${rv_used}" -fprofile-partial-training -fprofile-correction
        -fno-unroll-loops -fno-peel-loops -fno-tracer
        -Wno-coverage-mismatch -Wno-missing-profile)
    endforeach()
    message(STATUS "Profile ${rv_id}: ${rv_note}")
  endif()
endfunction()
