add_executable(core_tests core_tests.cc)
target_link_libraries(core_tests PRIVATE dlflaux meshio shapes)
target_compile_definitions(core_tests PRIVATE TOPMOD_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")

set(models "${PROJECT_SOURCE_DIR}/topmodx/objs")

# One CTest entry per test, so a crash in one operation is reported by name and
# doesn't hide the others. The list is read from the source, to keep one copy.
file(STRINGS core_tests.cc lines REGEX "^  (TEST|OP|FACE_OP)\\(")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS core_tests.cc)
foreach(line IN LISTS lines)
  string(REGEX REPLACE "^  (TEST|OP|FACE_OP)\\(([A-Za-z0-9_]+).*" "\\2" name "${line}")
  add_test(NAME core.${name} COMMAND core_tests ${name} "${models}")
  set_tests_properties(core.${name} PROPERTIES TIMEOUT 300)
endforeach()

# The version with and without what follows the number
add_test(NAME version COMMAND ${CMAKE_COMMAND} "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
  "-DVERSION=${TOPMOD_VERSION}" "-DREADME_REF=${TOPMOD_README_REF}" -P "${CMAKE_CURRENT_SOURCE_DIR}/version_test.cmake")

# Models with open edges, one CTest entry per operation
add_executable(open_edges_tests open_edges_tests.cc)
target_link_libraries(open_edges_tests PRIVATE dlflaux meshio)
file(STRINGS open_edges_tests.cc lines REGEX "^  OP\\(")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS open_edges_tests.cc)
set(names corners walks)
foreach(line IN LISTS lines)
  string(REGEX REPLACE "^  OP\\(([A-Za-z0-9]+).*" "\\1" name "${line}")
  list(APPEND names ${name})
endforeach()
foreach(name IN LISTS names)
  add_test(NAME open.${name} COMMAND open_edges_tests ${name})
  set_tests_properties(open.${name} PROPERTIES TIMEOUT 300)
endforeach()

