function(renegade_native_source_index target output)
  get_target_property(units ${target} SOURCES)
  list(FILTER units INCLUDE REGEX "/port/.*\\.cpp$")
  list(REMOVE_DUPLICATES units)
  list(SORT units)
  if(NOT units)
    message(FATAL_ERROR "No native sources for ${target} (input selection LDMWbELvm5awD8)")
  endif()

  foreach(unit IN LISTS units)
    file(RELATIVE_PATH path "${CMAKE_CURRENT_SOURCE_DIR}" "${unit}")
    string(SHA256 key "${path}")
    string(SUBSTRING "${key}" 0 16 name)
    set(header "${output}/inputs/${name}.h")
    list(APPEND headers "${header}")
    list(APPEND paths "${path}")
    set_property(SOURCE "${unit}" APPEND PROPERTY COMPILE_OPTIONS "-include${header}")
    target_link_options(${target} PRIVATE "-Wl,--require-defined=rv_inputs_${name}")
  endforeach()
  # Python preserves the literal backslashes in legacy include aliases.
  add_custom_target(native_source_index
    COMMAND "${Python3_EXECUTABLE}" -B "${RENEGADE_ROOT}/tools/native_source_index.py"
            "${output}/inputs" ${paths}
    BYPRODUCTS ${headers} "${output}/inputs/index.json"
    VERBATIM)
  add_dependencies(${target} native_source_index)
endfunction()
