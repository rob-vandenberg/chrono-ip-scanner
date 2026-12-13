; SPDX-License-Identifier: AGPL-3.0-only
;
; Chrono IP Scanner, a program that finds the devices on a network.
; Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
;
; --- Version ------------------------------------------------------------
; chrono-ip-scanner.iss 1.5.160
;
; --- Version history ----------------------------------------------------
; v1.5.160: LICENSE beside the program, for the About box (changelist DM)
; v1.5.131: The setup is named chrono-ip-scanner-<version>-x64-setup.exe (application-requirements.md, changelist CO)
; v1.4.129: The Windows icon is made from art/chrono-ip-scanner.svg at every build (G-51), no longer a stored .ico
; v1.3.121: The setup is named chrono-ip-scanner-<version>-setup.exe, as in every project (the owner)
; v1.3.118: The setup is named chrono-ip-scanner-<version>-x64-setup.exe (changelist CC)
; v1.3.117: The setup is named chrono-ip-scanner-<version>-windows-x64-setup.exe (changelist CB)
; v1.2.104: Initial release: the Windows setup, with Microsoft's C++ runtime where the machine's is missing or older
;
; What the Windows setup holds. Everything it needs is handed to it by build.bat, so no path of any machine is
; written down here.

#ifndef ChronoVersion
  #error Run this through build.bat, which works out the version
#endif
#ifndef RuntimeInstaller
  #error Run this through build.bat, which finds the C++ runtime
#endif

; The version of the compiler's own runtime library, read when the setup is made, so the setup knows what "older"
; means on the machine it installs on.
#define RuntimeMajor 0
#define RuntimeMinor 0
#define RuntimeRevision 0
#define RuntimeBuild 0
#define RuntimeVersion ParseVersion(RuntimeLibrary, RuntimeMajor, RuntimeMinor, RuntimeRevision, RuntimeBuild)
#if RuntimeVersion == ""
  #error The version of the C++ runtime library cannot be read
#endif

[Setup]
AppId={{6B1E4D2A-8C3F-4A57-B9E0-2F7D5C1A9E43}
AppName=Chrono IP Scanner
AppVersion={#ChronoVersion}
AppVerName=Chrono IP Scanner {#ChronoVersion}
AppPublisher=Rob Vandenberg
VersionInfoVersion={#ChronoVersion}
DefaultDirName={autopf}\Chrono IP Scanner
DefaultGroupName=Chrono IP Scanner
DisableProgramGroupPage=yes
LicenseFile={#ProjectRoot}\LICENSE
OutputDir={#OutDir}
OutputBaseFilename=chrono-ip-scanner-{#ChronoVersion}-x64-setup
SetupIconFile={#ProjectRoot}\packaging\icons\chrono-ip-scanner.ico
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayIcon={app}\chrono-ip-scanner.exe
; All users or just me: Inno's own page asks.
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Put a shortcut on the desktop"; GroupDescription: "Shortcuts:"; Flags: unchecked

[Files]
; The program and everything windeployqt put beside it, the licences among it.
Source: "{#Staging}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ProjectRoot}\packaging\icons\chrono-ip-scanner.ico"; DestDir: "{app}"; Flags: ignoreversion
; The program's own licence beside it: the About box shows it (application-requirements.md, chapter 16).
Source: "{#ProjectRoot}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
; Microsoft's own installer of the C++ runtime, run by the code below only where it is needed.
Source: "{#RuntimeInstaller}"; DestName: "vc_redist.x64.exe"; Flags: dontcopy

[Icons]
Name: "{group}\Chrono IP Scanner"; Filename: "{app}\chrono-ip-scanner.exe"; IconFilename: "{app}\chrono-ip-scanner.ico"
Name: "{autodesktop}\Chrono IP Scanner"; Filename: "{app}\chrono-ip-scanner.exe"; IconFilename: "{app}\chrono-ip-scanner.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\chrono-ip-scanner.exe"; Description: "Start Chrono IP Scanner"; Flags: nowait postinstall skipifsilent

[Code]
// The program needs Microsoft's C++ runtime of the version it was built with, or a newer one; against an older one
// it crashes as it starts, without a word. So the setup looks at the runtime's libraries in the system folder and,
// where one is missing or older, runs Microsoft's installer silently.

var
  ARestartIsNeeded: Boolean;

// Microsoft's installer ends with 3010 or 1641 when the runtime is in use: Windows must restart.
function NeedRestart(): Boolean;
begin
  Result := ARestartIsNeeded;
end;

function TheVersionOf(const Name: String; var Major, Minor, Revision, Build: Cardinal): Boolean;
var
  High, Low: Cardinal;
begin
  Result := GetVersionNumbers(ExpandConstant('{sys}\') + Name, High, Low);
  if Result then
  begin
    Major := High shr 16;
    Minor := High and $FFFF;
    Revision := Low shr 16;
    Build := Low and $FFFF;
  end;
end;

function OlderThanNeeded(Major, Minor, Revision, Build: Cardinal): Boolean;
begin
  if Major <> {#RuntimeMajor} then
    Result := Major < {#RuntimeMajor}
  else if Minor <> {#RuntimeMinor} then
    Result := Minor < {#RuntimeMinor}
  else if Revision <> {#RuntimeRevision} then
    Result := Revision < {#RuntimeRevision}
  else
    Result := Build < {#RuntimeBuild};
end;

function MissingOrOlder(const Name: String): Boolean;
var
  Major, Minor, Revision, Build: Cardinal;
begin
  if not TheVersionOf(Name, Major, Minor, Revision, Build) then
    Result := True
  else
    Result := OlderThanNeeded(Major, Minor, Revision, Build);
end;

function TheRuntimeIsMissingOrOlder: Boolean;
begin
  Result := MissingOrOlder('msvcp140.dll') or MissingOrOlder('vcruntime140.dll')
            or MissingOrOlder('vcruntime140_1.dll');
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Installer: String;
  Ran: Boolean;
  ExitCode: Integer;
begin
  if CurStep <> ssPostInstall then
    exit;
  if not TheRuntimeIsMissingOrOlder then
  begin
    Log('The C++ runtime on this machine is {#RuntimeVersion} or newer: nothing to install.');
    exit;
  end;

  Log('The C++ runtime on this machine is missing or older than {#RuntimeVersion}: installing it.');
  WizardForm.StatusLabel.Caption := 'Installing Microsoft''s C++ runtime...';
  ExtractTemporaryFile('vc_redist.x64.exe');
  Installer := ExpandConstant('{tmp}\vc_redist.x64.exe');

  // The runtime belongs to the whole machine, so its installer needs an administrator.
  if IsAdmin then
    Ran := Exec(Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode)
  else
    Ran := ShellExec('runas', Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode);
  Log(Format('The C++ runtime installer ran: %d, with %d.', [Ord(Ran), ExitCode]));
  if Ran and ((ExitCode = 3010) or (ExitCode = 1641)) then
  begin
    ARestartIsNeeded := True;
    exit;
  end;

  // What counts is what the machine holds afterwards.
  if TheRuntimeIsMissingOrOlder then
  begin
    Log('The C++ runtime is still missing or older after its installer ran.');
    if not WizardSilent then
      MsgBox('Microsoft''s C++ runtime could not be installed, and Chrono IP Scanner needs it to start.' + #13#10#13#10
             + 'Install the "Microsoft Visual C++ Redistributable" (x64) from Microsoft, then start Chrono IP Scanner.',
             mbError, MB_OK);
  end;
end;
