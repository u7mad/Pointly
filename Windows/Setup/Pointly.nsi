; Pointly per-user installer. Use build.py to select x64 or ARM64.
Unicode true
RequestExecutionLevel user
ManifestSupportedOS Win10
ManifestDPIAware true
SetCompressor /SOLID lzma
SetCompressorDictSize 8
CRCCheck force
XPStyle on
!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "WinMessages.nsh"
!include "FileFunc.nsh"

!define ARP "Software\Microsoft\Windows\CurrentVersion\Uninstall\Pointly"
!define RUN "Software\Microsoft\Windows\CurrentVersion\Run"
!define ROOT "$LOCALAPPDATA\Programs\Pointly"
!define PUBLISHER "A7MAD"

Name "Pointly"
Caption "Pointly Setup"
BrandingText "made by a7mad"
OutFile "${OUTPUT}"
InstallDir "${ROOT}"
ShowInstDetails nevershow
ShowUninstDetails nevershow
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "Pointly"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileDescription" "Pointly Setup (${ARCH})"
VIAddVersionKey /LANG=1033 "CompanyName" "${PUBLISHER}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "© ${PUBLISHER}"

!define MUI_ICON "..\..\Resources\Pointly.ico"
!define MUI_UNICON "..\..\Resources\Pointly.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "Wizard.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "Wizard.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Install Pointly"
!define MUI_WELCOMEPAGE_TEXT "A playful pointer for presentations and screen recordings.$\r$\n$\r$\nSetup installs Pointly for Windows ${ARCH} in your user account and adds it to Start.$\r$\n$\r$\nIf you already use Pointly, your settings and saved sounds will stay in place."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Pointly is ready"
!define MUI_FINISHPAGE_TEXT "Press Ctrl + Alt + P to show or hide the pointer.$\r$\n$\r$\nOpen the Pointly icon near the clock to choose a style or change sounds."
!define MUI_FINISHPAGE_RUN "$INSTDIR\Pointly.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Open Pointly"
!define MUI_FINISHPAGE_SHOWREADME
!define MUI_FINISHPAGE_SHOWREADME_NOTCHECKED
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Create a desktop shortcut"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION DesktopLink
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Pointly has been removed"
!define MUI_FINISHPAGE_TEXT "Your settings and saved sounds are still available if you install Pointly again."
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

; Never run two upgrades (or an uninstall and an upgrade) at once.
!macro SetupInit
    SetShellVarContext current
    SetRegView 64
    System::Call 'kernel32::CreateMutexW(p 0, i 0, w "Local\Pointly.Setup.1") p .r0 ?e'
    Pop $1
    ${If} $1 = 183
        MessageBox MB_OK|MB_ICONINFORMATION "Another Pointly setup is running." /SD IDOK
        SetErrorLevel 1618
        Quit
    ${EndIf}
!macroend

