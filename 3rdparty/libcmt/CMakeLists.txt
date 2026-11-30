add_library(patched-libcmt INTERFACE)

set(MSVC_CRT_SRC_PATH "" CACHE PATH "Path of MSVC6 CRT/SRC")
# Default: the SP3 CRT sources kept outside git (RTM VC98/CRT/SRC with the 16 files of the SP3 CD's
# vc98/crt/src copied over it), see RACERS_ORIGINAL_LIBS_DIR in the top-level CMakeLists.txt.
set(crt_src_path "${MSVC_CRT_SRC_PATH}")
if(NOT crt_src_path)
  set(crt_src_path "${RACERS_ORIGINAL_LIBS_DIR}/vs6sp3-crtsrc")
endif()
# Locate the LIBCMT.LIB picked up from the LIB env var
set(libs "$ENV{LIB}")
if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
  string(REPLACE ":" ";" libs "${libs}")
endif()
find_library(LIBCMT_MSVC6_RTM_LIB NAMES LIBCMT.LIB libcmt.lib HINTS ${libs})

# Copies a CRT object with its static helpers (and optionally SEH scope tables) made external. See coffstatics.c.
enable_language(C)
add_executable(coffstatics coffstatics.c)

# LEGORacers.exe: the original's copies of the startup code and the vector constructor/destructor iterators
# (MSVCRT.LIB's static part) reference static helpers and SEH scope tables. A copy of MSVCRT.LIB with those
# three objects made external lets reccmp name them on our side too. Code and data are unchanged.
add_library(patched-msvcrt INTERFACE)
find_library(MSVCRT_MSVC6_RTM_LIB NAMES MSVCRT.LIB msvcrt.lib HINTS ${libs})
if(EXISTS "${MSVCRT_MSVC6_RTM_LIB}")
  set(PATCHED_MSVCRT "${CMAKE_CURRENT_BINARY_DIR}/LEGORACERS_MSVCRT.lib")
  set(PRUNED_MSVCRT "${CMAKE_CURRENT_BINARY_DIR}/PRUNED_MSVCRT.lib")
  set(MSVCRT_STATICS_DIR "${CMAKE_CURRENT_BINARY_DIR}/statics_msvcrt")
  set(msvcrt_commands)
  set(msvcrt_remove)
  set(msvcrt_objects)
  foreach(member
    "build\\intel\\dll_obj\\crtexew.obj"
    "build\\intel\\dll_obj\\ehvecctr.obj"
    "build\\intel\\dll_obj\\ehvecdtr.obj"
  )
    string(REGEX MATCH "[a-z0-9_]+[.]obj$" name "${member}")
    list(APPEND msvcrt_commands
      COMMAND "${CMAKE_AR}" /nologo "/EXTRACT:${member}" "/OUT:${MSVCRT_STATICS_DIR}/orig_${name}" "${MSVCRT_MSVC6_RTM_LIB}"
      COMMAND coffstatics -scopetables "${MSVCRT_STATICS_DIR}/orig_${name}" "${MSVCRT_STATICS_DIR}/${name}"
    )
    list(APPEND msvcrt_remove "/REMOVE:${member}")
    list(APPEND msvcrt_objects "${MSVCRT_STATICS_DIR}/${name}")
  endforeach()
  add_custom_command(
    OUTPUT "${PATCHED_MSVCRT}"
    BYPRODUCTS "${PRUNED_MSVCRT}"
    DEPENDS coffstatics "${MSVCRT_MSVC6_RTM_LIB}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${PATCHED_MSVCRT}" "${PRUNED_MSVCRT}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MSVCRT_STATICS_DIR}"
    ${msvcrt_commands}
    COMMAND "${CMAKE_COMMAND}" -E copy "${MSVCRT_MSVC6_RTM_LIB}" "${PRUNED_MSVCRT}"
    COMMAND "${CMAKE_AR}" /nologo ${msvcrt_remove} "${PRUNED_MSVCRT}"
    COMMAND "${CMAKE_AR}" /nologo "/OUT:${PATCHED_MSVCRT}" "${PRUNED_MSVCRT}" ${msvcrt_objects}
    VERBATIM
  )
  add_custom_target(legoracers_msvcrt_target DEPENDS "${PATCHED_MSVCRT}")
  add_dependencies(legoracers legoracers_msvcrt_target)
  target_link_options(patched-msvcrt INTERFACE "-NODEFAULTLIB:MSVCRT.LIB")
  target_link_libraries(patched-msvcrt INTERFACE "${PATCHED_MSVCRT}")
