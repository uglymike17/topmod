; The TopMod installer for 64-bit Windows. package.cmake builds it with
;   makensis /DVERSION=<version> /DSOURCE_DIR=<source folder>
;     /DFILES=<files.nsh> /DUNFILES=<unfiles.nsh>
;     /DVCREDIST=<vc_redist.x64.exe> /DOUTFILE=<installer> topmod.nsi
; FILES and UNFILES list the installed program: what to install and what to
; delete again, so that the uninstaller takes away only its own files.
;
; Silent: TopMod-<version>-setup.exe /S [/ASSOCIATE] [/D=<folder>]
; /ASSOCIATE also opens .obj files with TopMod; that is off by default.
; Uninstalling silently: "<folder>\Uninstall.exe" /S

Unicode true
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\TopMod"
!define SETTINGS_KEY "Software\TopMod"
!define PROGID "TopMod.obj"

Name "TopMod ${VERSION}"
OutFile "${OUTFILE}"
; Or the folder of the version installed, which .onInit reads: NSIS's own
; InstallDirRegKey reads the 32-bit registry, and the settings are in the
; 64-bit one
InstallDir "$PROGRAMFILES64\TopMod"
RequestExecutionLevel admin
ShowInstDetails show
ShowUninstDetails show

!define MUI_ICON "${SOURCE_DIR}\topmodx\topmod.ico"
!define MUI_UNICON "${SOURCE_DIR}\topmodx\topmod.ico"
!define MUI_ABORTWARNING
!define MUI_COMPONENTSPAGE_NODESC

!insertmacro MUI_PAGE_LICENSE "${SOURCE_DIR}\COPYING"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

Section "TopMod" SecProgram
  SectionIn RO
  SetShellVarContext all

  !include "${FILES}"
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  ; The Visual C++ runtime, for all programs. 1638: a newer one is
  ; installed already; 3010: it is installed, and Windows wants a restart.
  DetailPrint "Installing the Visual C++ runtime"
  InitPluginsDir
  File "/oname=$PLUGINSDIR\vc_redist.x64.exe" "${VCREDIST}"
  ExecWait '"$PLUGINSDIR\vc_redist.x64.exe" /install /quiet /norestart' $0
  Delete "$PLUGINSDIR\vc_redist.x64.exe"
  ${If} $0 = 3010
    SetRebootFlag true
  ${ElseIf} $0 <> 0
  ${AndIf} $0 <> 1638
    MessageBox MB_OK|MB_ICONEXCLAMATION "The Visual C++ runtime could not be installed (error $0). TopMod needs it to start." /SD IDOK
    SetErrorLevel 2
  ${EndIf}

  CreateShortcut "$SMPROGRAMS\TopMod.lnk" "$INSTDIR\TopMod.exe"

  WriteRegStr HKLM "${SETTINGS_KEY}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "TopMod"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\TopMod.exe"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "EstimatedSize" $0
SectionEnd

Section /o "Open .obj files with TopMod" SecAssociate
  WriteRegStr HKLM "Software\Classes\${PROGID}" "" "Wavefront OBJ model"
  WriteRegStr HKLM "Software\Classes\${PROGID}\DefaultIcon" "" '"$INSTDIR\TopMod.exe",0'
  WriteRegStr HKLM "Software\Classes\${PROGID}\shell\open\command" "" '"$INSTDIR\TopMod.exe" "%1"'
  WriteRegStr HKLM "Software\Classes\.obj\OpenWithProgids" "${PROGID}" ""
  ; Remember the program that opened .obj files before, for the uninstaller
  ReadRegStr $0 HKLM "Software\Classes\.obj" ""
  ${If} $0 != "${PROGID}"
    WriteRegStr HKLM "${SETTINGS_KEY}" "PreviousObjHandler" "$0"
  ${EndIf}
  WriteRegStr HKLM "Software\Classes\.obj" "" "${PROGID}"
  WriteRegDWORD HKLM "${SETTINGS_KEY}" "AssociatedObj" 1
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "TopMod needs 64-bit Windows." /SD IDOK
    Abort
  ${EndIf}
  SetRegView 64
  ; A folder given with /D= stays. NSIS takes /D= off $CMDLINE, which is
  ; then shorter than the command line the installer was started with.
  System::Call 'kernel32::GetCommandLineW() w .r0'
  StrLen $0 $0
  StrLen $1 $CMDLINE
  ${If} $0 = $1
    ReadRegStr $0 HKLM "${SETTINGS_KEY}" "InstallDir"
    ${If} $0 != ""
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/ASSOCIATE" $1
  ${IfNot} ${Errors}
    SectionSetFlags ${SecAssociate} ${SF_SELECTED}
  ${EndIf}
FunctionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "Uninstall"
  SetShellVarContext all

  !include "${UNFILES}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  Delete "$SMPROGRAMS\TopMod.lnk"

  ReadRegDWORD $0 HKLM "${SETTINGS_KEY}" "AssociatedObj"
  ${If} $0 = 1
    ReadRegStr $1 HKLM "Software\Classes\.obj" ""
    ${If} $1 == "${PROGID}"
      ReadRegStr $2 HKLM "${SETTINGS_KEY}" "PreviousObjHandler"
      ${If} $2 == ""
        DeleteRegValue HKLM "Software\Classes\.obj" ""
      ${Else}
        WriteRegStr HKLM "Software\Classes\.obj" "" "$2"
      ${EndIf}
    ${EndIf}
    DeleteRegValue HKLM "Software\Classes\.obj\OpenWithProgids" "${PROGID}"
    DeleteRegKey /ifempty HKLM "Software\Classes\.obj\OpenWithProgids"
    DeleteRegKey /ifempty HKLM "Software\Classes\.obj"
    DeleteRegKey HKLM "Software\Classes\${PROGID}"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
  ${EndIf}

  DeleteRegKey HKLM "${UNINSTALL_KEY}"
  DeleteRegKey HKLM "${SETTINGS_KEY}"
SectionEnd
