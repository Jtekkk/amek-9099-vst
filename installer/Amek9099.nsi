; NSIS installer for the Tekk Engineering AMEK 9099.
; Built by CI on Windows (makensis) once the plugin has compiled; the VST3
; folder containing the .vst3 bundle is passed in with /DVST3DIR=... and the
; Standalone folder (optional) with /DSTANDALONEDIR=... . Both fall back to the
; local build tree so the script can also be test-compiled.

Unicode true

!include "MUI2.nsh"

!ifndef VST3DIR
  !define VST3DIR "..\build\Amek9099_artefacts\Release\VST3"
!endif
!ifndef STANDALONEDIR
  !define STANDALONEDIR "..\build\Amek9099_artefacts\Release\Standalone"
!endif
!ifndef VERSION
  !define VERSION "1.0.0"
!endif

!define PRODUCT    "Tekk Engineering AMEK 9099"
!define COMPANY    "Tekk Engineering Audio Labs"
!define VST3NAME   "Tekk Engineering AMEK 9099.vst3"
!define SANAME     "Tekk Engineering AMEK 9099.exe"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Amek9099"

Name "${PRODUCT}"
OutFile "AMEK-9099-Installer.exe"
InstallDir "$PROGRAMFILES64\${COMPANY}\AMEK 9099"
RequestExecutionLevel admin
BrandingText "${COMPANY}  -  AMEK 9099"

VIProductVersion "1.0.0.0"
VIAddVersionKey "ProductName" "${PRODUCT}"
VIAddVersionKey "CompanyName" "${COMPANY}"
VIAddVersionKey "FileDescription" "${PRODUCT} installer"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "(c) ${COMPANY}"

;-------------------------------------------------------------- branding
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "assets\header.bmp"
!define MUI_HEADERIMAGE_RIGHT
!define MUI_WELCOMEFINISHPAGE_BITMAP   "assets\welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "assets\welcome.bmp"
!define MUI_ABORTWARNING

!define MUI_WELCOMEPAGE_TITLE "Tekk Engineering AMEK 9099"
!define MUI_WELCOMEPAGE_TEXT "This installs the Tekk Engineering AMEK 9099 console channel strip (VST3, with an optional standalone app) from Tekk Engineering Audio Labs.$\r$\n$\r$\nPlease close your DAW before continuing."
!define MUI_FINISHPAGE_TEXT "The AMEK 9099 is installed to your VST3 folder. Rescan plugins in your DAW to find it."

; start the TEAL soundtrack from MUI's GUI-init callback (MUI owns .onGUIInit)
!define MUI_CUSTOMFUNCTION_GUIINIT StartSoundtrack

;-------------------------------------------------------------- pages
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

;-------------------------------------------------------------- soundtrack
; Play the TEAL track in the background, looping, for as long as the wizard is
; open (Windows MCI via the System plugin -- MP3 decodes natively through the
; DirectShow "mpegvideo" device). The MP3 is transcoded from the repo's OGG by
; CI before makensis runs. MUI owns .onGUIInit, so the start is registered as
; its custom callback (define above); .onGUIEnd is free for us to stop playback.
Function StartSoundtrack
  InitPluginsDir
  File "/oname=$PLUGINSDIR\teal.mp3" "assets\teal_soundtrack.mp3"
  StrCpy $1 'open "$PLUGINSDIR\teal.mp3" type mpegvideo alias tealbgm'
  System::Call 'winmm::mciSendStringW(t r1, t "", i 0, p 0) i .r0'
  System::Call 'winmm::mciSendStringW(t "play tealbgm repeat", t "", i 0, p 0) i .r0'
FunctionEnd

Function .onGUIEnd
  System::Call 'winmm::mciSendStringW(t "stop tealbgm", t "", i 0, p 0) i .r0'
  System::Call 'winmm::mciSendStringW(t "close tealbgm", t "", i 0, p 0) i .r0'
FunctionEnd

;-------------------------------------------------------------- sections
Section "AMEK 9099 Plugin (VST3)" SecVST3
  SectionIn RO
  SetRegView 64

  SetOutPath "$COMMONFILES64\VST3"
  File /r "${VST3DIR}\*.vst3"

  ; uninstaller + Add/Remove Programs entry
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr   HKLM "${UNINST_KEY}" "DisplayName"     "${PRODUCT}"
  WriteRegStr   HKLM "${UNINST_KEY}" "Publisher"       "${COMPANY}"
  WriteRegStr   HKLM "${UNINST_KEY}" "DisplayVersion"  "${VERSION}"
  WriteRegStr   HKLM "${UNINST_KEY}" "UninstallString" "$\"$INSTDIR\Uninstall.exe$\""
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoRepair" 1
SectionEnd

Section "Standalone App" SecSA
  SetOutPath "$INSTDIR"
  File /nonfatal "${STANDALONEDIR}\${SANAME}"
  CreateDirectory "$SMPROGRAMS\${COMPANY}"
  CreateShortcut  "$SMPROGRAMS\${COMPANY}\AMEK 9099.lnk" "$INSTDIR\${SANAME}"
SectionEnd

;-------------------------------------------------------------- component blurbs
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVST3} "The AMEK 9099 channel strip (VST3), installed for every DAW."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecSA}   "A standalone version of the plugin you can run without a DAW."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

;-------------------------------------------------------------- uninstall
Section "Uninstall"
  SetRegView 64
  RMDir /r "$COMMONFILES64\VST3\${VST3NAME}"
  Delete "$SMPROGRAMS\${COMPANY}\AMEK 9099.lnk"
  RMDir  "$SMPROGRAMS\${COMPANY}"
  Delete "$INSTDIR\${SANAME}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir  "$INSTDIR"
  RMDir  "$PROGRAMFILES64\${COMPANY}"
  DeleteRegKey HKLM "${UNINST_KEY}"
SectionEnd