endif()

set(patch_libcmd TRUE)
if(NOT EXISTS "${crt_src_path}/calloc.c")
  message(STATUS "Missing path of MSVC6 SP3 CRT sources (MSVC_CRT_SRC_PATH)")
  set(patch_libcmd FALSE)
endif()
if(NOT EXISTS "${LIBCMT_MSVC6_RTM_LIB}")
  message(STATUS "Missing path of MSVC6 RTM LIBCMT library (LIBCMT_MSVC6_RTM_LIB)")
  set(patch_libcmd FALSE)
endif()
if(patch_libcmd)
  enable_language(C)
  set(CMAKE_CXX_FLAGS "/W3 /GX /DWIN32 /D_WINDOWS")
  set(CMAKE_CXX_FLAGS_DEBUG "/Gm /Od /D_DEBUG")
  set(CMAKE_CXX_FLAGS_RELEASE "/O1 /DNDEBUG")
  set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "/O1 /DNDEBUG")
  set(CMAKE_CXX_FLAGS_MINSIZEREL "/Os /DNDEBUG")

  set(CMAKE_C_FLAGS "${CMAKE_CXX_FLAGS}")
  set(CMAKE_C_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
  set(CMAKE_C_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
  set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
  set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS_MINSIZEREL}")

  # Compile our SP3 heap overlay as an OBJECT library so we can patch the
  # resulting .obj files into a copy of RTM's LIBCMT.LIB.
  add_library(goldp_libcmt_objs OBJECT
    "${crt_src_path}/free.c"
    "${crt_src_path}/calloc.c"
    "${crt_src_path}/malloc.c"
    "${crt_src_path}/realloc.c"
    "${crt_src_path}/expand.c"
    "${crt_src_path}/msize.c"
    "${crt_src_path}/sbheap.c"
    "${crt_src_path}/heapinit.c"
    "${crt_src_path}/heapchk.c"
    "${crt_src_path}/heapmin.c"
    "${crt_src_path}/new.cpp"
    "${crt_src_path}/delete.cpp"
  )
  target_include_directories(goldp_libcmt_objs PRIVATE "${crt_src_path}")
  target_compile_definitions(goldp_libcmt_objs PRIVATE WIN32_LEAN_AND_MEAN NOSERVICE)
  target_compile_definitions(goldp_libcmt_objs PRIVATE _MBCS _MB_MAP_DIRECT)
  target_compile_definitions(goldp_libcmt_objs PRIVATE _CRTBLD)
  target_compile_definitions(goldp_libcmt_objs PRIVATE WINHEAP)
  target_compile_options(goldp_libcmt_objs PRIVATE -Zp8 -GFy -GB -Gi- -Zl)
  set_property(TARGET goldp_libcmt_objs PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  # Suppress source-level debug info so the PDB doesn't emit S_GPROC32 entries with C-source
  # names for CRT internals — this would shadow PUBLIC symbol names and break reccmp's symbol
  # resolution for call targets that LR's PDB only knows by linker-decorated name.
  set_property(TARGET goldp_libcmt_objs PROPERTY MSVC_DEBUG_INFORMATION_FORMAT "")

  # CRT objects whose static helper functions the original GolDP contains: copied from RTM's LIBCMT with
  # those helpers made external (coffstatics.c), so they get names in the PDB and reccmp can pair them.
  # Code and data are unchanged.
  set(STATICS_MEMBERS
    "build\\intel\\mt_obj\\trnsctrl.obj"
    "build\\intel\\mt_obj\\qsort.obj"
    "build\\intel\\mt_obj\\frame.obj"
    "build\\intel\\mt_obj\\output.obj"
    "..\\build\\intel\\mt_obj\\cvt.obj"
    "build\\intel\\mt_obj\\crt0dat.obj"
    "build\\intel\\mt_obj\\a_map.obj"
    "build\\intel\\mt_obj\\stdargv.obj"
    "..\\build\\intel\\mt_obj\\ieee87.obj"
    "build\\intel\\mt_obj\\mbctype.obj"
    "build\\intel\\mt_obj\\strtol.obj"
    "build\\intel\\mt_obj\\winsig.obj"
    "build\\intel\\mt_obj\\fflush.obj"
    "build\\intel\\mt_obj\\ehvecdtr.obj"
  )
  set(STATICS_DIR "${CMAKE_CURRENT_BINARY_DIR}/statics")
  set(statics_commands)
  set(statics_remove)
  set(statics_objects)
  foreach(member ${STATICS_MEMBERS})
    string(REGEX MATCH "[a-z0-9_]+[.]obj$" name "${member}")
    list(APPEND statics_commands
      COMMAND "${CMAKE_AR}" /nologo "/EXTRACT:${member}" "/OUT:${STATICS_DIR}/orig_${name}" "${LIBCMT_MSVC6_RTM_LIB}"
      COMMAND coffstatics "${STATICS_DIR}/orig_${name}" "${STATICS_DIR}/${name}"
    )
    list(APPEND statics_remove "/REMOVE:${member}")
    list(APPEND statics_objects "${STATICS_DIR}/${name}")
  endforeach()

  # Build a patched LIBCMT.LIB: copy lib, strip heap .obj members, add ours.
  set(PATCHED_LIBCMT "${CMAKE_CURRENT_BINARY_DIR}/GOLDP_LIBCMT.lib")
  set(PRUNED_LIBCMT "${CMAKE_CURRENT_BINARY_DIR}/PRUNED_LIBCMT.lib")

  add_custom_command(
    OUTPUT "${PATCHED_LIBCMT}"
    BYPRODUCTS "${PRUNED_LIBCMT}"
    DEPENDS goldp_libcmt_objs coffstatics "${LIBCMT_MSVC6_RTM_LIB}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${PATCHED_LIBCMT}" "${PRUNED_LIBCMT}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${STATICS_DIR}"
    ${statics_commands}
    COMMAND "${CMAKE_COMMAND}" -E copy "${LIBCMT_MSVC6_RTM_LIB}" "${PRUNED_LIBCMT}"
    COMMAND "${CMAKE_AR}" /nologo
      /REMOVE:build\\intel\\mt_obj\\free.obj
      /REMOVE:build\\intel\\mt_obj\\calloc.obj
      /REMOVE:build\\intel\\mt_obj\\malloc.obj
      /REMOVE:build\\intel\\mt_obj\\realloc.obj
      /REMOVE:build\\intel\\mt_obj\\expand.obj
      /REMOVE:build\\intel\\mt_obj\\msize.obj
      /REMOVE:build\\intel\\mt_obj\\sbheap.obj
      /REMOVE:build\\intel\\mt_obj\\heapinit.obj
      /REMOVE:build\\intel\\mt_obj\\heapchk.obj
      /REMOVE:build\\intel\\mt_obj\\heapmin.obj
      /REMOVE:build\\intel\\mt_obj\\new.obj
      /REMOVE:build\\intel\\mt_obj\\delete.obj
      ${statics_remove}
      "${PRUNED_LIBCMT}"
    COMMAND "${CMAKE_AR}" /nologo /NODEFAULTLIB:LIBCMT.LIB "/OUT:${PATCHED_LIBCMT}" "${PRUNED_LIBCMT}" $<TARGET_OBJECTS:goldp_libcmt_objs> ${statics_objects}
    COMMAND_EXPAND_LISTS
    VERBATIM
  )
  add_custom_target(goldp_libcmt_target DEPENDS "${PATCHED_LIBCMT}")
  add_dependencies(goldp goldp_libcmt_target)

  message(STATUS "Original LIBCMT.LIB: ${LIBCMT_MSVC6_RTM_LIB}")
  message(STATUS "Patched LIBCMT.LIB: ${PATCHED_LIBCMT}")

  # Tell the linker to use our patched LIBCMT instead of RTM's. It goes in as a library, not a link option,
  # so it stays behind the import libraries (ddraw.lib) with every generator: NMake puts link options before
  # the libraries, Ninja after them, and the import thunks only land where the original has them when the
  # import libraries come first.
  target_link_options(patched-libcmt INTERFACE "-NODEFAULTLIB:LIBCMT.LIB")
  target_link_libraries(patched-libcmt INTERFACE "${PATCHED_LIBCMT}")
else()
  message(STATUS "CRT will not be 100% matching")
endif()
