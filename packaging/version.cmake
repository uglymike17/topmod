# What TopMod27 calls itself, from the number and what follows it. The build and
# tests/version_test.cmake include this.
#
# topmod_version(<number> <suffix>) sets
#   TOPMOD_VERSION      1.2.0-dev, 1.2.0-beta2, or 1.2.0 if the suffix is empty
#   TOPMOD_README_REF   where Online Help finds the README of this version: at its
#                       tag, or for a version in development, which has no tag yet,
#                       on its branch
# About, the names of the packages, the installer and the volume of the .dmg take
# TOPMOD_VERSION: none of them puts the suffix behind the number itself.
function(topmod_version number suffix)
  if(suffix STREQUAL "")
    set(version "${number}")
  else()
    set(version "${number}-${suffix}")
  endif()
  if(suffix STREQUAL "dev")
    string(REGEX MATCH "^[0-9]+\\.[0-9]+" branch "${number}")
    set(ref "TopMod27-v${branch}")
  else()
    set(ref "v${version}")
  endif()
  set(TOPMOD_VERSION "${version}" PARENT_SCOPE)
  set(TOPMOD_README_REF "${ref}" PARENT_SCOPE)
endfunction()
