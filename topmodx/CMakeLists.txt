# The user interface. Everything but main.cc is an object library, so that the
# program and its tests share it.

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets Xml LinguistTools)
# The OpenGL targets found in include/ are only visible there. On Linux, Qt
# happens to find OpenGL again here, but not on Windows.
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)
qt_standard_project_setup()

# Not with AUTOUIC: the tests need to find these headers too
qt_wrap_ui(ui_headers shortcutdialog.ui)
# Not with AUTORCC: in an object library, Visual Studio then compiles the file
# into a folder per configuration, and the program and tests don't find it.
qt_add_resources(resource_sources application.qrc)

qt_add_library(topmodgui OBJECT
  ${ui_headers}
  ${resource_sources}
  BasicsMode.cc BasicsMode.hh
  CalculatedPicking.cc CalculatedPicking.hh
  ColorDialog.hh
  ColorMode.cc ColorMode.hh
  CommandCompleter.cc CommandCompleter.hh
  ConicalMode.cc ConicalMode.hh
  DLFLLighting.cc DLFLLighting.hh
  DLFLLocator.cc DLFLLocator.hh
  DLFLRenderer.cc DLFLRenderer.hh
  DLFLSelection.cc DLFLSelection.hh
  DLFLUndo.cc
  ExperimentalModes.cc ExperimentalModes.hh
  ExtrusionsMode.cc ExtrusionsMode.hh
  DrawingData.hh
  DrawingShapes.hh
  FaceTriangles.cc FaceTriangles.hh
  FixedDrawing.cc FixedDrawing.hh
  GLWidget.cc GLWidget.hh
  GeneratorOptions.cc GeneratorOptions.hh GeneratorTexts.cc
  GeometryRenderer.cc GeometryRenderer.hh
  HighgenusMode.cc HighgenusMode.hh
  MainWindow.cc MainWindow.hh
  MainWindowCallbacks.cc
  MainWindowRemeshingCallbacks.cc
  ModelReading.hh
  PythonHighlighter.cc PythonHighlighter.hh
  RemeshingMode.cc RemeshingMode.hh
  ShaderDrawing.cc ShaderDrawing.hh
  TMPatch.hh
  TMPatchFace.cc TMPatchFace.hh
  TMPatchObject.cc TMPatchObject.hh
  Texture.cc Texture.hh
  PicturePlaces.hh
  TexturingMode.cc TexturingMode.hh
  TopMod.cc TopMod.hh
  TopModPreferences.cc TopModPreferences.hh
  ViewDrawing.hh
  ViewSurface.hh
  editor.cc editor.hh
  include/Camera3.cc include/Camera3.hh
  qshortcutdialog.cc qshortcutdialog.hh
  qshortcutmanager.cc qshortcutmanager.hh)

target_include_directories(topmodgui PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR} include/Graphics include/Light)
target_link_libraries(topmodgui PUBLIC dlflaux meshio shapes OpenGL::GL OpenGL::GLU
  Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets Qt6::Xml Threads::Threads)

# QCOMPLETER: the command line that pops up in the main window
target_compile_definitions(topmodgui PUBLIC QCOMPLETER
  VER="${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}" README_REF="${TOPMOD_README_REF}")
if(UNIX AND NOT APPLE)
  target_compile_definitions(topmodgui PUBLIC LINUX)
endif()

# The view draws through Qt's QRhi: with Metal, as usual on macOS, and elsewhere as a
# trial, with --qrhi: with Direct3D 11 or OpenGL. Without it, macOS has OpenGL too. It needs QRhiWidget, which is new in Qt 6.7, the private headers of Qt Gui, and
# Qt Shader Tools: only its program qsb, which compiles the shaders while building.
set(TOPMOD_QRHI "AUTO" CACHE STRING "Build the drawing with QRhi: ON, OFF, or AUTO if Qt has what it needs")
set_property(CACHE TOPMOD_QRHI PROPERTY STRINGS AUTO ON OFF)
set(topmod_qrhi OFF)
if(TOPMOD_QRHI AND Qt6_VERSION VERSION_GREATER_EQUAL 6.7)
  find_package(Qt6 QUIET OPTIONAL_COMPONENTS ShaderTools GuiPrivate)
  if(Qt6ShaderTools_FOUND AND TARGET Qt6::GuiPrivate)
    set(topmod_qrhi ON)
  endif()
