# SPDX-License-Identifier: GPL-3.0-or-later
# HybridEngine.cmake - ToneWerk's hybrid engine (a sampled attack into computed modes) with the banks an instrument carries
#
#   tommy_hybrid_engine(BANKS engine/banks/clav.bank ...)     the file's name (clav, splendid, upright, salamander) is the bank
#
# Makes the library `hybrid` and sets TOMMY_RESOURCES: the resource script with the banks, which the plug-in and the tests compile
# (a resource in a static library is lost, without a word from the linker: 2026-12-17).
function(tommy_hybrid_engine)
  cmake_parse_arguments(H "" "" "BANKS" ${ARGN})
  set(dir "${TOMMY_COMMON}/hybrid")
  add_library(hybrid STATIC "${dir}/src/core/params.cpp" "${dir}/src/core/engine.cpp" "${dir}/src/core/hybrid_bank.cpp"
    "${dir}/src/core/hybrid_player.cpp" "${dir}/hybrid_engine.cpp" "${dir}/bank_resource.cpp")
  set(script "")
  set(paths "")
  foreach(bank ${H_BANKS})
    get_filename_component(id "${bank}" NAME_WE)
    get_filename_component(path "${bank}" ABSOLUTE)
    string(TOUPPER "${id}" upper)
    string(APPEND script "${upper} BANK \"${path}\"\n")
    list(APPEND paths "${path}")
  endforeach()
  set(rc "${CMAKE_CURRENT_BINARY_DIR}/banks.rc")
  file(CONFIGURE OUTPUT "${rc}" CONTENT "${script}" @ONLY)
  set_source_files_properties("${rc}" PROPERTIES OBJECT_DEPENDS "${paths}")
  set(TOMMY_RESOURCES "${rc}" PARENT_SCOPE)
  target_include_directories(hybrid PRIVATE "${dir}/src" PUBLIC "${dir}")
  target_compile_definitions(hybrid PRIVATE pmp=pmp_hybrid)
  tommy_engine_options(hybrid)
endfunction()
