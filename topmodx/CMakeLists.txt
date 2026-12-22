# The user interface. Everything but main.cc is an object library, so that the
# program and its tests share it.

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets OpenGLWidgets Xml LinguistTools)
# The OpenGL targets found in include/ are only visible there. On Linux, Qt
# happens to find OpenGL again here, but not on Windows.
find_package(OpenGL REQUIRED)
qt_standard_project_setup()

# Not with AUTOUIC: the tests need to find these headers too
qt_wrap_ui(ui_headers shortcutdialog.ui stylesheeteditor.ui)
# Not with AUTORCC: in an object library, Visual Studio then compiles the file
# into a folder per configuration, and the program and tests don't find it.
qt_add_resources(resource_sources application.qrc)

qt_add_library(topmodgui OBJECT
  ${ui_headers}
  ${resource_sources}
  BasicsMode.cc BasicsMode.hh
  ColorDialog.hh
  CommandCompleter.cc CommandCompleter.hh
  ConicalMode.cc ConicalMode.hh
  DLFLLighting.cc DLFLLighting.hh
  DLFLLocator.cc DLFLLocator.hh
  DLFLRenderer.cc DLFLRenderer.hh
  DLFLSelection.cc DLFLSelection.hh
  DLFLUndo.cc
  ExperimentalModes.cc ExperimentalModes.hh
  ExtrusionsMode.cc ExtrusionsMode.hh
  GLWidget.cc GLWidget.hh
  GeometryRenderer.cc GeometryRenderer.hh
  HighgenusMode.cc HighgenusMode.hh
  MainWindow.cc MainWindow.hh
  MainWindowCallbacks.cc
  MainWindowRemeshingCallbacks.cc
  PythonHighlighter.cc PythonHighlighter.hh
  RemeshingMode.cc RemeshingMode.hh
  TMPatch.hh
  TMPatchFace.cc TMPatchFace.hh
  TMPatchObject.cc TMPatchObject.hh
  TexturingMode.cc TexturingMode.hh
  TopMod.cc TopMod.hh
  TopModPreferences.cc TopModPreferences.hh
  editor.cc editor.hh
  include/Camera3.cc include/Camera3.hh
  qshortcutdialog.cc qshortcutdialog.hh
  qshortcutmanager.cc qshortcutmanager.hh
  stylesheeteditor.cc stylesheeteditor.hh)

target_include_directories(topmodgui PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR} include/Graphics include/Light)
target_link_libraries(topmodgui PUBLIC dlflaux OpenGL::GL OpenGL::GLU
  Qt6::Widgets Qt6::OpenGLWidgets Qt6::Xml)

# QCOMPLETER: the command line that pops up in the main window
target_compile_definitions(topmodgui PUBLIC QCOMPLETER VER="${PROJECT_VERSION}-alpha")
if(UNIX AND NOT APPLE)
  target_compile_definitions(topmodgui PUBLIC LINUX)
endif()

# The script editor, and the dlfl module that its scripts import
if(TOPMOD_PYTHON)
  target_sources(topmodgui PRIVATE
    DLFLScriptEditor.cc DLFLScriptEditor.hh
    include/pydlfl/DLFLModule.cc include/pydlfl/DLFLModule.hh
    include/pydlfl/PythonInclude.hh)
  target_include_directories(topmodgui PUBLIC include/pydlfl)
  target_link_libraries(topmodgui PUBLIC Python3::Python)
  target_compile_definitions(topmodgui PUBLIC WITH_PYTHON)
endif()

qt_add_executable(TopMod WIN32 MACOSX_BUNDLE main.cc)
target_link_libraries(TopMod PRIVATE topmodgui)
if(WIN32)
  target_sources(TopMod PRIVATE topmod.rc)
endif()

# Only French has been translated. The other .ts files hold no translations yet.
qt_add_translations(TopMod TS_FILES lang/topmod_fr.ts RESOURCE_PREFIX "/lang")

# Put the Qt DLLs next to TopMod.exe, so that it starts from the build folder
if(WIN32 AND TARGET Qt6::windeployqt)
  add_custom_command(TARGET TopMod POST_BUILD
    COMMAND Qt6::windeployqt --no-translations "$<TARGET_FILE:TopMod>"
    COMMENT "Copying the Qt libraries"
    VERBATIM)
endif()
# And the Python DLL. Python then finds its own library through the registry.
if(WIN32 AND TOPMOD_PYTHON AND Python3_RUNTIME_LIBRARY)
  add_custom_command(TARGET TopMod POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${Python3_RUNTIME_LIBRARY}" "$<TARGET_FILE_DIR:TopMod>"
    COMMENT "Copying the Python library"
    VERBATIM)
endif()