endif()
if(topmod_qrhi)
  target_sources(topmodgui PRIVATE RhiDrawing.cc RhiDrawing.hh RhiSurface.cc RhiSurface.hh)
  target_link_libraries(topmodgui PRIVATE Qt6::GuiPrivate)
  target_compile_definitions(topmodgui PUBLIC TOPMOD_QRHI)
  # The first GLSL version that has all of them is 330. PRECOMPILE: Direct3D gets
  # compiled shaders, as the packages have no Direct3D shader compiler.
  qt_add_shaders(topmodgui rhi_shaders PRECOMPILE GLSL "330" HLSL "50" MSL "12"
    PREFIX "" FILES
      shaders/faces.vert shaders/faces.frag shaders/lines.vert shaders/lines.frag
      shaders/dots.vert shaders/patches.vert shaders/overlay.vert shaders/overlay.frag)
  # With a texture. Lines and points have their own colors then.
  qt_add_shaders(topmodgui rhi_textured_shaders PRECOMPILE GLSL "330" HLSL "50" MSL "12"
    PREFIX "" DEFINES TEXTURED FILES
      shaders/faces.vert shaders/faces.frag shaders/lines.vert shaders/lines.frag shaders/dots.vert
    OUTPUTS shaders/faces_textured.vert.qsb shaders/faces_textured.frag.qsb
      shaders/lines_textured.vert.qsb shaders/lines_textured.frag.qsb shaders/dots_textured.vert.qsb)
  qt_add_shaders(topmodgui rhi_patch_shaders PRECOMPILE GLSL "330" HLSL "50" MSL "12"
    PREFIX "" DEFINES PATCHES FILES shaders/lines.vert shaders/dots.vert
    OUTPUTS shaders/lines_patches.vert.qsb shaders/dots_patches.vert.qsb)
elseif(TOPMOD_QRHI STREQUAL "ON")
  message(FATAL_ERROR "TOPMOD_QRHI needs Qt 6.7 or newer with Qt Shader Tools; this is Qt ${Qt6_VERSION}")
endif()
message(STATUS "Drawing with QRhi (Metal on macOS, and --qrhi elsewhere): ${topmod_qrhi}")
set(topmod_qrhi ${topmod_qrhi} PARENT_SCOPE) # for the tests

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

qt_add_executable(TopMod27 WIN32 MACOSX_BUNDLE main.cc)
target_link_libraries(TopMod27 PRIVATE topmodgui)
# The program is topmod27.exe on Windows and bin/topmod27 on Linux; on macOS
# TopMod27.app, whose program has the same name
if(NOT APPLE)
  set_target_properties(TopMod27 PROPERTIES OUTPUT_NAME topmod27)
endif()
if(WIN32)
  target_sources(TopMod27 PRIVATE topmod.rc)
endif()

