; The TopMod27 installer for 64-bit Windows. package.cmake builds it with
;   makensis /DVERSION=<version> /DSOURCE_DIR=<source folder>
;     /DFILES=<files.nsh> /DUNFILES=<unfiles.nsh>
;     /DVCREDIST=<vc_redist.x64.exe> /DOUTFILE=<installer> topmod.nsi
; FILES and UNFILES list the installed program: what to install and what to
; delete again, so that the uninstaller takes away only its own files.
;
; Silent: TopMod27-<version>-setup.exe /S [/ASSOCIATE] [/D=<folder>]
; /ASSOCIATE also opens .obj files with TopMod27; that is off by default.
; Uninstalling silently: "<folder>\Uninstall.exe" /S
;
; A version installed already is removed first, with its own uninstaller.
; The new one goes into its folder, unless /D= or the user chose another,
; and opens .obj files if it did and they still open with it.
;
; Neither changes anything while TopMod27 runs from its folder: the user is
; asked to close it; silently they end with exit code 3 (ERROR_RUNNING).
; The uninstaller gives its exit code only when it runs with _?=<folder>:
; else it starts a copy of itself from the temporary folder and ends at
; once, with 0. Other exit codes: 1 cancelled, 2 the Visual C++ runtime
; could not be installed, 4 (ERROR_OLD_VERSION) the version installed could
; not be removed.

Unicode true
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\TopMod27"
!define SETTINGS_KEY "Software\TopMod27"
!define PROGID "TopMod27.obj"
!define ERROR_RUNNING 3
!define ERROR_OLD_VERSION 4

Name "TopMod27 ${VERSION}"
OutFile "${OUTFILE}"
; Or the folder of the version installed, which .onInit reads: NSIS's own
; InstallDirRegKey reads the 32-bit registry, and the settings are in the
; 64-bit one
InstallDir "$PROGRAMFILES64\TopMod27"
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

; The version installed, which the installer removes first: its folder (or
; ""), its version, and whether it opened .obj files and what did before
Var OldDir
Var OldVersion
Var OldAssociated
Var OldPrevious

; Whether topmod27.exe in the folder on top of the stack is running: Windows
; doesn't let a running program be opened for writing. If it is, asks the
; user to close it. Leaves "" on the stack, or "running" when it still runs;
; silently there is no one to ask.
!macro CloseTopModFunction un
Function ${un}CloseTopMod
  Exch $0
  Push $1
  StrCpy $1 ""
  StrCmp $0 "" done
retry:
  StrCpy $1 ""
  IfFileExists "$0\topmod27.exe" 0 done
  ClearErrors
  FileOpen $1 "$0\topmod27.exe" a
  IfErrors running
  FileClose $1
  StrCpy $1 ""
  Goto done
running:
  StrCpy $1 "running"
  MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "TopMod27 is running ($0\topmod27.exe). Close it, then click Retry." /SD IDCANCEL IDRETRY retry
done:
  StrCpy $0 $1
  Pop $1
  Exch $0
FunctionEnd
!macroend
!insertmacro CloseTopModFunction ""
!insertmacro CloseTopModFunction "un."

; Stops, before anything changes, while TopMod27 runs from the folder
!macro StopIfRunning un folder
  Push "${folder}"
  Call ${un}CloseTopMod
  Exch $0
  ${If} $0 != ""
    Pop $0
    SetErrorLevel ${ERROR_RUNNING}
    Abort
  ${EndIf}
  Pop $0
!macroend

