add_executable(core_tests core_tests.cc)
target_link_libraries(core_tests PRIVATE dlflaux)

set(models "${PROJECT_SOURCE_DIR}/topmodx/objs")

# One CTest entry per test, so a crash in one operation is reported by name and
# doesn't hide the others. The list is read from the source, to keep one copy.
file(STRINGS core_tests.cc lines REGEX "^  (TEST|OP)\\(")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS core_tests.cc)
foreach(line IN LISTS lines)
  string(REGEX REPLACE "^  (TEST|OP)\\(([A-Za-z0-9_]+).*" "\\2" name "${line}")
  add_test(NAME core.${name} COMMAND core_tests ${name} "${models}")
  set_tests_properties(core.${name} PROPERTIES TIMEOUT 300)
endforeach()
