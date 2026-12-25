# Makes the Windows packages from a build: the installer and a zip that
# runs without installing. Run by the "packages" target:
#   cmake --build build/msvc --config Release --target packages
# With BUILD_DIR, CONFIG, SOURCE_DIR, OUT_DIR, NAME (TopMod27-<version>-win64),
# VERSION and VCREDIST set, and MAKENSIS if makensis.exe is somewhere else
# than in NSIS's own folder or on PATH.

foreach(var BUILD_DIR CONFIG SOURCE_DIR OUT_DIR NAME VERSION VCREDIST)
  if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message(FATAL_ERROR "package.cmake: ${var} is not set")
  endif()
endforeach()
if(CONFIG STREQUAL "Debug")
  message(FATAL_ERROR "The packages are made from a Release build: its Visual C++ runtime is the one that can be shipped")
endif()
# Looked for now, not when the build was configured: NSIS may have been
# installed since
if(NOT MAKENSIS OR NOT EXISTS "${MAKENSIS}")
  # -DMAKENSIS= made a cache entry, which find_program would keep
  unset(MAKENSIS CACHE)
  unset(MAKENSIS)
  set(program_files_x86 "ProgramFiles(x86)")
  find_program(MAKENSIS makensis PATHS "$ENV{ProgramFiles}/NSIS" "$ENV{${program_files_x86}}/NSIS")
endif()
if(NOT MAKENSIS OR NOT EXISTS "${MAKENSIS}")
  message(FATAL_ERROR "makensis was not found: install NSIS 3 (https://nsis.sourceforge.io), or pass -DTOPMOD_MAKENSIS=<makensis.exe>")
endif()
if(NOT EXISTS "${VCREDIST}")
  message(FATAL_ERROR "vc_redist.x64.exe was not found at ${VCREDIST}")
endif()

set(stage "${OUT_DIR}/${NAME}")
set(installer "${OUT_DIR}/${NAME}-setup.exe")
set(zip "${OUT_DIR}/${NAME}.zip")
file(REMOVE_RECURSE "${stage}")
file(REMOVE "${installer}" "${zip}")

# The program without the Visual C++ runtime, which the installer installs
# for all programs with vc_redist.x64.exe
execute_process(
  COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --config "${CONFIG}" --prefix "${stage}" --component Unspecified
  COMMAND_ERROR_IS_FATAL ANY)

# What the installer installs, and what its uninstaller deletes again:
# these files, then their folders if they are empty
file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${stage}" "${stage}/*")
list(SORT files)
set(install_lines "")
set(uninstall_lines "")
set(folders "")
set(last_folder "-")
foreach(file IN LISTS files)
  get_filename_component(folder "${file}" DIRECTORY)
  file(TO_NATIVE_PATH "${file}" native)
  file(TO_NATIVE_PATH "${stage}/${file}" source)
  if(NOT folder STREQUAL last_folder)
    file(TO_NATIVE_PATH "${folder}" native_folder)
    if(folder STREQUAL "")
      string(APPEND install_lines "SetOutPath \"$INSTDIR\"\n")
    else()
      string(APPEND install_lines "SetOutPath \"$INSTDIR\\${native_folder}\"\n")
    endif()
    set(last_folder "${folder}")
  endif()
  string(APPEND install_lines "File \"${source}\"\n")
  string(APPEND uninstall_lines "Delete \"$INSTDIR\\${native}\"\n")
  # The folder and the folders it is in
  while(NOT folder STREQUAL "")
    list(APPEND folders "${folder}")
    get_filename_component(folder "${folder}" DIRECTORY)
  endwhile()
endforeach()
# The deepest first: a folder is empty only after the folders in it
list(REMOVE_DUPLICATES folders)
list(SORT folders ORDER DESCENDING)
foreach(folder IN LISTS folders)
  file(TO_NATIVE_PATH "${folder}" native_folder)
  string(APPEND uninstall_lines "RMDir \"$INSTDIR\\${native_folder}\"\n")
endforeach()
file(WRITE "${OUT_DIR}/files.nsh" "${install_lines}")
file(WRITE "${OUT_DIR}/unfiles.nsh" "${uninstall_lines}")

foreach(path SOURCE_DIR OUT_DIR VCREDIST installer)
  file(TO_NATIVE_PATH "${${path}}" native_${path})
endforeach()
execute_process(
  COMMAND "${MAKENSIS}" -V2 -WX
    "-DVERSION=${VERSION}"
    "-DSOURCE_DIR=${native_SOURCE_DIR}"
    "-DFILES=${native_OUT_DIR}\\files.nsh"
    "-DUNFILES=${native_OUT_DIR}\\unfiles.nsh"
    "-DVCREDIST=${native_VCREDIST}"
    "-DOUTFILE=${native_installer}"
    "${SOURCE_DIR}/packaging/windows/topmod.nsi"
  COMMAND_ERROR_IS_FATAL ANY)

# The zip has the runtime next to topmod27.exe, so that it runs anywhere
execute_process(
  COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --config "${CONFIG}" --prefix "${stage}" --component vcruntime
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E tar cf "${zip}" --format=zip "${NAME}"
  WORKING_DIRECTORY "${OUT_DIR}"
  COMMAND_ERROR_IS_FATAL ANY)

foreach(package "${installer}" "${zip}")
  file(SIZE "${package}" size)
  math(EXPR mib "${size} / 1048576")
  message(STATUS "${package}: ${size} bytes (${mib} MiB)")
endforeach()
