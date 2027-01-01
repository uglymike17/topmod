# The version in its three forms: in development, a test version and a stable one.
#   cmake -DSOURCE_DIR=<source folder> -DVERSION=<TOPMOD_VERSION of this build>
#     -DREADME_REF=<its TOPMOD_README_REF> -P version_test.cmake
cmake_minimum_required(VERSION 3.21)
include("${SOURCE_DIR}/packaging/version.cmake")

function(check number suffix version ref)
  topmod_version("${number}" "${suffix}")
  if(NOT TOPMOD_VERSION STREQUAL version OR NOT TOPMOD_README_REF STREQUAL ref)
    message(SEND_ERROR "${number} with \"${suffix}\": ${TOPMOD_VERSION} and ${TOPMOD_README_REF}, not ${version} and ${ref}")
  endif()
endfunction()
check(1.2.0 "dev" 1.2.0-dev TopMod27-v1.2)
check(1.2.0 "beta2" 1.2.0-beta2 v1.2.0-beta2)
check(1.2.0 "" 1.2.0 v1.2.0)
check(1.10.3 "dev" 1.10.3-dev TopMod27-v1.10)

# What this build has
foreach(text VERSION README_REF)
  if(NOT ${text} MATCHES "[0-9a-z]$")
    message(SEND_ERROR "${text} of this build is \"${${text}}\"")
  endif()
endforeach()

# Nothing else puts the suffix behind the number: without one, a "-" would be left
foreach(file CMakeLists.txt topmodx/CMakeLists.txt tests/CMakeLists.txt packaging/windows/package.cmake)
  file(STRINGS "${SOURCE_DIR}/${file}" lines REGEX "-[$]{TOPMOD_VERSION_SUFFIX}")
  if(lines)
    message(SEND_ERROR "${file} has a \"-\" before the suffix: ${lines}")
  endif()
endforeach()