# TopMod27.app: its Info.plist, with the project's version and the oldest
# macOS it is built for, and its icon
if(APPLE)
  if(CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS QT_SUPPORTED_MIN_MACOS_VERSION)
    message(FATAL_ERROR "CMAKE_OSX_DEPLOYMENT_TARGET is ${CMAKE_OSX_DEPLOYMENT_TARGET}, "
      "but Qt ${Qt6_VERSION} needs macOS ${QT_SUPPORTED_MIN_MACOS_VERSION} or newer")
  endif()
  set(TOPMOD_BUNDLE_ID "io.github.uglymike17.topmod27")
  configure_file(Info.plist.in Info.plist @ONLY)
  target_sources(TopMod27 PRIVATE topmod.icns)
  set_source_files_properties(topmod.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  set_target_properties(TopMod27 PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
endif()

# The languages of the menu Help > Language, besides English. topmod_en.ts holds no translations.
qt_add_translations(TopMod27 TS_FILES lang/topmod_de.ts lang/topmod_es.ts lang/topmod_fr.ts
  lang/topmod_hi.ts lang/topmod_it.ts RESOURCE_PREFIX "/lang")

# Put the Qt DLLs next to topmod27.exe, so that it starts from the build folder
if(WIN32 AND TARGET Qt6::windeployqt)
  add_custom_command(TARGET TopMod27 POST_BUILD
    COMMAND Qt6::windeployqt --no-translations "$<TARGET_FILE:TopMod27>"
    COMMENT "Copying the Qt libraries"
    VERBATIM)
endif()
# And the Python DLL. Python then finds its own library through the registry.
if(WIN32 AND TOPMOD_PYTHON AND Python3_RUNTIME_LIBRARY)
  add_custom_command(TARGET TopMod27 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${Python3_RUNTIME_LIBRARY}" "$<TARGET_FILE_DIR:TopMod27>"
    COMMENT "Copying the Python library"
    VERBATIM)
endif()

# The scripts of the Generators menu, so that it works from the build folder
if(TOPMOD_PYTHON)
  file(GLOB generators CONFIGURE_DEPENDS scripts/generators/*.py)
  if(APPLE)
    set(generators_dir "$<TARGET_BUNDLE_CONTENT_DIR:TopMod27>/Resources/scripts/generators")
  else()
    set(generators_dir "$<TARGET_FILE_DIR:TopMod27>/scripts/generators")
  endif()
  add_custom_target(generators ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${generators_dir}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${generators} "${generators_dir}"
    COMMENT "Copying the generators"
    VERBATIM)
  add_dependencies(generators TopMod27)
endif()

# The copyright notices of the third-party code in the Qt libraries and
# plugins that are installed (licenses/Qt/third-party.txt), from the SBOM
# of this Qt, at the end of installing into <root>. Needs Qt 6.8 or newer
# from The Qt Company, which installs its SBOM, and a Python interpreter.
function(topmod_install_qt_notices root licences)
  if(NOT EXISTS "${QT6_INSTALL_PREFIX}/sbom")
    message(WARNING "${QT6_INSTALL_PREFIX} has no SBOM: installing leaves out the notices of the third-party code in Qt")
    return()
  endif()
  find_package(Python3 COMPONENTS Interpreter)
  if(NOT Python3_Interpreter_FOUND)
    message(WARNING "No Python interpreter was found: installing leaves out the notices of the third-party code in Qt")
    return()
  endif()
  install(CODE "
    execute_process(
      COMMAND \"${Python3_EXECUTABLE}\" -I \"${PROJECT_SOURCE_DIR}/packaging/qt-notices.py\"
        \"${QT6_INSTALL_PREFIX}\" \"${root}\" \"${PROJECT_SOURCE_DIR}/packaging/licenses/Qt\"
        \"${root}/${licences}/third-party.txt\"
      COMMAND_ERROR_IS_FATAL ANY)
    ")
endfunction()

# The interpreter of the Python that TopMod27 is built with, which copies
# that Python into a package (packaging/unix/bundle-python.py): <its
# prefix>/bin/python3.X, as build-python.sh installs it. Sets
# python_program and python_library_dir.
function(topmod_bundled_python)
  list(GET Python3_LIBRARIES 0 python_library)
  get_filename_component(library_dir "${python_library}" DIRECTORY)
  get_filename_component(program "${library_dir}/../bin/python${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}" ABSOLUTE)
  if(NOT EXISTS "${program}")
    message(FATAL_ERROR "TOPMOD_BUNDLE_PYTHON: ${program}, the interpreter of the Python in ${library_dir}, is not there")
  endif()
  set(python_program "${program}" PARENT_SCOPE)
  set(python_library_dir "${library_dir}" PARENT_SCOPE)
endfunction()

# Installing. On Windows everything goes in one folder, topmod27.exe at its top:
# "cmake --install build/msvc --config Release --prefix <folder>". On Linux
# into a prefix, as /usr: "cmake --install build/linux --prefix <prefix>".
if(WIN32)
  install(TARGETS TopMod27 RUNTIME DESTINATION .)

  # The Qt libraries and plugins that the program needs, found by windeployqt
  # in the installed program. The Visual C++ runtime is not Qt's to install,
  # and the Direct3D shader compilers are not needed for OpenGL.
  if(TARGET Qt6::windeployqt)
    install(CODE "
      execute_process(
        COMMAND \"$<TARGET_FILE:Qt6::windeployqt>\" --no-translations --no-compiler-runtime
          --no-system-d3d-compiler --no-system-dxc-compiler
          \"\${CMAKE_INSTALL_PREFIX}/$<TARGET_FILE_NAME:TopMod27>\"
        OUTPUT_QUIET
        COMMAND_ERROR_IS_FATAL ANY)
      ")
  else()
    message(WARNING "windeployqt was not found: installing leaves out the Qt libraries")
  endif()

  # Python's embeddable package from python.org, the same version as the
  # build. With it next to topmod27.exe, the program runs no other Python.
  option(TOPMOD_BUNDLE_PYTHON "Install python.org's embeddable Python with the program" ON)
  if(TOPMOD_PYTHON AND TOPMOD_BUNDLE_PYTHON)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
      message(FATAL_ERROR "Only the 64-bit embeddable Python is installed: -DTOPMOD_BUNDLE_PYTHON=OFF")
    endif()
    set(embed_name "python-${Python3_VERSION}-embed-amd64.zip")
    file(STRINGS ${PROJECT_SOURCE_DIR}/packaging/python-embed.sha256 embed_line REGEX "^[0-9a-f]+ +${embed_name}$")
    string(REGEX MATCH "^[0-9a-f]+" embed_sha256 "${embed_line}")
    if(NOT embed_sha256)
      message(WARNING "packaging/python-embed.sha256 has no checksum for ${embed_name}: "
        "installing will fail. To install without it: -DTOPMOD_BUNDLE_PYTHON=OFF")
    endif()
    install(CODE "
      set(PYTHON_VERSION \"${Python3_VERSION}\")
      set(PYTHON_SHA256 \"${embed_sha256}\")
      set(PYTHON_CACHE \"${CMAKE_BINARY_DIR}/python-embed\")
      include(\"${PROJECT_SOURCE_DIR}/packaging/install-python.cmake\")
      ")
  elseif(TOPMOD_PYTHON AND Python3_RUNTIME_LIBRARY)
    # Only the library: Python must then be installed as well
    install(FILES "${Python3_RUNTIME_LIBRARY}" DESTINATION .)
    get_filename_component(python_dir "${Python3_RUNTIME_LIBRARY}" DIRECTORY)
    install(FILES "${python_dir}/LICENSE.txt" DESTINATION licenses/Python OPTIONAL)
  endif()

  install(DIRECTORY objs/ DESTINATION objs FILES_MATCHING PATTERN "*.obj")
  install(DIRECTORY scripts/ DESTINATION scripts FILES_MATCHING PATTERN "*.py")
  install(FILES include/pydlfl/CommandReference.html DESTINATION doc)
  install(FILES ${PROJECT_SOURCE_DIR}/COPYING DESTINATION .)
  install(DIRECTORY ${PROJECT_SOURCE_DIR}/packaging/licenses/Qt/ DESTINATION licenses/Qt)
  topmod_install_qt_notices("\${CMAKE_INSTALL_PREFIX}" licenses/Qt)

  # The Visual C++ runtime next to topmod27.exe, as a component of its own: the
  # zip has it, the installer runs vc_redist.x64.exe instead
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
  set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT vcruntime)
  set(CMAKE_INSTALL_UCRT_LIBRARIES OFF)
  include(InstallRequiredSystemLibraries)

  # The installer and the zip, from a Release build:
  # cmake --build build/msvc --config Release --target packages
  # makensis is looked for when the packages are made; this only overrides that
  set(TOPMOD_MAKENSIS "" CACHE FILEPATH "NSIS's makensis.exe, which makes the installer")
  set(package_name "TopMod27-${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}-win64")
  add_custom_target(packages
    COMMAND ${CMAKE_COMMAND}
      -DBUILD_DIR=${CMAKE_BINARY_DIR}
      -DCONFIG=$<CONFIG>
      -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
      -DOUT_DIR=${CMAKE_BINARY_DIR}/packages
      -DNAME=${package_name}
      -DVERSION=${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}
      "-DMAKENSIS=${TOPMOD_MAKENSIS}"
      "-DVCREDIST=${MSVC_REDIST_DIR}/vc_redist.x64.exe"
      -P ${PROJECT_SOURCE_DIR}/packaging/windows/package.cmake
    COMMENT "Making the installer and the zip"
    USES_TERMINAL
    VERBATIM)
  add_dependencies(packages TopMod27)
elseif(APPLE)
  # TopMod27.app, with everything in it: "cmake --install build/macos --prefix
  # <folder>" makes <folder>/TopMod27.app. Its models, scripts, reference page
  # and licences are in Contents/Resources.
  install(TARGETS TopMod27 BUNDLE DESTINATION .)
  set(app "\${CMAKE_INSTALL_PREFIX}/TopMod27.app")
  set(resources TopMod27.app/Contents/Resources)

  # Qt's frameworks and plugins, which macdeployqt finds in the app, and
  # the other libraries it needs that macOS doesn't have, as Python's.
  # They are signed when the .dmg is made (packaging/macos/make-dmg.sh).
  if(TARGET Qt6::macdeployqt)
    install(CODE "
      execute_process(
        COMMAND \"$<TARGET_FILE:Qt6::macdeployqt>\" \"${app}\" -always-overwrite
        COMMAND_ERROR_IS_FATAL ANY)
      ")
  else()
    message(WARNING "macdeployqt was not found: installing leaves out the Qt libraries")
  endif()

  # As in the AppImage: the Python that TopMod27 was built with, which it then
  # runs and no other (see PyDLFL::start). Its library in Resources, its
  # extension modules in Frameworks/python, where macOS wants code (in a
  # folder without a dot in its name, which codesign would take for a
  # bundle).
  option(TOPMOD_BUNDLE_PYTHON "Install the Python that the program is built with into TopMod27.app" OFF)
  if(TOPMOD_PYTHON AND TOPMOD_BUNDLE_PYTHON)
    topmod_bundled_python()
    install(CODE "
      execute_process(
        COMMAND \"${python_program}\" -I \"${PROJECT_SOURCE_DIR}/packaging/unix/bundle-python.py\"
          \"${app}/Contents/Resources\"
          \"${app}/Contents/Frameworks/python/lib-dynload\"
          \"${app}/Contents/Resources/licenses/Python\"
        COMMAND_ERROR_IS_FATAL ANY)
      ")
  endif()

  install(DIRECTORY objs/ DESTINATION ${resources}/objs FILES_MATCHING PATTERN "*.obj")
  install(DIRECTORY scripts/ DESTINATION ${resources}/scripts FILES_MATCHING PATTERN "*.py")
  install(FILES include/pydlfl/CommandReference.html DESTINATION ${resources}/doc)
  install(FILES ${PROJECT_SOURCE_DIR}/COPYING DESTINATION ${resources})
  install(DIRECTORY ${PROJECT_SOURCE_DIR}/packaging/licenses/Qt/ DESTINATION ${resources}/licenses/Qt)
  topmod_install_qt_notices("${app}/Contents" Resources/licenses/Qt)

  # The .dmg, from a Release build with TOPMOD_BUNDLE_PYTHON, signed ad hoc:
  # cmake --build build/macos --target packages
  add_custom_target(packages
    COMMAND ${PROJECT_SOURCE_DIR}/packaging/macos/make-dmg.sh
      ${CMAKE_BINARY_DIR} ${CMAKE_BINARY_DIR}/packages TopMod27-${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}-macos-arm64
      "TopMod27 ${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}"
    COMMENT "Making the .dmg"
    USES_TERMINAL
    VERBATIM)
  add_dependencies(packages TopMod27)
elseif(UNIX AND NOT APPLE)
  include(GNUInstallDirs)
  install(TARGETS TopMod27 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(DIRECTORY objs/ DESTINATION ${CMAKE_INSTALL_DATADIR}/topmod27/objs FILES_MATCHING PATTERN "*.obj")
  install(DIRECTORY scripts/ DESTINATION ${CMAKE_INSTALL_DATADIR}/topmod27/scripts FILES_MATCHING PATTERN "*.py")
  install(FILES include/pydlfl/CommandReference.html ${PROJECT_SOURCE_DIR}/COPYING DESTINATION ${CMAKE_INSTALL_DOCDIR})
  install(DIRECTORY ${PROJECT_SOURCE_DIR}/packaging/licenses/Qt/ DESTINATION ${CMAKE_INSTALL_DOCDIR}/licenses/Qt)
  install(FILES ${PROJECT_SOURCE_DIR}/packaging/linux/topmod27.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES images/topmod.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME topmod27.png)

  # For the AppImage: the Python that TopMod27 was built with goes into the
  # prefix too, and TopMod27 then runs it and no other (see PyDLFL::start).
  # Its interpreter does the copying: <its prefix>/bin/python3.X.
  option(TOPMOD_BUNDLE_PYTHON "Install the Python that the program is built with into its prefix (for the AppImage)" OFF)
  set(python_library_dir "")
  if(TOPMOD_PYTHON AND TOPMOD_BUNDLE_PYTHON)
    topmod_bundled_python()
    set(prefix "\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}")
    install(CODE "
      execute_process(
        COMMAND \"${python_program}\" -I \"${PROJECT_SOURCE_DIR}/packaging/unix/bundle-python.py\"
          \"${prefix}/lib\"
          \"${prefix}/lib/python${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}/lib-dynload\"
          \"${prefix}/${CMAKE_INSTALL_DOCDIR}/licenses/Python\"
        COMMAND_ERROR_IS_FATAL ANY)
      ")
  endif()

  # The AppImage, from a Release build with TOPMOD_BUNDLE_PYTHON:
  # cmake --build build/linux --target packages
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$" AND TARGET Qt6::qmake)
    add_custom_target(packages
      COMMAND ${PROJECT_SOURCE_DIR}/packaging/linux/make-appimage.sh
        ${CMAKE_BINARY_DIR} ${CMAKE_BINARY_DIR}/packages TopMod27-${PROJECT_VERSION}-${TOPMOD_VERSION_SUFFIX}-x86_64
        $<TARGET_FILE:Qt6::qmake> "${python_library_dir}"
      COMMENT "Making the AppImage"
      USES_TERMINAL
      VERBATIM)
    add_dependencies(packages TopMod27)
  endif()
endif()