if(TOPMOD_GUI)
  find_package(Qt6 REQUIRED COMPONENTS Test)
  add_executable(gui_tests gui_tests.cc)
  set_target_properties(gui_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(gui_tests PRIVATE topmodgui Qt6::Test)
  target_compile_definitions(gui_tests PRIVATE TOPMOD_MODELS="${models}")
  set(lang "${PROJECT_SOURCE_DIR}/topmodx/lang")
  set(languages "${lang}/topmod_de.ts" "${lang}/topmod_es.ts" "${lang}/topmod_fr.ts"
    "${lang}/topmod_hi.ts" "${lang}/topmod_it.ts")
  qt_add_translations(gui_tests TS_FILES ${languages}
    RESOURCE_PREFIX "/lang" LUPDATE_TARGET gui_tests_lupdate LRELEASE_TARGET gui_tests_lrelease)
  add_test(NAME gui COMMAND gui_tests)
  # The same on a display that is scaled to 150%
  add_test(NAME gui.scaled COMMAND gui_tests)
  # The same with --old-drawing
  add_test(NAME gui.old COMMAND gui_tests)
  # Without the core profile that the new drawing needs, TopMod27 uses the old one
  # and must get a kind of OpenGL that has what that needs: see drawing_choice.hh
  set(nocore_tests gui.nocore)
  add_test(NAME gui.nocore COMMAND gui_tests choosesTheDrawing makesTheTextureOnce)
  set_tests_properties(gui.nocore PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_DRAWING=nocore")
  # The same on a computer that really has no core profile. Mesa plays that if it is
  # told so; its old version for Windows, which GitHub's tests use, is one.
  if(UNIX AND NOT APPLE)
    list(APPEND nocore_tests gui.mesa21)
    add_test(NAME gui.mesa21 COMMAND gui_tests choosesTheDrawing makesTheTextureOnce)
    set_tests_properties(gui.mesa21 PROPERTIES
      ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_DRAWING=mesa21;MESA_GL_VERSION_OVERRIDE=2.1")
  endif()
  # What --help says. On Windows it is a message box unless Qt is told otherwise.
  add_test(NAME program.help COMMAND TopMod27 --help)
  set_tests_properties(program.help PROPERTIES PASS_REGULAR_EXPRESSION "--old-drawing"
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_COMMAND_LINE_PARSER_NO_GUI_MESSAGE_BOXES=1" TIMEOUT 60)
  # An option that it doesn't know. With --help it ends by itself; gui.light starts it.
  add_test(NAME program.option COMMAND TopMod27 --qhri --help)
  set_tests_properties(program.option PROPERTIES PASS_REGULAR_EXPRESSION "doesn't know the option --qhri"
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_COMMAND_LINE_PARSER_NO_GUI_MESSAGE_BOXES=1" TIMEOUT 60)
  # Options that contradict each other
  add_test(NAME program.contradiction COMMAND TopMod27 --qrhi --opengl --help)
  set_tests_properties(program.contradiction PROPERTIES PASS_REGULAR_EXPRESSION "contradict each other: --opengl, --qrhi. TopMod27 uses --opengl"
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_COMMAND_LINE_PARSER_NO_GUI_MESSAGE_BOXES=1" TIMEOUT 60)
  # Qt and the graphics driver keep memory until the end; that isn't our leak.
  # Without a console, Qt on Windows sends the test results to the debugger
  # only, and CTest would show nothing when a test fails.
  set_tests_properties(gui PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1")
  set_tests_properties(gui.scaled PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;QT_SCALE_FACTOR=1.5")
  set_tests_properties(gui.old PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_DRAWING=old")
  set_tests_properties(gui gui.scaled gui.old ${nocore_tests} PROPERTIES TIMEOUT 300 RUN_SERIAL ON)

  # Every tool, each on its own row. A row that hangs stops it after a minute.
  add_executable(gui_tools gui_tools.cc)
  set_target_properties(gui_tools PROPERTIES AUTOMOC ON)
  target_link_libraries(gui_tools PRIVATE topmodgui Qt6::Test)
  target_compile_definitions(gui_tools PRIVATE TOPMOD_MODELS="${models}")
  add_test(NAME gui.tools COMMAND gui_tools)
  set_tests_properties(gui.tools PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1"
    TIMEOUT 1200 RUN_SERIAL ON)

  # Light and dark. Its pictures of the windows are kept to look at.
  add_executable(mode_tests mode_tests.cc)
  set_target_properties(mode_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(mode_tests PRIVATE topmodgui Qt6::Test)
  add_test(NAME gui.mode COMMAND mode_tests)
  set_tests_properties(gui.mode PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_PICTURES=${CMAKE_BINARY_DIR}/pictures"
    TIMEOUT 600 RUN_SERIAL ON)

  # The light that the program starts with, and that Preferences saves
  add_executable(light_tests light_tests.cc)
  set_target_properties(light_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(light_tests PRIVATE topmodgui Qt6::Test)
  target_compile_definitions(light_tests PRIVATE TOPMOD_MODELS="${models}")
  add_test(NAME gui.light COMMAND light_tests)
  set_tests_properties(gui.light PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1"
    TIMEOUT 900 RUN_SERIAL ON)

  # What draws the model, by the options and by what the computer can
  add_executable(start_tests start_tests.cc)
  set_target_properties(start_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(start_tests PRIVATE topmodgui Qt6::Test)
  add_test(NAME gui.start COMMAND start_tests)
  set_tests_properties(gui.start PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1"
    TIMEOUT 600 RUN_SERIAL ON)

  # The Remeshing menu: its names, what its entries make, and the keys of the old names
  add_executable(remeshing_tests remeshing_tests.cc)
  set_target_properties(remeshing_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(remeshing_tests PRIVATE topmodgui Qt6::Test)
  target_compile_definitions(remeshing_tests PRIVATE TOPMOD_MODELS="${models}"
    TOPMOD_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
  qt_add_translations(remeshing_tests TS_FILES "${PROJECT_SOURCE_DIR}/topmodx/lang/topmod_fr.ts"
    RESOURCE_PREFIX "/lang" LUPDATE_TARGET remeshing_tests_lupdate LRELEASE_TARGET remeshing_tests_lrelease)
  add_test(NAME gui.remeshing COMMAND remeshing_tests)

  # The languages: the Preferences, and what is kept for the next start
  add_executable(language_tests language_tests.cc)
  set_target_properties(language_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(language_tests PRIVATE topmodgui Qt6::Test)
  target_compile_definitions(language_tests PRIVATE TOPMOD_LANG="${lang}"
    TOPMOD_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
  qt_add_translations(language_tests TS_FILES ${languages}
    RESOURCE_PREFIX "/lang" LUPDATE_TARGET language_tests_lupdate LRELEASE_TARGET language_tests_lrelease)
  add_test(NAME gui.languages COMMAND language_tests preferences preferencesInAWideFont preferencesOnASmallScreen
    isKept keysAreKept oldKeys oldKeyOfAddHole namesInTheView quickCommand quickCommandRuns everyText)
  set_tests_properties(gui.languages PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_PICTURES=${CMAKE_BINARY_DIR}/pictures"
    TIMEOUT 900 RUN_SERIAL ON)
  set_tests_properties(gui.remeshing PROPERTIES
    ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1"
    TIMEOUT 1200 RUN_SERIAL ON)

  # Compares two ways of drawing and picking, also on a display that is scaled
  # to 150%, and measures how long drawing takes. Pictures that differ are kept.
  add_executable(drawing_tests drawing_tests.cc)
  set_target_properties(drawing_tests PROPERTIES AUTOMOC ON)
  target_link_libraries(drawing_tests PRIVATE topmodgui Qt6::Test)
  if(WIN32)
    target_link_libraries(drawing_tests PRIVATE psapi) # the memory in undoTimes
  endif()
  target_compile_definitions(drawing_tests PRIVATE TOPMOD_MODELS="${models}"
    TOPMOD_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
  set(drawing_env "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_PICTURES=${CMAKE_BINARY_DIR}/pictures")
  set(sending_tests drawsFacesOfFewCorners showsPictures pictureBorders pictureSizes shapes sendsOnce sendsChanges sendsAgainInAnotherWindow)
  add_test(NAME drawing COMMAND drawing_tests comparison draws ${sending_tests})
  add_test(NAME drawing.scaled COMMAND drawing_tests draws ${sending_tests})
  # With one sample for each pixel, lines and points are made in another way. Then
  # each pixel that is a tie shows, so old and new aren't compared there.
  add_test(NAME drawing.onesample COMMAND drawing_tests showsPictures pictureBorders pictureSizes shapes sendsOnce sendsAgainInAnotherWindow)
  set(picking_tests splitsFaces splitsFacesWithHoles splitsFacesOfInsertEdge splitsBadFaces matrices findsFacesOfFewCorners findsNothingWithoutAPlace clicksInNotches picksAxes)
  add_test(NAME picking COMMAND drawing_tests ${picking_tests})
  add_test(NAME picking.scaled COMMAND drawing_tests ${picking_tests})
  # In parts, which run beside each other. Each part of picks, clicks and drags is
  # one of the 6 models: as one test, picking.scaled took 12 of its 15 minutes on macOS.
  set(picking_parts)
  foreach(part RANGE 1 6)
    set(part_env "${drawing_env};TOPMOD_PICKING_PART=${part}/6")
    add_test(NAME picking.finds${part} COMMAND drawing_tests finds)
    add_test(NAME picking.model${part} COMMAND drawing_tests picks clicks drags)
    add_test(NAME picking.scaled.model${part} COMMAND drawing_tests picks clicks drags)
    set_tests_properties(picking.finds${part} picking.model${part} PROPERTIES ENVIRONMENT "${part_env}" TIMEOUT 900)
    set_tests_properties(picking.scaled.model${part} PROPERTIES
      ENVIRONMENT "${part_env};QT_SCALE_FACTOR=1.5" TIMEOUT 900)
    list(APPEND picking_parts picking.finds${part} picking.model${part} picking.scaled.model${part})
  endforeach()
  add_test(NAME drawing.times COMMAND drawing_tests times pickTimes undoTimes)
  set_tests_properties(drawing picking drawing.times PROPERTIES ENVIRONMENT "${drawing_env}" TIMEOUT 900)
  set_tests_properties(drawing.scaled picking.scaled PROPERTIES
    ENVIRONMENT "${drawing_env};QT_SCALE_FACTOR=1.5" TIMEOUT 900)
  set_tests_properties(drawing.onesample PROPERTIES
    ENVIRONMENT "${drawing_env};TOPMOD_SAMPLES=0" TIMEOUT 900)
  # With the memory check on GitHub these take 9 minutes, and 15 at 150%
  set_tests_properties(drawing drawing.scaled PROPERTIES TIMEOUT 2700)
  # Alone, or the others would slow it down
  set_tests_properties(drawing.times PROPERTIES RUN_SERIAL ON)

  # The tests with the new drawing
  set(new_tests gui gui.scaled gui.tools gui.mode gui.light gui.start gui.remeshing gui.languages)
  set(window_tests gui gui.scaled gui.tools gui.mode gui.light gui.start gui.remeshing gui.languages
    gui.old ${nocore_tests} program.help program.option program.contradiction drawing drawing.scaled drawing.onesample picking picking.scaled ${picking_parts} drawing.times)

  # QRhi, the usual drawing on macOS: compares its pictures with those of OpenGL, and
  # measures all three. The tools are for the mouse on a view that isn't OpenGL's.
  if(topmod_qrhi)
    find_package(Qt6 QUIET OPTIONAL_COMPONENTS GuiPrivate) # a package of its own since Qt 6.10
    add_executable(rhi_tests rhi_tests.cc)
    set_target_properties(rhi_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(rhi_tests PRIVATE topmodgui Qt6::GuiPrivate Qt6::Test)
    target_compile_definitions(rhi_tests PRIVATE TOPMOD_MODELS="${models}"
      TOPMOD_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data")
    set(rhi_pictures shaders saysWhatIsUsed withoutTexture draws patchChanges showsPictures pictureBorders pictureSizes calculatesSmallerSizes smallerSizes textureChanges hugePicture fewCorners selectionChanges smallAxes overlays painted sizes overlayInEveryPicture picks
      startsAsTheProgram tellsMissingLines)
    add_test(NAME qrhi COMMAND rhi_tests ${rhi_pictures})
    add_test(NAME qrhi.scaled COMMAND rhi_tests ${rhi_pictures})
    set_tests_properties(qrhi PROPERTIES ENVIRONMENT "${drawing_env}" TIMEOUT 3600)
    set_tests_properties(qrhi.scaled PROPERTIES ENVIRONMENT "${drawing_env};QT_SCALE_FACTOR=1.5" TIMEOUT 3600)
    # Each renderer with each choice of the Display menu
    add_test(NAME qrhi.menu COMMAND rhi_tests displayMenu)
    add_test(NAME qrhi.menu.scaled COMMAND rhi_tests displayMenu)
    set_tests_properties(qrhi.menu PROPERTIES ENVIRONMENT "${drawing_env}" TIMEOUT 1800)
    set_tests_properties(qrhi.menu.scaled PROPERTIES ENVIRONMENT "${drawing_env};QT_SCALE_FACTOR=1.5" TIMEOUT 1800)
    # That what Apple's software OpenGL leaves out is told from what QRhi leaves out: with a
    # single sample in each pixel, as the pictures are compared there
    add_test(NAME qrhi.missing COMMAND rhi_tests tellsWhatIsMissing)
    set_tests_properties(qrhi.missing PROPERTIES ENVIRONMENT "${drawing_env};TOPMOD_SAMPLES=0" TIMEOUT 1800)
    if(NOT APPLE) # it calculates the same everywhere, and GitHub's Mac is slow
      add_test(NAME qrhi.missing.scaled COMMAND rhi_tests tellsWhatIsMissing)
      set_tests_properties(qrhi.missing.scaled PROPERTIES ENVIRONMENT "${drawing_env};TOPMOD_SAMPLES=0;QT_SCALE_FACTOR=1.5" TIMEOUT 1800)
      list(APPEND window_tests qrhi.missing.scaled)
      list(APPEND new_tests qrhi.missing.scaled)
    endif()
    # By itself: if Qt crashes without a graphics API, the pictures are still compared
    add_test(NAME qrhi.nographics COMMAND rhi_tests noGraphics)
    set_tests_properties(qrhi.nographics PROPERTIES ENVIRONMENT "${drawing_env}" TIMEOUT 300)
    add_test(NAME qrhi.nographics.languages COMMAND language_tests qrhiFailure)
    set_tests_properties(qrhi.nographics.languages PROPERTIES ENVIRONMENT "${drawing_env}" TIMEOUT 300)
    # The edges with the four samples of the program, where draws() has to do with one
    add_test(NAME qrhi.edges COMMAND rhi_tests edgesInTotal)
    add_test(NAME qrhi.edges.scaled COMMAND rhi_tests edgesInTotal)
    set_tests_properties(qrhi.edges PROPERTIES ENVIRONMENT "${drawing_env};TOPMOD_SAMPLES=4" TIMEOUT 300)
    set_tests_properties(qrhi.edges.scaled PROPERTIES ENVIRONMENT "${drawing_env};TOPMOD_SAMPLES=4;QT_SCALE_FACTOR=1.5" TIMEOUT 300)
    list(APPEND window_tests qrhi qrhi.scaled qrhi.menu qrhi.menu.scaled qrhi.missing qrhi.nographics qrhi.nographics.languages qrhi.edges qrhi.edges.scaled)
    list(APPEND new_tests qrhi qrhi.scaled qrhi.menu qrhi.menu.scaled qrhi.missing qrhi.nographics qrhi.nographics.languages qrhi.edges qrhi.edges.scaled)
    foreach(drawing old new qrhi)
      add_test(NAME qrhi.times.${drawing} COMMAND rhi_tests times)
      set_tests_properties(qrhi.times.${drawing} PROPERTIES
        ENVIRONMENT "${drawing_env};TOPMOD_DRAWING=${drawing}" TIMEOUT 600 RUN_SERIAL ON)
      list(APPEND window_tests qrhi.times.${drawing})
    endforeach()
    list(APPEND new_tests qrhi.times.new)
    add_test(NAME qrhi.tools COMMAND gui_tools)
    set_tests_properties(qrhi.tools PROPERTIES
      ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_DRAWING=qrhi"
      TIMEOUT 1800 RUN_SERIAL ON)
    list(APPEND window_tests qrhi.tools)
  endif()

  # The script editor and the dlfl module
  if(TOPMOD_PYTHON)
    add_executable(python_tests python_tests.cc)
    set_target_properties(python_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(python_tests PRIVATE topmodgui Qt6::Test)
    target_compile_definitions(python_tests PRIVATE TOPMOD_MODELS="${models}"
      TOPMOD_SCRIPTS="${PROJECT_SOURCE_DIR}/topmodx/scripts"
      TOPMOD_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data"
      TOPMOD_PACKAGE_CHECK="${PROJECT_SOURCE_DIR}/tests/package/check.py"
      TOPMOD_REFERENCE="${PROJECT_SOURCE_DIR}/topmodx/include/pydlfl/CommandReference.html")
    qt_add_translations(python_tests TS_FILES ${languages}
      RESOURCE_PREFIX "/lang" LUPDATE_TARGET python_tests_lupdate LRELEASE_TARGET python_tests_lrelease)
    add_test(NAME python COMMAND python_tests)
    set_tests_properties(python PROPERTIES
      ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1"
      TIMEOUT 1200 RUN_SERIAL ON)
    list(APPEND window_tests python)
    list(APPEND new_tests python)
    # The first eighth of the tests that run the generators goes with the other
    # script tests. The rest don't need the focus, so they run beside each other.
    set_property(TEST python APPEND PROPERTY ENVIRONMENT "TOPMOD_GENERATOR_PART=1/8")
    foreach(part RANGE 2 8)
      add_test(NAME python.generators${part} COMMAND python_tests generators generatorValues)
      set_tests_properties(python.generators${part} PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;QT_FORCE_STDERR_LOGGING=1;TOPMOD_GENERATOR_PART=${part}/8"
        TIMEOUT 600)
      list(APPEND window_tests python.generators${part})
      list(APPEND new_tests python.generators${part})
    endforeach()
  endif()

  # Qt Test stops a function whose rows take more than 5 minutes together,
  # which a slow computer needs with the memory check: leave it to TIMEOUT
  set_property(TEST ${window_tests} APPEND PROPERTY ENVIRONMENT "QTEST_FUNCTION_TIMEOUT=3600000")

  if(WIN32)
    # The new drawing needs a core profile, which Mesa's old version for Windows has
    # only when it is told so
    set_property(TEST ${new_tests} APPEND PROPERTY ENVIRONMENT "MESA_GL_VERSION_OVERRIDE=3.3")
    # The Qt DLLs are next to topmod27.exe, and Qt6Test.dll is in the Qt folder
    set_property(TEST ${window_tests} APPEND PROPERTY ENVIRONMENT_MODIFICATION
      "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Test>")
    # Python finds its library next to its DLL
    if(TOPMOD_PYTHON)
      foreach(dir IN LISTS Python3_RUNTIME_LIBRARY_DIRS)
        set_property(TEST ${window_tests} APPEND PROPERTY ENVIRONMENT_MODIFICATION
          "PATH=path_list_prepend:${dir}")
      endforeach()
    endif()
  endif()

  # On GitHub's macOS runners each row takes about a second, 10 to 20 times
  # as long as elsewhere: gui.tools took 541 seconds of its 600.
  if(APPLE)
    set_tests_properties(gui gui.scaled gui.old PROPERTIES TIMEOUT 900)
    set_tests_properties(gui.tools PROPERTIES TIMEOUT 1800)
    if(topmod_qrhi)
      set_tests_properties(qrhi.tools PROPERTIES TIMEOUT 2700)
    endif()
  endif()
endif()