Section "TopMod27" SecProgram
  SectionIn RO
  SetShellVarContext all

  ; Again: it may have been started since .onInit
  !insertmacro StopIfRunning "" $OldDir
  !insertmacro StopIfRunning "" $INSTDIR

  ; The version installed goes first, with its own uninstaller, also when
  ; this one goes into another folder: then no file stays that only that
  ; version had. With _?= the uninstaller runs where it is, so ExecWait
  ; waits for it; it can't delete itself then.
  ${If} $OldDir != ""
    DetailPrint "Removing TopMod27 $OldVersion from $OldDir"
    ClearErrors
    ExecWait '"$OldDir\Uninstall.exe" /S _?=$OldDir' $0
    ${If} ${Errors}
    ${OrIf} $0 <> 0
      MessageBox MB_OK|MB_ICONSTOP "TopMod27 $OldVersion could not be removed from $OldDir (error $0)." /SD IDOK
      SetErrorLevel ${ERROR_OLD_VERSION}
      Abort
    ${EndIf}
    Delete "$OldDir\Uninstall.exe"
    RMDir "$OldDir"
  ${EndIf}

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
    MessageBox MB_OK|MB_ICONEXCLAMATION "The Visual C++ runtime could not be installed (error $0). TopMod27 needs it to start." /SD IDOK
    SetErrorLevel 2
  ${EndIf}

  CreateShortcut "$SMPROGRAMS\TopMod27.lnk" "$INSTDIR\topmod27.exe"

  WriteRegStr HKLM "${SETTINGS_KEY}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "TopMod27"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\topmod27.exe"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "EstimatedSize" $0
SectionEnd

Section /o "Open .obj files with TopMod27" SecAssociate
  WriteRegStr HKLM "Software\Classes\${PROGID}" "" "Wavefront OBJ model"
  WriteRegStr HKLM "Software\Classes\${PROGID}\DefaultIcon" "" '"$INSTDIR\topmod27.exe",0'
  WriteRegStr HKLM "Software\Classes\${PROGID}\shell\open\command" "" '"$INSTDIR\topmod27.exe" "%1"'
  WriteRegStr HKLM "Software\Classes\.obj\OpenWithProgids" "${PROGID}" ""
  ; Remember the program that opened .obj files before, for the uninstaller.
  ; Over a version that opened them, the program it remembered.
  ${If} $OldAssociated = 1
    StrCpy $0 $OldPrevious
  ${Else}
    ReadRegStr $0 HKLM "Software\Classes\.obj" ""
  ${EndIf}
  ${If} $0 != "${PROGID}"
    WriteRegStr HKLM "${SETTINGS_KEY}" "PreviousObjHandler" "$0"
  ${EndIf}
  WriteRegStr HKLM "Software\Classes\.obj" "" "${PROGID}"
  WriteRegDWORD HKLM "${SETTINGS_KEY}" "AssociatedObj" 1
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "TopMod27 needs 64-bit Windows." /SD IDOK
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

  ; The version installed, if its uninstaller is there
  ReadRegStr $OldDir HKLM "${UNINSTALL_KEY}" "InstallLocation"
  ReadRegStr $OldVersion HKLM "${UNINSTALL_KEY}" "DisplayVersion"
  ${If} $OldDir != ""
  ${AndIfNot} ${FileExists} "$OldDir\Uninstall.exe"
    StrCpy $OldDir ""
  ${EndIf}
  ; An update keeps the choice of opening .obj files with TopMod27, as long
  ; as they still open with it: if another program has taken them since,
  ; they stay with that one
  StrCpy $OldAssociated 0
  ${If} $OldDir != ""
    ReadRegDWORD $0 HKLM "${SETTINGS_KEY}" "AssociatedObj"
    ReadRegStr $1 HKLM "Software\Classes\.obj" ""
    ${If} $0 = 1
    ${AndIf} $1 == "${PROGID}"
      StrCpy $OldAssociated 1
      ReadRegStr $OldPrevious HKLM "${SETTINGS_KEY}" "PreviousObjHandler"
    ${EndIf}
  ${EndIf}
  ${If} $OldAssociated = 1
    SectionSetFlags ${SecAssociate} ${SF_SELECTED}
  ${EndIf}
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/ASSOCIATE" $1
  ${IfNot} ${Errors}
    SectionSetFlags ${SecAssociate} ${SF_SELECTED}
  ${EndIf}

  !insertmacro StopIfRunning "" $OldDir
  !insertmacro StopIfRunning "" $INSTDIR
FunctionEnd

Function un.onInit
  SetRegView 64
  !insertmacro StopIfRunning "un." $INSTDIR
FunctionEnd

Section "Uninstall"
  SetShellVarContext all
  !insertmacro StopIfRunning "un." $INSTDIR

  !include "${UNFILES}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  Delete "$SMPROGRAMS\TopMod27.lnk"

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