Function .onInit
    !insertmacro SetupInit
    ${IfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONSTOP "Pointly requires Windows 10 or later." /SD IDOK
        SetErrorLevel 1633
        Quit
    ${EndIf}
    !if "${ARCH}" == "x64"
        ${IfNot} ${IsNativeAMD64}
    !else
        ${IfNot} ${IsNativeARM64}
    !endif
        MessageBox MB_OK|MB_ICONSTOP "This installer is for Windows ${ARCH}. Choose the edition that matches your PC." /SD IDOK
        SetErrorLevel 1633
        Quit
    ${EndIf}
    ; Use a dedicated directory. Do not accept arbitrary /D= overrides.
    StrCpy $INSTDIR "${ROOT}"
FunctionEnd

Function un.onInit
    !insertmacro SetupInit
    ; Require our own registered directory even if the uninstaller was copied.
    ReadRegStr $0 HKCU "${ARP}" "InstallLocation"
    ${If} $INSTDIR != "${ROOT}"
    ${OrIf} $INSTDIR != $0
        MessageBox MB_OK|MB_ICONSTOP "Run the Pointly uninstaller from Windows Settings." /SD IDOK
        SetErrorLevel 1605
        Quit
    ${EndIf}
FunctionEnd

; Stop through the controller's normal shutdown path, including cursor restore.
; A silent install never stops a running instance without asking.
!macro StopPointly
    FindWindow $0 "PointlyDesktopController.1" "Pointly controller"
    ${If} $0 != 0
        MessageBox MB_OKCANCEL|MB_ICONINFORMATION "Pointly is open. Choose OK to close it and continue." /SD IDCANCEL IDOK closeApp
        SetErrorLevel 1602
        Abort
        closeApp:
        SendMessage $0 ${WM_CLOSE} 0 0 /TIMEOUT=2000
        StrCpy $1 50
        waitForExit:
            Sleep 100
            FindWindow $0 "PointlyDesktopController.1" "Pointly controller"
            StrCmp $0 0 exited
            IntOp $1 $1 - 1
            IntCmp $1 0 stillRunning stillRunning waitForExit
        stillRunning:
            MessageBox MB_OK|MB_ICONSTOP "Quit Pointly from the notification area, then try again." /SD IDOK
            SetErrorLevel 1603
            Abort
        exited:
            Sleep 300
    ${EndIf}
!macroend

Function MoveLoginSetting
    ; Earlier portable builds may already be set to run at login. Switch
    ; only their exact command format and preserve an off setting.
    ReadRegStr $0 HKCU "${RUN}" "Pointly"
    StrCpy $1 $0 1
    StrCpy $2 $0 9 -9
    ${If} $1 == '"'
    ${AndIf} $2 == '" --login'
        StrCpy $1 $0 -9 1
        ${GetFileName} "$1" $2
        ${If} $2 == "Pointly.exe"
        ${OrIf} $2 == "Pointly-Windows-x64.exe"
        ${OrIf} $2 == "Pointly-Windows-ARM64.exe"
            WriteRegStr HKCU "${RUN}" "Pointly" '"$INSTDIR\Pointly.exe" --login'
        ${EndIf}
    ${EndIf}
FunctionEnd

Function DesktopLink
    ; Preserve pre-existing shortcuts that belong to the user.
    IfFileExists "$DESKTOP\Pointly.lnk" done
    ClearErrors
    CreateShortcut "$DESKTOP\Pointly.lnk" "$INSTDIR\Pointly.exe"
    IfErrors linkError
    WriteRegDWORD HKCU "${ARP}" "DesktopShortcut" 1
    Goto done
    linkError:
        MessageBox MB_OK|MB_ICONINFORMATION "Windows could not add a desktop shortcut. Open Pointly from Start." /SD IDOK
    done:
FunctionEnd

Section "Pointly" SEC_APP
    !insertmacro StopPointly
    ; Stage both new files before disturbing a working installation. The two
    ; renames use the same volume. A locked application leaves the old one intact.
    ClearErrors
    SetOutPath "$INSTDIR"
    IfErrors failed
    File "/oname=Pointly.new.exe" "..\..\dist\Pointly-Windows-${ARCH}.exe"
    IfErrors failed
    WriteUninstaller "$INSTDIR\Uninstall.new.exe"
    IfErrors failed
    System::Call 'kernel32::MoveFileExW(w "$INSTDIR\Uninstall.new.exe", w "$INSTDIR\Uninstall.exe", i 9) i.r0'
    StrCmp $0 0 failed
    System::Call 'kernel32::MoveFileExW(w "$INSTDIR\Pointly.new.exe", w "$INSTDIR\Pointly.exe", i 9) i.r0'
    StrCmp $0 0 failed

    ClearErrors
    WriteRegStr HKCU "${ARP}" "DisplayName" "Pointly"
    WriteRegStr HKCU "${ARP}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "${ARP}" "Publisher" "${PUBLISHER}"
    WriteRegStr HKCU "${ARP}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${ARP}" "DisplayIcon" '"$INSTDIR\Pointly.exe",0'
    WriteRegStr HKCU "${ARP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKCU "${ARP}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
    WriteRegDWORD HKCU "${ARP}" "NoModify" 1
    WriteRegDWORD HKCU "${ARP}" "NoRepair" 1
    IfErrors incomplete
    ${GetSize} "$INSTDIR" "/S=0K /G=0" $0 $1 $2
    WriteRegDWORD HKCU "${ARP}" "EstimatedSize" $0

    ClearErrors
    CreateShortcut "$SMPROGRAMS\Pointly.lnk" "$INSTDIR\Pointly.exe"
    IfErrors incomplete
    Call MoveLoginSetting
    Goto done
    failed:
        Delete "$INSTDIR\Pointly.new.exe"
        Delete "$INSTDIR\Uninstall.new.exe"
        MessageBox MB_OK|MB_ICONSTOP "Pointly could not be installed. Close Pointly and check that your Programs folder is writable." /SD IDOK
        SetErrorLevel 1603
        Abort
    incomplete:
        MessageBox MB_OK|MB_ICONSTOP "Windows could not register Pointly or create its Start shortcut. Run Setup again to repair it." /SD IDOK
        SetErrorLevel 1603
        Abort
    done:
SectionEnd

Section "Uninstall"
    !insertmacro StopPointly
    ClearErrors
    Delete "$INSTDIR\Pointly.exe"
    ${If} ${Errors}
        MessageBox MB_OK|MB_ICONSTOP "Close Pointly before removing it, then try again." /SD IDOK
        SetErrorLevel 1603
        Abort
    ${EndIf}
    ReadRegStr $0 HKCU "${RUN}" "Pointly"
    ${If} $0 == '"$INSTDIR\Pointly.exe" --login'
        DeleteRegValue HKCU "${RUN}" "Pointly"
    ${EndIf}
    ReadRegDWORD $0 HKCU "${ARP}" "DesktopShortcut"
    ${If} $0 = 1
        Delete "$DESKTOP\Pointly.lnk"
    ${EndIf}
    Delete "$SMPROGRAMS\Pointly.lnk"
    Delete "$INSTDIR\Uninstall.exe"
    DeleteRegKey HKCU "${ARP}"
    ; Retain user-created files, preferences and sounds.
    RMDir "$INSTDIR"
SectionEnd

