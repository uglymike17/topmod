cmake_minimum_required(VERSION 3.21)

project(TopMod
  VERSION 1.0.0
  DESCRIPTION "Topological mesh modeler"
  LANGUAGES CXX)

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
if(TOPMOD_GUI)
  add_subdirectory(topmodx)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
