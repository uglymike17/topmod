cmake_minimum_required(VERSION 3.21)

# On macOS: the oldest that TopMod27 runs on, the oldest that Qt 6.12 supports.
# Before project(), which reads it.
set(CMAKE_OSX_DEPLOYMENT_TARGET "14.4" CACHE STRING "The oldest macOS to build for")

project(TopMod27
  VERSION 1.2.0
  DESCRIPTION "Topological mesh modeler"
  LANGUAGES CXX)

# What follows the number: 1.2.0-dev
set(TOPMOD_VERSION_SUFFIX "dev")
# Online Help opens the README of this version: that of its tag, or for a
# version in development, which has no tag yet, that of its branch
if(TOPMOD_VERSION_SUFFIX STREQUAL "dev")
  set(TOPMOD_README_REF "TopMod27-v${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
else()
  set(TOPMOD_README_REF "v${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

# For debugging: stops at the first bad memory access (GCC, Clang and MSVC)
option(TOPMOD_SANITIZE "Build with AddressSanitizer" OFF)

if(MSVC)
  add_compile_options(/W3 /permissive- /utf-8)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
  add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()
if(WIN32)
  add_compile_definitions(_USE_MATH_DEFINES)
endif()
# Apple keeps OpenGL, which TopMod27 draws with if Metal isn't possible or the user
# asks for it, but calls it deprecated
if(APPLE)
  add_compile_definitions(GL_SILENCE_DEPRECATION)
endif()

if(TOPMOD_SANITIZE)
  if(MSVC)
    add_compile_options(/fsanitize=address)
  else()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

add_subdirectory(topmodx/include)

option(TOPMOD_GUI "Build the program itself. Needs Qt 6." ON)
option(TOPMOD_PYTHON "Build the script editor into the program. Needs Python 3.10 or newer." ON)
if(TOPMOD_GUI AND TOPMOD_PYTHON)
  # Development.Embed: the headers and the library for running Python inside
  # a program. To choose one Python of several, pass -DPython3_ROOT_DIR=<its folder>.
  find_package(Python3 3.10 COMPONENTS Development.Embed)
  if(NOT Python3_Development.Embed_FOUND)
    message(FATAL_ERROR
      "The script editor needs Python 3.10 or newer, with its headers and library, "
      "and none was found.\n"
      "Install it (on Windows from python.org, on Ubuntu with \"apt install python3-dev\"), "
      "or pass -DPython3_ROOT_DIR=<its folder>, "
      "or build without the script editor: -DTOPMOD_PYTHON=OFF")
  endif()
  message(STATUS "Script editor: Python ${Python3_VERSION} from ${Python3_INCLUDE_DIRS}")
endif()
if(TOPMOD_GUI)
  add_subdirectory(topmodx)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

# TopMod27 and four of the test programs take in the language files, and qt_add_translations()
# gives each of them, and two more targets of its own for each, the rule that makes these
# files. In a parallel build with make, one could take in a file that another had only half
# written, and the program then lacks a language. So one target makes them for topmodx and one
# for tests, before all others. Qt from 6.7 makes its targets at the end of this file, so
# this comes after them.
function(topmod_languages_first)
  set(all "")
  get_property(dirs DIRECTORY "${PROJECT_SOURCE_DIR}" PROPERTY SUBDIRECTORIES)
  foreach(dir IN LISTS PROJECT_SOURCE_DIR dirs)
    get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    list(APPEND all ${targets})
  endforeach()
  foreach(program TopMod27 gui_tests remeshing_tests language_tests python_tests)
    set(first gui_tests_lrelease)
    if(program STREQUAL "TopMod27")
      set(first TopMod27_lrelease)
    endif()
    if(NOT TARGET ${program} OR NOT TARGET ${first})
      continue()
    endif()
    set(users ${all})
    list(FILTER users INCLUDE REGEX "^${program}(_lrelease|_.*translations.*)?$")
    list(REMOVE_ITEM users ${first})
    foreach(user IN LISTS users)
      add_dependencies(${user} ${first})
    endforeach()
  endforeach()
endfunction()
if(TOPMOD_GUI)
  cmake_language(DEFER CALL topmod_languages_first)
endif()
